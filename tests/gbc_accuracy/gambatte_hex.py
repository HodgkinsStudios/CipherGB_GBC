"""CGB-C hexadecimal LCD oracle for Gambatte hardware tests.
Reference protocol: c-sp/game-boy-test-roms src/howto/gambatte.md and
pokemon-speedrunning/gambatte-core d819bad196 test/testrunner.cpp.
Each character occupies one 8x8 tile at the top of the LCD. Match at RGB5
precision; reject other models, audio tests and non-hex result formats.
"""
import re
# 8-bit rows, leftmost pixel at bit 7; 1 means black, 0 white.
GLYPHS = {
 '0': (0,127,65,65,65,65,65,127), '1': (0,8,8,8,8,8,8,8),
 '2': (0,127,1,1,127,64,64,127), '3': (0,127,1,1,63,1,1,127),
 '4': (0,65,65,65,127,1,1,1), '5': (0,127,64,64,127,1,1,127),
 '6': (0,126,64,64,126,65,65,127), '7': (0,127,1,1,1,1,1,1),
 '8': (0,62,65,65,62,65,65,62), '9': (0,127,65,65,127,1,1,127),
 'A': (0,8,20,34,127,65,65,65), 'B': (0,126,65,65,126,65,65,126),
 'C': (0,62,65,64,64,64,65,62), 'D': (0,126,65,65,65,65,65,126),
 'E': (0,127,64,64,127,64,64,127), 'F': (0,127,64,64,127,64,64,64),
}
def expected_hex(name):
    m=re.search(r'cgb04c_out([0-9a-f]{1,20})\.(?:gb|gbc)$',name,re.I)
    return m.group(1).upper() if m else None

# The DMG08 OAM-DMA fixtures include a font at 0x7a00. Validate
# the complete table before using it: short decimal/octal variants pad unused glyphs with zero tiles. Never infer glyphs from
# the emulator's rendered output, and keep the legacy default for other
# suites until their fixture fonts have been audited independently.
def dma_fixture_glyphs(rom):
    actual = dict(GLYPHS, **{
        '5': (0,127,64,64,126,1,1,126),
        '6': (0,127,64,64,127,65,65,127),
        '7': (0,127,1,2,4,8,16,16),
        'A': (0,8,34,65,127,65,65,65),
    })
    for alphabet in ('0123456789ABCDEF','0123456789','01234567'):
        table = bytes(x for c in alphabet for row in actual[c] for x in (row,row))
        table += bytes(256-len(table))
        if rom[0x7a00:0x7b00] == table:
            return {c:actual[c] for c in alphabet}
    raise ValueError('unrecognized DMA fixture font')

def evaluate(pixels, expected, glyphs=None):
    """Return exact RGB5 match, decoded text (unknown tiles '?'), mismatch count."""
    if not expected or len(expected)>20 or len(pixels)!=160*144:
        raise ValueError('invalid hexadecimal test input')
    glyphs = GLYPHS if glyphs is None else glyphs
    if any(c not in glyphs for c in expected):
        raise ValueError("expected glyph absent from validated font")
    decoded=[]; mismatches=0
    for i, char in enumerate(expected):
        tile=tuple(int(pixels[y*160+i*8+x]) & 0xf8f8f8 for y in range(8) for x in range(8))
        def pattern(c):
            return tuple(0 if row & (128>>x) else 0xf8f8f8 for row in glyphs[c] for x in range(8))
        mismatches+=sum(a!=b for a,b in zip(tile,pattern(char)))
        decoded.append(next((c for c in glyphs if tile==pattern(c)),'?'))
    return mismatches==0,''.join(decoded),mismatches
