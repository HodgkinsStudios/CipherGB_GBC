#!/usr/bin/env python3
import unittest
from gambatte_hex import GLYPHS,expected_hex,evaluate,dma_fixture_glyphs

def display(text):
    pixels=[0xffffff]*(160*144)
    for i,c in enumerate(text):
        for y,row in enumerate(GLYPHS[c]):
            for x in range(8):
                pixels[y*160+i*8+x]=0 if row&(128>>x) else 0xffffff
    return pixels
class OracleTest(unittest.TestCase):
    def test_filename(self):
        self.assertEqual(expected_hex('case_dmg08_outF_cgb04c_out0a.gbc'),'0A')
        self.assertEqual(expected_hex('case_dmg08_cgb04c_out0123456789abcdef0123.gbc'),'0123456789ABCDEF0123')
        for name in ('case_dmg08_out1.gbc','case_cgb04c_outaudio1.gbc','case_outF.gbc','case_cgb04c_outG.gbc'):
            self.assertIsNone(expected_hex(name))
    def test_all_glyphs(self):
        s='0123456789ABCDEF';self.assertEqual(evaluate(display(s),s),(True,s,0))
        ok,decoded,diff=evaluate(display('5F'),'6F');self.assertFalse(ok);self.assertEqual(decoded,'5F');self.assertGreater(diff,0)
    def test_validated_dma_font(self):
        # Synthetic font table from the independently inspected fixture rows.
        actual=dict(GLYPHS, **{'5':(0,127,64,64,126,1,1,126),
          '6':(0,127,64,64,127,65,65,127), '7':(0,127,1,2,4,8,16,16),
          'A':(0,8,34,65,127,65,65,65)})
        raw=bytearray(0x8000)
        raw[0x7a00:0x7b00]=bytes(x for c in actual for row in actual[c] for x in (row,row))
        glyphs=dma_fixture_glyphs(raw)
        px=display('6'); px[1*160+7]=px[4*160+7]=0
        self.assertEqual(evaluate(px,'6',glyphs),(True,'6',0))
        self.assertFalse(evaluate(px,'6')[0])
        self.assertFalse(evaluate(px,'5',glyphs)[0])
        raw[0x7aa0:0x7b00]=bytes(96)
        self.assertNotIn('A',dma_fixture_glyphs(raw))
        raw[0x7a80:0x7b00]=bytes(128)
        self.assertNotIn('8',dma_fixture_glyphs(raw))
        raw[0x7a01]^=1
        with self.assertRaises(ValueError): dma_fixture_glyphs(raw)
    def test_wrong_colour(self):
        px=display('A');px[0]=0xff0000;self.assertEqual(evaluate(px,'A'),(False,'?',1))
    def test_no_false_blank_pass(self):
        self.assertFalse(evaluate([0xffffff]*23040,'0')[0]);self.assertFalse(evaluate([0]*23040,'0')[0])
if __name__=='__main__':unittest.main()
