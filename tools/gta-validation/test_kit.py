"""SIMULATED packaging checks only; no Windows/GTA/IPC execution."""
import hashlib
import json
from pathlib import Path
import struct
import tempfile
import unittest
import zipfile
import package_kit


class KitTests(unittest.TestCase):
    def test_reproducible_source_only_kit(self):
        with tempfile.TemporaryDirectory() as d:
            a, b = Path(d)/'a.zip', Path(d)/'b.zip'
            self.assertEqual(package_kit.build(a), package_kit.build(b))
            with zipfile.ZipFile(a) as z:
                status = json.loads(z.read('PACKAGE-STATUS.json'))
                self.assertEqual(status['binariesIncluded'], [])
                self.assertFalse(status['gtaIncluded'])
                self.assertFalse(status['completeRuntimeIncluded'])
                self.assertFalse(any(n.lower().endswith(('.exe', '.dll')) for n in z.namelist()))
                for name, digest in status['payloadSha256'].items():
                    self.assertEqual(hashlib.sha256(z.read(name)).hexdigest(), digest)
            with self.assertRaises(ValueError):
                package_kit.build(a)

    def test_reference_is_actual_phase4_manifest(self):
        root = Path(__file__).resolve().parents[2]
        expected = json.loads((package_kit.HERE/'expected-artifact.json').read_text())
        actual = json.loads((root/'docs/architecture/evidence/phase4/final/patched/validation.json').read_text())
        self.assertEqual(expected['sourceCommit'], actual['sourceCommit'])
        for item in expected['files']:
            match = next(x for x in actual['binaries'] if x['file'] == item['label'])
            self.assertEqual(item['sha256'], match['sha256'])
            self.assertEqual(item['bytes'], match['bytes'])
        self.assertEqual(len(expected['files']), 7)

    def test_missing_wrong_source_artifact_rejected_before_output(self):
        with tempfile.TemporaryDirectory() as d:
            folder=Path(d)/'artifact';folder.mkdir()
            (folder/'validation.json').write_text(json.dumps({'mode':'patched','build':'PASS','sourceCommit':'wrong'}))
            out=Path(d)/'rejected.zip'
            with self.assertRaises(ValueError):
                package_kit.build(out, folder)
            self.assertFalse(out.exists())

    def test_hash_and_pe_checks(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/'fixture.bin'
            data=bytearray(256);data[:2]=b'MZ';struct.pack_into('<I',data,60,128)
            data[128:132]=b'PE\0\0';struct.pack_into('<H',data,132,0x14c);struct.pack_into('<H',data,152,0x10b)
            p.write_bytes(data)
            exp={'label':'SIMULATED fixture','bytes':len(data),'sha256':hashlib.sha256(data).hexdigest()}
            package_kit.verify_binary(p,exp)
            p.write_bytes(data+b'changed')
            with self.assertRaises(ValueError): package_kit.verify_binary(p,exp)
            struct.pack_into('<H',data,132,0x8664);p.write_bytes(data)
            exp['sha256']=hashlib.sha256(data).hexdigest()
            with self.assertRaises(ValueError): package_kit.verify_binary(p,exp)


if __name__ == '__main__':
    unittest.main(verbosity=2)
