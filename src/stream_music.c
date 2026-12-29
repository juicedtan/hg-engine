#include "../include/types.h"

#include "../include/constants/sndseq.h"
#include "../include/sound.h"

// custom: music that is read from the ROM while it plays, for songs that are too big for the sound memory.
// scripts/platinum_music.py puts the samples behind the songs in gs_sound_data.sdat, with a small table at the very end.
// The song itself is silent. While the game plays it, two hardware channels go round and round in a small buffer,
// and a thread keeps filling the part that was already heard

#define BLOCK_BYTES   2048 // for one side
#define BLOCK_FRAMES  (BLOCK_BYTES / 2)
#define STACK_BYTES   0x800
#define MAX_BLOCKS    8
#define CHANNEL_LEFT  4
#define CHANNEL_RIGHT 5
#define STREAM_MAGIC  0x4D525453 // STRM
#define SND_CLOCK     16756991
#define MAX_TICKS     0x200000 // 4 seconds
#define IRQ_THREAD_QUEUE ((void *)0x027E0060) // every interrupt wakes up what sleeps here, so at least once a frame. HeartGold has no alarms, OS_Sleep never ends

struct StreamInfo {
    u32 magic;
    u32 start;     // in the file
    u32 loopBlock;
    u32 endBlock;
    u32 rate;
    u32 volume;    // 0 to 127
    u32 unused[2];
};

struct StreamPlayer { // NNSSndSeqPlayer
    u8 filler_00[0x1C];
    s32 fadeFrom, fadeTo, fadeCounter, fadeFrames; // 1C
    u8 state;      // 2C
    u8 filler_2D;
    u8 paused;     // 2E
    u8 filler_2F[0x11];
    u8 volume;     // 40
};

struct Stream {
    u32 thread[0x100 / 4];
    u32 file[0x60 / 4];
    u32 stack[STACK_BYTES / 4];
    struct StreamInfo info;
    void *channels[2];
    s16 *ring;      // left, then right
    u32 ringBlocks;
    u32 readBlock;  // next block of the song
    u32 written;    // blocks since the start
    u32 heard;      // frames since the start
    u32 cycles, timer, lastTick;
    volatile u32 quit;
    int level;
    int lastVolume;
};

void LONG_CALL *NNS_SndHeapAlloc(void *heap, u32 size, void *callback, u32 data1, u32 data2);
void LONG_CALL *NNS_SndWaveOutAllocChannel(int channel);
void LONG_CALL NNS_SndWaveOutFreeChannel(void *handle);
BOOL LONG_CALL NNS_SndWaveOutStart(void *handle, int format, const void *data, BOOL loop, int loopStart, int samples, int rate, int volume, int speed, int pan);
void LONG_CALL NNS_SndWaveOutStop(void *handle);
void LONG_CALL NNS_SndWaveOutSetVolume(void *handle, int volume);
int LONG_CALL NNS_SndPlayerGetSeqNo(void *handle);
void LONG_CALL NNS_SndHeapLoadState(void *heap, int level);
void LONG_CALL OS_CreateThread(void *thread, void (*func)(void *), void *arg, void *stackTop, u32 stackSize, u32 priority);
void LONG_CALL OS_WakeupThreadDirect(void *thread);
void LONG_CALL OS_JoinThread(void *thread);
void LONG_CALL OS_SleepThread(void *queue);
u32 LONG_CALL OS_GetTick(void); // the lower half
void LONG_CALL DC_StoreRange(void *start, u32 size);
void LONG_CALL FS_InitFile(void *file);
BOOL LONG_CALL FS_OpenFile(void *file, const char *path);
BOOL LONG_CALL FS_CloseFile(void *file);
BOOL LONG_CALL FS_SeekFile(void *file, s32 offset, int origin);
s32 LONG_CALL FS_ReadFile(void *file, void *dest, s32 size);
u8 LONG_CALL *GF_SdatGetAttrPtr(u32 attr);
BOOL LONG_CALL GF_ChatotIsPlaying(int channel); // sub_02005738
void LONG_CALL Chatot_Stop(void);              // sub_02006DB8

static struct Stream *sStream = NULL;
static int sHeapLevel = 0;

static void Stream_ReadBlock(struct Stream *s)
{
    for (u32 side = 0; side < 2; side++) {
        s16 *to = s->ring + (side * s->ringBlocks + s->written % s->ringBlocks) * BLOCK_FRAMES;
        FS_ReadFile(s->file, to, BLOCK_BYTES);
        DC_StoreRange(to, BLOCK_BYTES);
    }
    s->written++;
    if (++s->readBlock == s->info.endBlock) {
        s->readBlock = s->info.loopBlock;
        FS_SeekFile(s->file, s->info.start + s->readBlock * BLOCK_BYTES * 2, 0);
    }
}

