#!/usr/bin/env python3
"""Takes map scripts out of your own rom.nds, so that data/scr_seq/*_patch.s can add to them without a copy of the game's scripts in this repo."""
import hashlib, os, sys
import ndspy.narc, ndspy.rom

SCRIPTS = {116: 'c84d967f9de86565f1896aae2304ea73', # Safari Zone Gate
           37: '7898380056f5f3969d2ebd25da2c77d7',  # Ruins of Alph
           114: 'f9366ab9ab2be2ccf6f072bbfde6a5a8', # Tohjo Falls, Giovanni
           892: '5de4dacb1de02778e4a58fc6dbfb1834', # Bill's house
           92: 'ab29ade4f178840d892857b65a562b32',  # Ilex Forest
           131: 'b602f7824ce14cdda9776abd410a91ee', # Sinjoh Ruins, Mystri Stage
           141: '370106f0120daa71a1626644b0f01783', # item balls
           874: 'a3e31f922a325b3fab73f52c7cbeac90'} # Kurt's house

rom, folder = sys.argv[1:3]
files = ndspy.narc.NARC(ndspy.rom.NintendoDSRom.fromFile(rom).getFileByName('a/0/1/2')).files
os.makedirs(folder, exist_ok=True)
for number, md5 in SCRIPTS.items():
    if hashlib.md5(files[number]).hexdigest() != md5: sys.exit('rom_scripts.py: script %d in %s is not the original one' % (number, rom))
    with open('%s/%03d.bin' % (folder, number), 'wb') as f: f.write(files[number])
open(folder + '/done', 'w').close()
