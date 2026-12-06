#!/usr/bin/env python3
"""Create an offline SOURCE handoff, never a fake executable/installer."""
import hashlib
import json
import pathlib
import subprocess

root = pathlib.Path(__file__).resolve().parents[1]
if subprocess.check_output(['git', 'status', '--porcelain'], cwd=root).strip():
    raise SystemExit('Commit reviewed source/evidence before packaging')
version = json.loads((root / 'launcher/package.json').read_text())['version']
commit = subprocess.check_output(['git', 'rev-parse', 'HEAD'], cwd=root).decode().strip()
out = root / 'artifacts'
out.mkdir(exist_ok=True)
archive = out / f'XMP-{version}-source.zip'
subprocess.run(['git', 'archive', '--format=zip', '--prefix=XMP-source/', '-o', str(archive), commit], cwd=root, check=True)
sha = hashlib.sha256(archive.read_bytes()).hexdigest()
(archive.with_suffix('.zip.sha256')).write_text(f'{sha}  {archive.name}\n')
metadata = {'version': version, 'sourceCommit': commit, 'status': 'PARTIALLY READY', 'kind': 'SOURCE ONLY — NOT A WINDOWS INSTALLER OR EXECUTABLE RC', 'bytes': archive.stat().st_size, 'sha256': sha, 'windowsBuild': 'BLOCKED: local MSVC/runtime absent; uploading updated workflow not authorized', 'gameConnection': 'NOT PROVEN'}
(out / 'handoff.json').write_text(json.dumps(metadata, indent=2) + '\n')
print(json.dumps(metadata, indent=2))
