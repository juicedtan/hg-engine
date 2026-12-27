#!/usr/bin/env python3
"""Turns phone contact 25 (Juggler Irwin) into Juice in tel/pmtel_book.dat. Runs in every build, doing it twice changes nothing."""
import struct, sys

ENTRY, IRWIN, IRWIN_TRAINER, JUICE_CLASS, JUICE_TRAINER = '<BBBBHHHHBBBBBBBB', 25, 7, 138, 738

path = sys.argv[1]
data = bytearray(open(path, 'rb').read())
size = struct.calcsize(ENTRY)
count = struct.unpack_from('<I', data, 0)[0]
at = 4 + IRWIN * size
if count != 75 or len(data) < 4 + count * size: sys.exit('juice_phone.py: the phone book looks different')
e = list(struct.unpack_from(ENTRY, data, at))
if e[0] == IRWIN and e[4] == JUICE_TRAINER: sys.exit(0)
if e[0] != IRWIN or e[4] != IRWIN_TRAINER: sys.exit('juice_phone.py: contact 25 is not Irwin')
# alphabetical order: Jack to Josh move up one, Juice goes after Josh
old, last = e[13], 42
for i in range(count):
    p = 4 + i * size + 17 # the second of the four sort numbers
    if old < data[p] <= last: data[p] -= 1
e[3], e[4] = JUICE_CLASS, JUICE_TRAINER # class name in the list, and Irwin on Route 35 no longer finds a phone entry
e[5] = 0        # no home map
e[11] = 3       # he never calls by himself (the game only picks from groups 0 to 2)
e[12] = 0       # first when sorted by title
e[13] = last
e[14] = 0       # first when sorted by location
struct.pack_into(ENTRY, data, at, *e)
open(path, 'wb').write(data)
print('Juice is in the phone book.')
