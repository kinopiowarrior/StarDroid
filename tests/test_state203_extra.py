#!/usr/bin/env python3
"""Check portable fields with independently packed recorder-shaped rows and deliberate mismatches."""
import struct
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'tools'))
from state203_extra import compare_extra, local_diagnostics

def pack(fmt, *args):
    return struct.pack('<'+fmt, *args)


class ExtraChecks(unittest.TestCase):
    def test_trigger_wait_and_ignored_session_identity(self):
        prefix = pack('H', 15) + b''.join(pack('BI', n==2, 210 if n==2 else 0) for n in range(8))
        windows = prefix + pack('iiBB', 8, 7, 3, 1)
        local = bytearray(prefix + bytes([1]))
        def compare():
            return compare_extra({9: windows}, {0x8009: local})['triggers']
        self.assertEqual(compare(), {'compared':18,'differences':0,'first':None})
        struct.pack_into('<I', local, 2+2*5+1, 168)
        self.assertEqual(compare()['first'], {'field':'player[2].timer','windows':210,'local':168})

    def test_active_eud_host_domain(self):
        base=0x58a364
        local=pack('BBIIIi', 1,1,3,4,0xff,22)+pack('4I', base,10,base+8,33)
        core=pack('IQ', 1,0x100000)+bytes(144)+bytes(3)+pack('I',0)
        host=(pack('I',2)+pack('IIQIIIBI',base,4,0xced,0,base,4,1,11)
              +pack('IIQIIIB',base+4,2,0xdead,0,base+4,12,2)+pack('II',55,33)+bytes(56))
        windows={10:core,11:host}
        result=compare_extra(windows,{0x800a:local})
        self.assertEqual(result['eud']['differences'],0)
        self.assertEqual(result['eud-hosts'],{'compared':2,'differences':1,'first':{
            'field':'address[0x0058a364]','windows':11,'local':10}})
        self.assertEqual(local_diagnostics({0x800a:local})['firstRecoveryAddress'],0xff)
        self.assertRaises(ValueError,local_diagnostics,{0x800a:local+pack('2I',base,0)})
        self.assertRaises(ValueError,compare_extra,{10:core[:-1]},{0x800a:local})
        self.assertRaises(ValueError,compare_extra,{11:host[:-1]},{0x800a:local})
        self.assertEqual(compare_extra({}, {0x800a:local}),{})

    def test_ai_regions_records_and_unit_projection(self):
        # Native owner row, one stripped/normalized region record, one unit.
        prefix=pack('iiI', 5, 19, 1)+pack('III',3,188,1)+bytes(2500)+pack('Q',1)+bytes(32)+pack('II',1,2)+bytes(80)
        row=pack('IIIQIQiiIIIIIiiIII',17,42,3,0xff0a0110,0,12341234,2,-1,11,190,12,1,2,-150,84,99,303,23)
        windows=prefix+pack('I',1)+row
        local=bytearray(pack('3I',5,19,1)+pack('IIIIIIIIIIiiIII',17,42,3,0xff0a0110,0,11,190,12,1,2,-150,84,99,303,23))
        def compare():
            return compare_extra({12:windows},{0x800c:local})['ai']
        self.assertEqual(compare(),{'compared':17,'differences':0,'first':None})
        struct.pack_into('<i',local,12+10*4,-149)
        self.assertEqual(compare()['first'],{'field':'unit[17].targetX','windows':-150,'local':-149})
        self.assertRaises(ValueError,compare_extra,{12:windows[:-1]},{0x800c:local})


if __name__=='__main__':
    unittest.main()
