#!/usr/bin/env python3
"""Create an immutable-engine inventory after compose_files; runtime config is excluded."""
import hashlib
import json
import pathlib
import sys

root = pathlib.Path(sys.argv[1]).resolve()
files = []
for p in sorted(root.rglob('*')):
    if p.is_symlink():
        raise RuntimeError('Symlink in distribution')
    if not p.is_file():
        continue
    rel = p.relative_to(root).as_posix()
    if any(part.lower() in ('config', 'logs', 'screenshots', 'resources', 'cache') for part in p.relative_to(root).parts):
        continue
    files.append({'path': rel, 'bytes': p.stat().st_size, 'sha256': hashlib.sha256(p.read_bytes()).hexdigest()})
if not files or not (root / 'Multi Theft Auto.exe').is_file():
    raise RuntimeError('Composed engine missing')
pathlib.Path(sys.argv[2]).write_text(json.dumps({'schema': 1, 'engineSha': '1872235d9331ad74ba7f57de49e8346a55580be6', 'bridgeVersion': 1, 'files': files}, indent=2) + '\n')
