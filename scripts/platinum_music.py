#!/usr/bin/env python3
"""Copies songs from your own Platinum and Black 2 ROMs into the game's sound file. Runs in every build.
Nothing from those ROMs is stored in this repo: they stay outside, only this script is committed.
Without the ROM a song's place gets a HeartGold song instead, so the build still works."""
import os, struct, sys
import ndspy.rom, ndspy.soundArchive as A, ndspy.soundBank as B, ndspy.soundSequence as Q, ndspy.soundWave as V, ndspy.soundWaveArchive as W

# ROM, song, the number it gets here (songs that nothing plays), HeartGold song used without the ROM
SONGS = [('Platinum', 'SEQ_BA_SECRET2', 1003, 'SEQ_GS_VS_KODAI'),   # Heatran, Regigigas, Darkrai, Cresselia
         ('Platinum', 'SEQ_PL_BA_REGI', 1152, 'SEQ_GS_VS_KODAI'),   # Regirock, Regice, Registeel
         ('Platinum', 'SEQ_BA_DPOKE1', 1149, 'SEQ_GS_VS_KODAI'),   # Uxie, Mesprit, Azelf
         ('Platinum', 'SEQ_BA_DPOKE2', 1150, 'SEQ_GS_VS_KODAI'),    # Dialga, Palkia
         ('Platinum', 'SEQ_BA_SECRET1', 1151, 'SEQ_GS_VS_KODAI'),    # Arceus
         ('Black 2', 'SEQ_BGM_VS_HUE', 1153, 'SEQ_GS_BA_BRAIN')]    # Juice (Hugh's theme)
# What is free in a battle: 763 KB minus about 700 KB that is always loaded (samples, cries, battle sounds, file tables).
# 53 KB plays, 92 KB is silent. A song also uses the samples in WAVE_ARC_BASIC, which is always in memory
LIMIT = 53 * 1024
SHARED = 'WAVE_ARC_BASIC'
PLAYER_BGM = 7
ROMS = {'Platinum': ('build/platinum_rom_path.txt', (b'CPU',)), 'Black 2': ('build/bw2_rom_path.txt', (b'IRE', b'IRD'))}

STEP = [7,8,9,10,11,12,13,14,16,17,19,21,23,25,28,31,34,37,41,45,50,55,60,66,73,80,88,97,107,118,130,143,157,173,190,209,230,253,279,307,337,371,408,449,494,544,598,658,724,796,876,963,1060,1166,1282,1411,1552,1707,1878,2066,2272,2499,2749,3024,3327,3660,4026,4428,4871,5358,5894,6484,7132,7845,8630,9493,10442,11487,12635,13899,15289,16818,18500,20350,22385,24623,27086,29794,32767]
IDX = [-1, -1, -1, -1, 2, 4, 6, 8]

def is_rom(p, codes):
    try:
        with open(p, 'rb') as h: return h.read(16)[12:15] in codes
    except OSError: return False

def find_rom(which):
    cache, codes = ROMS[which]
    if os.path.exists(cache):
        p = open(cache, encoding='utf-8').read().strip()
        if is_rom(p, codes): return p
    for top in ('/mnt/d/personal', os.path.expanduser('~')):
        for d, sub, files in os.walk(top):
            sub[:] = [s for s in sub if s not in ('.git', 'build', 'base', 'node_modules', '.venv', '$RECYCLE.BIN')]
            for f in files:
                if f.lower().endswith('.nds') and is_rom(os.path.join(d, f), codes):
                    if os.path.isdir('build'): open(cache, 'w', encoding='utf-8').write(os.path.join(d, f))
                    return os.path.join(d, f)

def open_rom(which):
    """-> the biggest sound file in that ROM, or None"""
    p = find_rom(which)
    if p is None: return None
    files = [f for f in ndspy.rom.NintendoDSRom.fromFile(p).files if f[:4] == b'SDAT']
    return A.SDAT(max(files, key=len)) if files else None

# ---- samples
def adpcm_step(pred, idx, n):
    s = STEP[idx]; diff = s >> 3
    if n & 1: diff += s >> 2
    if n & 2: diff += s >> 1
    if n & 4: diff += s
    pred = max(-32767, pred - diff) if n & 8 else min(32767, pred + diff)
    return pred, max(0, min(88, idx + IDX[n & 7]))

