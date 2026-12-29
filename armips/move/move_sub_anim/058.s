.nds
.thumb

.include "armips/include/animscriptcmd.s"

.create "build/move/move_sub_anim/1_058", 0

// Volcanic ash with a screen shake
// particles: 546 gray ash, 547 embers, both made by scripts/ash_particles.py

a061_058:
    initspriteresource
    loadspriteresource 0
    loadspriteresource 1
    loadspriteresource 2
    loadspriteresource 3
    loadspritemaybe 4, 0, 0, 0
    loadspritemaybe 5, 0, 1, 1
    loadspritemaybe 6, 0, 2, 2
    loadspritemaybe 7, 0, 3, 3
    callfunction 78, 1, 0, "NaN", "NaN", "NaN", "NaN", "NaN", "NaN", "NaN", "NaN", "NaN"
    loadparticle 0, 546
    loadparticle 1, 547
    waitstate
    unloadspriteresource
    resetsprite 0
    resetsprite 1
    resetsprite 2
    resetsprite 3
    // smoky dark screen
    callfunction 33, 5, 0, 1, 0, 10, 5286, "NaN", "NaN", "NaN", "NaN", "NaN"
    waitstate
    // low rumble
    playsepan 1973, 0
    addparticle 0, 0, 0
    addparticle 0, 1, 0
    addparticle 1, 0, 0
    // shake the screen
    callfunction 68, 5, 0, 5, 0, 4, 3, "NaN", "NaN", "NaN", "NaN", "NaN"
    waitstate
    waitparticle
    unloadparticle 0
    unloadparticle 1
    callfunction 33, 5, 0, 1, 10, 0, 5286, "NaN", "NaN", "NaN", "NaN", "NaN"
    waitstate
    end

.close
