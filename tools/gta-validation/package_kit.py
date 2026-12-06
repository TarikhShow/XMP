#!/usr/bin/env python3
"""Build an owner-run validation KIT, optionally with seven verified CI binaries.
Never packages a GTA install or arbitrary runtime tree. No network access.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import zipfile

HERE = Path(__file__).resolve().parent


def verify_binary(path, expected):
    data = path.read_bytes()
    if len(data) != expected['bytes'] or hashlib.sha256(data).hexdigest() != expected['sha256']:
        raise ValueError(f"Hash/size mismatch: {expected['label']}")
    if len(data) < 128 or data[:2] != b'MZ':
        raise ValueError('Not PE')
    pe = struct.unpack_from('<I', data, 60)[0]
    if pe + 26 > len(data) or data[pe:pe+4] != b'PE\0\0':
        raise ValueError('Invalid PE signature')
    if struct.unpack_from('<H', data, pe+4)[0] != 0x14c or struct.unpack_from('<H', data, pe+24)[0] != 0x10b:
        raise ValueError('Not x86 PE32')


def build(output, artifact=None):
    expected = json.loads((HERE / 'expected-artifact.json').read_text())
    entries = {name: (HERE / name).read_bytes() for name in ('Invoke-Validation.ps1', 'README.md', 'expected-artifact.json', 'package_kit.py')}
    # When installed from a kit, LICENSE is adjacent; in the repository it is at root.
    license_path = HERE / 'LICENSE'
    if not license_path.exists():
        license_path = HERE.parents[1] / 'LICENSE'
    entries['LICENSE'] = license_path.read_bytes()
    included = []
    if artifact:
        artifact = Path(artifact).resolve()
        summaries = []
        for p in artifact.rglob('validation.json'):
            d = json.loads(p.read_text(encoding='utf-8-sig'))
            if d.get('mode') == 'patched' and d.get('sourceCommit') == expected['sourceCommit'] and d.get('upstreamCommit') == expected['upstreamCommit'] and d.get('build') == 'PASS' and d.get('controlBuild') == 'PASS':
                summaries.append(p)
        if len(summaries) != 1:
            raise ValueError('Need exactly one successful exact-source patched CI summary')
        summary_dir = summaries[0].parent
        for item in expected['files']:
            relative = item['path']
            path = summary_dir / 'xmp-control.exe' if item['label'] == 'xmp-control' else artifact / 'upstream/InstallFiles' / relative
            # Case-insensitive Windows layout is handled explicitly on Linux too.
            if not path.is_file():
                candidates = [p for p in artifact.rglob('*') if p.is_file() and p.relative_to(artifact).as_posix().lower() == path.relative_to(artifact).as_posix().lower()]
                if len(candidates) != 1:
                    raise ValueError(f"Missing exact artifact path: {relative}")
                path = candidates[0]
            verify_binary(path, item)
            entries['engine-overlay/' + relative] = path.read_bytes()
            included.append(relative)
        inventory = summary_dir / 'runtime-binaries.json'
        if not inventory.is_file():
            raise ValueError('Full original runtime-binaries.json missing; annotation excerpt is not sufficient')
        json.loads(inventory.read_text(encoding='utf-8-sig'))
        entries['runtime-binaries.json'] = inventory.read_bytes()
        entries['ci-validation.json'] = summaries[0].read_bytes()
    entries['PACKAGE-STATUS.json'] = (json.dumps({
        'classification': 'NOT IMPLEMENTED as a complete runnable engine package',
        'type': 'owner-run diagnostic kit' if not included else 'verified seven-binary overlay plus diagnostic kit',
        'sourceCommit': expected['sourceCommit'], 'binariesIncluded': included,
        'completeRuntimeIncluded': False, 'gtaIncluded': False,
        'runtimeExecution': 'BLOCKED until an authorized machine, legitimate GTA and complete matching runtime are supplied',
        'payloadSha256': {name: hashlib.sha256(data).hexdigest() for name, data in sorted(entries.items())},
    }, indent=2) + '\n').encode()
    output = Path(output)
    if output.exists():
        raise ValueError('Refusing to overwrite an existing kit')
    output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(output, 'x', compression=zipfile.ZIP_DEFLATED) as z:
        for name, data in sorted(entries.items()):
            info = zipfile.ZipInfo(name, date_time=(2026, 12, 5, 0, 0, 0))
            info.compress_type = zipfile.ZIP_DEFLATED
            z.writestr(info, data)
    return hashlib.sha256(output.read_bytes()).hexdigest()


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True)
    parser.add_argument('--artifact', help='Extracted root of patched artifact 15996415626, NOT a GTA/runtime folder')
    args = parser.parse_args()
    print(build(args.output, args.artifact))