def decode(w):
    """-> samples, first sample of the loop"""
    d = w.data
    if w.waveType == V.WaveType.ADPCM:
        pred, idx = struct.unpack_from('<hH', d, 0); idx = min(idx & 0x7F, 88); out = []
        for b in d[4:w.totalLength * 4]:
            for n in (b & 15, b >> 4):
                pred, idx = adpcm_step(pred, idx, n); out.append(pred)
        return out, max(0, w.loopOffset - 1) * 8
    if w.waveType == V.WaveType.PCM8: return [(b - 256 if b > 127 else b) * 256 for b in d[:w.totalLength * 4]], w.loopOffset * 4
    n = min(len(d) // 2, w.totalLength * 2)
    return list(struct.unpack_from('<%dh' % n, d, 0)), w.loopOffset * 2

def encode(x):
    """the start values are tried out, so that the first samples are right too"""
    best = None
    for start in (0, 16, 32, 48, 60):
        pred, idx, out, err = max(-32767, x[0]), start, bytearray(), 0
        head = struct.pack('<hH', pred, idx); lo = None
        for k, s in enumerate(x):
            st = STEP[idx]; diff = s - pred; n = 0
            if diff < 0: n = 8; diff = -diff
            if diff >= st: n |= 4; diff -= st
            if diff >= st >> 1: n |= 2; diff -= st >> 1
            if diff >= st >> 2: n |= 1
            pred, idx = adpcm_step(pred, idx, n)
            if k < 64: err += (s - pred) ** 2
            if lo is None: lo = n
            else: out.append(lo | n << 4); lo = None
        if best is None or err < best[0]: best = (err, head + bytes(out))
    return best[1]

def resample(x, ratio, count, loop):
    """count output samples, reading x every 1/ratio samples through a windowed sinc. Reads round the loop at its end"""
    import math
    step = 1 / ratio; cut = min(1.0, ratio) * .94; half = int(math.ceil(8 / cut)); size = len(x); span = size - loop if loop is not None else 0
    phases = 64; table = []
    for p in range(phases + 1):
        f = p / phases; row = []
        for k in range(-half + 1, half + 1):
            t = k - f; a = math.pi * t * cut
            row.append((1.0 if abs(a) < 1e-9 else math.sin(a) / a) * cut * (.5 + .5 * math.cos(math.pi * max(-1, min(1, t / half)))))
        g = sum(row); table.append([r / g for r in row])
    pad = ([0] * half) + x
    if loop is not None and span > 0: pad += [x[loop + k % span] for k in range(half + int(step) + 2)]
    else: pad += [0] * (half + int(step) + 2)
    out = []; end = len(pad)
    for i in range(count):
        pos = i * step; b = int(pos); row = table[int((pos - b) * phases + .5)]; o = b + 1
        seg = pad[o:o + 2 * half]
        if len(seg) < 2 * half: seg = seg + [0] * (2 * half - len(seg))
        out.append(max(-32767, min(32767, int(sum(map(float.__mul__, row, map(float, seg)))))))
    return out

def shrink(w, ratio):
    """the same sound as ADPCM with fewer samples. Loops keep a whole number of words, and the pitch stays exact"""
    if ratio >= .97 and w.waveType == V.WaveType.ADPCM: return w
    x, loop = decode(w)
    if not x: return w
    if w.isLooped:
        span = len(x) - loop; new = max(8, round(span * ratio / 8) * 8); ratio = new / span
        lead = loop * ratio; front = -int(-lead // 8) * 8           # room before the loop, a whole number of words
        shift = front - lead                                      # silence in front so that the loop starts on a word
        keep = [0] * int(round(shift / ratio)) + x; loop2 = loop + int(round(shift / ratio))
        out = resample(keep, ratio, front + new, loop2)
        offs, total = 1 + front // 8, 1 + (front + new) // 8
    else:
        count = max(8, -int(-len(x) * ratio // 8) * 8); out = resample(x, ratio, count, None); offs, total = 1, 1 + count // 8
        offs = 0
    return V.SWAV.fromData(encode(out), waveType=V.WaveType.ADPCM, isLooped=w.isLooped, sampleRate=int(w.sampleRate * ratio), time=min(65535, int(round(w.time / ratio))), loopOffset=offs, totalLength=total)

# ---- which notes does the song play on which instrument
def played(raw):
    s = Q.SSEQ(raw); s.parse(); ev = s.events; at = {id(e): i for i, e in enumerate(ev)}; use = {}
    starts = [0] + [at[id(e.firstEvent)] for e in ev if isinstance(e, Q.BeginTrackSequenceEvent)]
    for first in starts:
        todo, seen = [(first, 0, 0, ())], set()
        while todo:
            st = todo.pop()
            while st not in seen and st[0] < len(ev):
                seen.add(st); i, inst, tr, stack = st; e = ev[i]; i += 1
                if isinstance(e, Q.InstrumentSwitchSequenceEvent): inst = e.instrumentID
                elif isinstance(e, Q.TransposeSequenceEvent): tr = e.value - 256 if e.value > 127 else e.value
                elif isinstance(e, Q.NoteSequenceEvent): use.setdefault(inst, set()).add(max(0, min(127, e.type + tr)))
                elif isinstance(e, Q.RandomSequenceEvent):
                    if e.subType < 0x80: use.setdefault(inst, set()).update([max(0, min(127, e.subType + tr))])
                    elif e.subType == 0x81: todo += [(i, k, tr, stack) for k in range(max(0, e.randMin), min(e.randMax, 767) + 1)][:32]
                elif isinstance(e, Q.IfSequenceEvent): todo.append((i + 1, inst, tr, stack))
                elif isinstance(e, Q.CallSequenceEvent):
                    if len(stack) < 4: stack, i = stack + (i,), at[id(e.destination)]
                elif isinstance(e, Q.ReturnSequenceEvent):
                    if not stack: break
                    i, stack = stack[-1], stack[:-1]
                elif isinstance(e, Q.JumpSequenceEvent): i = at[id(e.destination)]
                elif isinstance(e, Q.EndTrackSequenceEvent): break
                st = (i, inst, tr, stack)
    return use

def same(w): return bytes(w.data), w.sampleRate, w.loopOffset if w.isLooped else -1

def take(src, name, shared):
    """-> sequence, trimmed bank, list of (wave, highest pitch ratio it is played at) without the samples that HeartGold has too"""
    seq = next((s for n, s in src.sequences if n == name and s is not None), None)
    if seq is None: sys.exit('platinum_music.py: %s is not in that ROM' % name)
    raw = bytes(seq.save()[0]); use = played(raw); bank = src.banks[seq.bankID][1]; index, waves = {}, []
    def conv(n, notes):
        if n is None or n.type != B.NoteType.PCM: return n
        ids = bank.waveArchiveIDs; a = ids[n.waveArchiveIDID] if n.waveArchiveIDID < len(ids) else None
        if a is None or a < 0: return None
        wave = src.waveArchives[a][1].waves[n.waveID]
        if same(wave) in shared: return B.NoteDefinition(shared[same(wave)], 0, n.pitch, n.attack, n.decay, n.sustain, n.release, n.pan, n.type)
        key = (a, n.waveID); up = 2 ** ((max(notes) - n.pitch) / 12) if notes else 1
        if key not in index: index[key] = len(waves); waves.append([wave, up])
        else: waves[index[key]][1] = max(waves[index[key]][1], up)
        return B.NoteDefinition(index[key], 1, n.pitch, n.attack, n.decay, n.sustain, n.release, n.pan, n.type)
    out = [None] * (max([i for i in use if i < len(bank.instruments)], default=-1) + 1)
    quiet = B.NoteDefinition(3, 0, 60, 127, 127, 0, 127, 64, B.NoteType.PSG_SQUARE_WAVE)
    for i in sorted(use):
        t = bank.instruments[i] if i < len(bank.instruments) else None; notes = use[i]
        if t is None: continue
        if isinstance(t, B.SingleNoteInstrument): out[i] = B.SingleNoteInstrument(conv(t.noteDefinition, notes))
        elif isinstance(t, B.RangeInstrument):
            lo, hi = t.firstPitch, t.firstPitch + len(t.noteDefinitions) - 1; mine = [n for n in notes if lo <= n <= hi]
            if mine: lo2, hi2 = min(mine), max(mine); out[i] = B.RangeInstrument(lo2, [conv(t.noteDefinitions[n - lo], [n]) if n in notes else quiet for n in range(lo2, hi2 + 1)])
        else:
            regs, low = [], 0
            for r in t.regions:
                mine = [n for n in notes if low <= n <= r.lastPitch]; low = r.lastPitch + 1
                regs.append(B.RegionalInstrument.Region(r.lastPitch, conv(r.noteDefinition, mine) if mine else quiet))
            out[i] = B.RegionalInstrument(regs)
    return seq, raw, B.SBNK(), out, waves

def fit(waves, room):
    """lower every sample to the same highest sound frequency, as high as fits"""
    def at(cap): return [min(1.0, cap / max(1, w.sampleRate * up)) for w, up in waves]
    def size(cap):
        t = 0x40
        for (w, up), r in zip(waves, at(cap)):
            n = len(w.data) - 4 if w.waveType == V.WaveType.ADPCM else len(w.data) // (2 if w.waveType == V.WaveType.PCM8 else 4)
            t += n * r + 28
        return t
    lo, hi = 1000, 200000
    if size(hi) > room:
        while hi - lo > 50:
            m = (lo + hi) // 2
            if size(m) > room: hi = m
            else: lo = m
        cap = lo
    else: cap = hi
    return [shrink(w, r) for (w, up), r in zip(waves, at(cap))], cap, at(cap)

def put(lst, name, item):
    """into an empty place. New ones at the end would be 778 and up, and hg-engine loads those as cries (CRY_PSEUDOBANK_START)"""
    free = [i for i in range(600, 778) if lst[i][0] == name] + [i for i in range(600, 778) if lst[i][1] is None]
    if not free: sys.exit('platinum_music.py: no empty place for %s' % name)
    lst[free[0]] = (name, item); return free[0]

# ---- a song that is too big even so: the game reads it from the ROM while it plays (src/stream_music.c)
# your own recording as .nwav, 16 bit stereo. Where it repeats, in samples: the points inside the file were made for another speed
STREAM = ('Giratina Battle', 1007, 513119, 3815860, 1.7) # part of the file name, song number, loop from, to, how much louder
SPARE_STREAM = 1150             # without the recording: the Dialga/Palkia theme
BLOCK = 1024

def find_recording():
    cache = 'build/nwav_path.txt'
    if os.path.exists(cache):
        p = open(cache, encoding='utf-8').read().strip()
        if os.path.exists(p): return p
    top = '/mnt/d/personal/ROM Hacks'
    for f in sorted(os.listdir(top)) if os.path.isdir(top) else []:
        if f.lower().endswith('.nwav') and STREAM[0].lower() in f.lower(): return os.path.join(top, f)

def sides_of(x):
    """An NWAV file holds 1024 samples left, 1024 right, and so on. The last two pieces are shorter"""
    import array
    sides = [array.array('h'), array.array('h')]
    for i in range(0, len(x), BLOCK * 2):
        part = x[i:i + BLOCK * 2]; half = len(part) // 2
        sides[0].extend(part[:half]); sides[1].extend(part[half:half * 2])
    return sides

def recording(path, frm, to, louder):
    """-> blocks of 1024 samples left, 1024 right, the block it jumps back to, speed. Both ends of the loop are moved to the start of a block"""
    import array, math
    def soft(v): return v if v < .6 else .6 + .4 * math.tanh((v - .6) / .4)               # loud parts bend instead of cracking
    half = [int(32767 * soft(v * louder / 32768)) for v in range(32769)]; table = half[:32768] + [-v for v in half[:0:-1]] # [-1] is the sample -1
    b = open(path, 'rb').read(); magic, size, rate = struct.unpack_from('<4sII', b, 0)
    if magic != b'NWAV' or size != len(b): sys.exit('platinum_music.py: %s is not an NWAV file' % path)
    x = array.array('h', b[24:24 + (len(b) - 24) // 4 * 4]); sides = sides_of(x); first = -(-frm // BLOCK) * BLOCK; move = first - frm
    want = round((to - frm) / BLOCK) * BLOCK; out = []
    for s in sides:
        s = array.array('h', [table[v] for v in s])
        s = s[:to] + s[frm:frm + move]                                            # the part after the loop point is the same as the start of it
        end = to + move; tail = min(4 * rate, to - frm - 1); a = end - tail; new = tail + first + want - end  # the last 4 seconds a hair faster or slower
        s = s[:a] + array.array('h', [int(s[a + i * tail // new] + (s[min(end - 1, a + i * tail // new + 1)] - s[a + i * tail // new]) * ((i * tail % new) / new)) for i in range(new)]); out.append(s)
    n = (first + want) // BLOCK
    return b''.join(s[k * BLOCK:(k + 1) * BLOCK].tobytes() for k in range(n) for s in out), first // BLOCK, n, rate

def add_stream(d):
    """-> what goes behind the sound file"""
    part, slot, frm, to, louder = STREAM; path = find_recording()
    if path is None:
        s = d.sequences[SPARE_STREAM][1]; q = Q.SSEQ(s.save()[0]); q.bankID, q.unk02, q.volume, q.channelPressure, q.polyphonicPressure, q.playerID = s.bankID, s.unk02, s.volume, s.channelPressure, s.polyphonicPressure, s.playerID
        d.sequences[slot] = (d.sequences[slot][0], q); print('platinum_music.py: no %s .nwav found, song %d is song %d for now' % (part, slot, SPARE_STREAM)); return None
    data = bytes([0x80, 0x60, 0x94, 0, 0, 0, 0, 0]); raw = b'SSEQ' + struct.pack('<HHIHH', 0xFEFF, 0x100, 0x1C + len(data), 0x10, 1) + b'DATA' + struct.pack('<II', 12 + len(data), 0x1C) + data
    q = Q.SSEQ(raw); q.bankID = d.sequences[1003][1].bankID; q.bankID = next(i for i, (n, b) in enumerate(d.banks) if n == 'BANK_BASIC')
    q.unk02, q.volume, q.channelPressure, q.polyphonicPressure, q.playerID = 0, 127, 30, 64, PLAYER_BGM
    d.sequences[slot] = (d.sequences[slot][0], q); body, loop, n, rate = recording(path, frm, to, louder)
    print('platinum_music.py: %s is song %d, %d MB from the ROM, %d:%02d long, repeats from second %d' % (part, slot, len(body) >> 20, n * BLOCK // rate // 60, n * BLOCK // rate % 60, loop * BLOCK // rate))
    return body, loop, n, rate, 127

def main(path):
    d = A.SDAT(open(path, 'rb').read()); sources = {}
    basic = next(i for i, (n, w) in enumerate(d.waveArchives) if n == SHARED)
    shared = {same(w): i for i, w in reversed(list(enumerate(d.waveArchives[basic][1].waves)))}
    for rom, name, slot, spare in SONGS:
        if rom not in sources: sources[rom] = open_rom(rom)
        src = sources[rom]
        if src is None or all(n != name for n, s in src.sequences):
            s = next(s for n, s in d.sequences if n == spare)
            q = Q.SSEQ(s.save()[0]); q.bankID, q.unk02, q.volume, q.channelPressure, q.polyphonicPressure, q.playerID = s.bankID, s.unk02, s.volume, s.channelPressure, s.polyphonicPressure, s.playerID
            d.sequences[slot] = (d.sequences[slot][0], q)
            print('platinum_music.py: %s ROM not found, song %d is %s for now' % (rom, slot, spare)); continue
        seq, raw, bank, inst, waves = take(src, name, shared); tag = name.replace('SEQ_', '')
        bank.instruments = inst; bank.waveArchiveIDs = [0, 0]; room = LIMIT - 200 - len(raw) - len(bank.save()[0])
        new, cap, ratios = fit(waves, room)
        arc = W.SWAR(); arc.waves = new
        bank.waveArchiveIDs = [basic, put(d.waveArchives, 'WAVE_PL_' + tag, arc)]
        q = Q.SSEQ(raw); q.bankID = put(d.banks, 'BANK_PL_' + tag, bank); q.unk02 = 0
        q.volume = seq.volume; q.channelPressure, q.polyphonicPressure, q.playerID = 30, 64, PLAYER_BGM
        d.sequences[slot] = (d.sequences[slot][0], q)
        total = len(raw) + len(bank.save()[0]) + len(arc.save()[0])
        if total > LIMIT: sys.exit('platinum_music.py: %s is too big for a battle' % name)
        print('platinum_music.py: %s is song %d, %d of %d KB, sound quality %d%%' % (name, slot, total // 1024, LIMIT // 1024, round(100 * sum(ratios) / len(ratios)) if ratios else 100))
    extra = add_stream(d); out = d.save()
    if extra:
        body, loop, n, rate, volume = extra; out += b'\0' * (-len(out) % 512); at = len(out)
        out += body + struct.pack('<8I', 0x4D525453, at, loop, n, rate, volume, 0, 0)
    open(path, 'wb').write(out)

if __name__ == '__main__': main(sys.argv[1])
