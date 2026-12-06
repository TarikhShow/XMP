#!/usr/bin/env python3
"""SIMULATED package fixture tests. Actual Windows builds are separate CI gates."""
import importlib.util
import json
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
import zipfile
spec=importlib.util.spec_from_file_location('runtime',Path(__file__).with_name('package-native-runtime.py'))
runtime=importlib.util.module_from_spec(spec);spec.loader.exec_module(runtime)
COMMIT='a'*40


def binary(machine=0x14c):
    data=bytearray(512);data[:2]=b'MZ';struct.pack_into('<I',data,60,128);data[128:132]=b'PE\0\0'
    struct.pack_into('<HH',data,132,machine,0);struct.pack_into('<H',data,148,224);struct.pack_into('<H',data,152,0x10b)
    return data


class Tests(unittest.TestCase):
    def fixture(self, folder):
        up=folder/'upstream';evidence=folder/'evidence';evidence.mkdir();(up/'vendor').mkdir(parents=True)
        (up/'LICENSE').write_text('fixture license');(up/'Shared/data').mkdir(parents=True);(up/'Shared/data/eula.txt').write_text('fixture EULA')
        summary={'sourceCommit':COMMIT,'upstreamCommit':runtime.PIN,'mode':'patched','build':'PASS','controlBuild':'PASS','binaries':[]}
        for name in runtime.REQUIRED:
            if name in ('XMP.exe','tools/xmp-control.exe'):continue
            p=up/'InstallFiles'/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes(binary())
        for prefix in ['mta/cgui/','mta/locale/','mta/data/','mta/cef/locales/','skins/']:
            p=up/'InstallFiles'/prefix/'fixture.txt';p.parent.mkdir(parents=True,exist_ok=True);p.write_text('fixture only')
        for label,path in runtime.PRIMARY.items():summary['binaries'].append({'file':label,'sha256':runtime.digest(up/'InstallFiles'/path)})
        for label,name in [('native-owner','XMP.exe'),('xmp-control','xmp-control.exe')]:
            p=evidence/name;p.write_bytes(binary());summary['binaries'].append({'file':label,'sha256':runtime.digest(p)})
        (evidence/'validation.json').write_text(json.dumps(summary))
        return up,evidence

    def test_fixture_package_all_files_and_manifest(self):
        with tempfile.TemporaryDirectory() as d:
            folder=Path(d);up,evidence=self.fixture(folder)
            with patch.object(runtime.subprocess,'check_output',side_effect=[COMMIT,runtime.PIN]):result=runtime.package(up,evidence,folder/'out')
            manifest=json.loads((folder/'out/runtime/runtime-manifest.json').read_text())
            self.assertTrue(manifest['fullComposeOutput']);self.assertFalse(manifest['gameIncluded'])
            for f in manifest['files']:
                p=folder/'out/runtime'/f['path'];self.assertEqual(runtime.digest(p),f['sha256']);self.assertEqual(p.stat().st_size,f['bytes'])
            with zipfile.ZipFile(folder/'out'/result['archive']) as z:self.assertIn('XMP.exe',z.namelist());self.assertIn('runtime-manifest.json',z.namelist())

    def test_missing_dependency_is_failure(self):
        with tempfile.TemporaryDirectory() as d:
            folder=Path(d);up,evidence=self.fixture(folder);(up/'InstallFiles/mta/netc.dll').unlink()
            with patch.object(runtime.subprocess,'check_output',side_effect=[COMMIT,runtime.PIN]):
                with self.assertRaisesRegex(ValueError,'Missing runtime dependency'):runtime.package(up,evidence,folder/'out')

    def test_no_gta_no_mismatched_binaries(self):
        for problem in ['gta','tamper']:
            with self.subTest(problem=problem),tempfile.TemporaryDirectory() as d:
                folder=Path(d);up,evidence=self.fixture(folder)
                if problem=='gta':(up/'InstallFiles/gta_sa.exe').write_bytes(binary())
                else:(up/'InstallFiles/mta/core.dll').write_bytes(b'wrong build')
                with patch.object(runtime.subprocess,'check_output',side_effect=[COMMIT,runtime.PIN]):
                    with self.assertRaises(ValueError):runtime.package(up,evidence,folder/'out')

    def test_wrong_source_rejected(self):
        with tempfile.TemporaryDirectory() as d:
            folder=Path(d);up,evidence=self.fixture(folder)
            with patch.object(runtime.subprocess,'check_output',side_effect=['b'*40,runtime.PIN]):
                with self.assertRaisesRegex(ValueError,'same-commit'):runtime.package(up,evidence,folder/'out')


if __name__=='__main__':unittest.main(verbosity=2)