static void Stream_Thread(void *arg)
{
    struct Stream *s = arg;
    while (!s->quit) {
        u32 tick = OS_GetTick();
        u32 passed = tick - s->lastTick;
        if (passed > MAX_TICKS) {
            passed = tick; // the game sets the clock back to 0 when a battle starts
        }
        s->cycles += passed * 32; // a tick is 64 cycles of the processor, the sound runs at half of that
        s->lastTick = tick;
        s->heard += s->cycles / s->timer;
        s->cycles %= s->timer;
        // one block stays free: the sound starts a little later than the clock
        while (!s->quit && s->written * BLOCK_FRAMES + BLOCK_FRAMES * 2 <= s->heard + s->ringBlocks * BLOCK_FRAMES) {
            Stream_ReadBlock(s);
        }
        OS_SleepThread(IRQ_THREAD_QUEUE);
    }
}

void StreamMusic_Stop(void)
{
    struct Stream *s = sStream;
    if (s == NULL) {
        return;
    }
    sStream = NULL;
    s->quit = TRUE;
    OS_JoinThread(s->thread);
    for (u32 i = 0; i < 2; i++) {
        NNS_SndWaveOutStop(s->channels[i]);
        NNS_SndWaveOutFreeChannel(s->channels[i]);
    }
    FS_CloseFile(s->file);
}

// after the silent song was loaded
void StreamMusic_Start(void *heap)
{
    struct Stream *s = NNS_SndHeapAlloc(heap, sizeof(struct Stream), NULL, 0, 0);
    if (s == NULL) {
        return;
    }
    memset(s, 0, sizeof(struct Stream));
    FS_InitFile(s->file);
    if (!FS_OpenFile(s->file, "data/sound/gs_sound_data.sdat")) {
        return;
    }
    FS_SeekFile(s->file, -(s32)sizeof(struct StreamInfo), 2);
    FS_ReadFile(s->file, &s->info, sizeof(struct StreamInfo));
    s->ringBlocks = MAX_BLOCKS;
    if (s->info.magic == STREAM_MAGIC) {
        s->ring = NNS_SndHeapAlloc(heap, s->ringBlocks * BLOCK_BYTES * 2, NULL, 0, 0);
    }
    if (s->ring != NULL) {
        s->channels[0] = NNS_SndWaveOutAllocChannel(CHANNEL_LEFT);
        s->channels[1] = NNS_SndWaveOutAllocChannel(CHANNEL_RIGHT);
    }
    if (s->channels[0] == NULL || s->channels[1] == NULL) {
        for (u32 i = 0; i < 2; i++) {
            if (s->channels[i] != NULL) {
                NNS_SndWaveOutFreeChannel(s->channels[i]);
            }
        }
        FS_CloseFile(s->file);
        return;
    }
    FS_SeekFile(s->file, s->info.start, 0);
    while (s->written < s->ringBlocks) {
        Stream_ReadBlock(s);
    }
    s->level = sHeapLevel;
    s->timer = SND_CLOCK / s->info.rate;
    s->lastVolume = s->info.volume;
    for (u32 i = 0; i < 2; i++) {
        NNS_SndWaveOutStart(s->channels[i], 1, s->ring + i * s->ringBlocks * BLOCK_FRAMES, TRUE, 0, s->ringBlocks * BLOCK_FRAMES, s->info.rate, s->lastVolume, 0x8000, i * 127);
    }
    s->lastTick = OS_GetTick();
    sStream = s;
    OS_CreateThread(s->thread, Stream_Thread, s, s->stack + STACK_BYTES / 4, STACK_BYTES, 10);
    OS_WakeupThreadDirect(s->thread);
}

// every frame: follows the fades, pauses and the end of the silent song
static void StreamMusic_Update(void)
{
    struct Stream *s = sStream;
    if (s == NULL) {
        return;
    }
    void **handle = &GetSoundDataPointer()->unk_BEB78[7];
    struct StreamPlayer *player = *handle;
    if (player == NULL || NNS_SndPlayerGetSeqNo(handle) != SEQ_STREAM_GIRATINA) {
        StreamMusic_Stop();
        return;
    }
    int volume = player->fadeTo;
    if (player->fadeCounter < player->fadeFrames) {
        volume = player->fadeFrom + (player->fadeTo - player->fadeFrom) / player->fadeFrames * player->fadeCounter;
    }
    volume >>= 8;
    volume = player->paused ? 0 : (int)s->info.volume * volume * volume / (127 * 127);
    if (volume != s->lastVolume) {
        s->lastVolume = volume;
        NNS_SndWaveOutSetVolume(s->channels[0], volume);
        NNS_SndWaveOutSetVolume(s->channels[1], volume);
    }
}

// replaces GF_Snd_LoadState: everything above that level of the sound memory is thrown away
void GF_Snd_LoadState(int level)
{
    if (sStream != NULL && level <= sStream->level) {
        StreamMusic_Stop();
    }
    sHeapLevel = level;
    NNS_SndHeapLoadState(GetSoundDataPointer()->heap, level);
    GF_SndHeapGetFreeSize();
}

// replaces ChatotSoundMain, the game runs it every frame
BOOL ChatotSoundMain(void)
{
    StreamMusic_Update();
    u8 *channelUsed = GF_SdatGetAttrPtr(16);
    if (*GF_SdatGetAttrPtr(30) == 1 && (*channelUsed != 1 || !GF_ChatotIsPlaying(14))) {
        Chatot_Stop();
        return TRUE;
    }
    return FALSE;
}
