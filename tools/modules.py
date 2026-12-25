"""The game's programs: the resident one, 1ST.BIN, and the overlays it loads over its own start-up data.

An overlay file starts with a sector of entries, four longs each: first sector, number of sectors, where
it is loaded, 0. In every one of them the first entry is the code; the rest is maps, pictures and sound.
"""
import struct

import disc

SECTOR = 2048
RESIDENT = 0x06004000
# name -> file
FILES = {
    'main': '1ST.BIN',
    'title': 'TITLE.ALL',
    'select': 'SEL_DEMO.ALL',
    'movie': 'MOVIE.BIN',
    'stage1': 'ALL.ST1',
    'stage2': 'ALL.ST2',
    'stage3': 'ALL.ST3',
    'stage4': 'ALL.ST4',
    'stage5': 'ALL.ST5',
    'stage6': 'ALL.ST6',
    'stage7': 'ALL.ST7',
    'ending': 'END.ALL',
    'ranking': 'RANK.ALL',
    'error': 'ERR.ALL',
}
STAGES = [f'stage{i}' for i in range(1, 8)]


class Module:
    def __init__(self, name):
        self.name, self.file = name, FILES[name]
        self.whole = disc.read(self.file)
        if name == 'main':
            self.at, self.base, self.data = 0, RESIDENT, self.whole
        else:
            first, count, self.base, zero = struct.unpack('>4I', self.whole[:16])
            self.at = first * SECTOR
            self.data = self.whole[self.at:self.at + count * SECTOR]
        self.end = self.base + len(self.data)

    def has(self, a):
        return self.base <= a < self.end

    def half(self, a):
        o = a - self.base
        return self.data[o] << 8 | self.data[o + 1]

    def long(self, a):
        return self.half(a) << 16 | self.half(a + 2)
