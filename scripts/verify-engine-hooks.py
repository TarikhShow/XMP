#!/usr/bin/env python3
"""Pinned-source patch contract checks; does NOT compile or execute C++/Windows."""
import hashlib
import importlib.util
import json
import pathlib
import shutil
import sys
import tempfile
sys.dont_write_bytecode = True
root = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('xmp_patch', root / 'scripts/apply-bridge.py')
module = importlib.util.module_from_spec(spec)
spec.loader.exec_module(module)
source = pathlib.Path(sys.argv[1])
with tempfile.TemporaryDirectory() as tmp:
    target = pathlib.Path(tmp)
    for name in module.PATCHES:
        p = target / name
        p.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(source / name, p)
    before = {n: hashlib.sha256((target / n).read_bytes()).hexdigest() for n in module.PATCHES}
    module.apply(target)
    assert all('XmpBridge::' in (target / n).read_text() for n in module.PATCHES)
    game = (target / 'Client/mods/deathmatch/logic/CClientGame.cpp').read_text()
    assert game.count('XmpBridge::Emit("gameInitialized")') == 1
    assert 'g_pCore->GetGame()->Initialize();\n            XmpBridge::Emit("gameInitialized");' in game
    resources = (target / 'Client/mods/deathmatch/logic/CResourceFileDownloadManager.cpp').read_text()
    assert '#define XMP_BRIDGE_SOURCE "game"' in resources
    assert resources.count('XmpBridge::Emit("resourceLoading")') == 1
    assert 'if (m_PendingFileDownloadList.empty() && m_ActiveFileDownloadList.empty()) XmpBridge::Emit("resourceLoading");\n    m_PendingFileDownloadList.push_back(pResourceFile);' in resources
    after = {n: hashlib.sha256((target / n).read_bytes()).hexdigest() for n in module.PATCHES}
    try:
        module.apply(target)
    except RuntimeError:
        pass
    else:
        raise AssertionError('Repeated patch was not rejected')
    assert after == {n: hashlib.sha256((target / n).read_bytes()).hexdigest() for n in module.PATCHES}
    for n in module.PATCHES:
        shutil.copyfile(source / n, target / n)
    p = target / 'Client/mods/deathmatch/logic/CClientGame.cpp'
    p.write_text(p.read_text().replace('            Event_OnIngameAndConnected();', '            CHANGED_ANCHOR();'))
    changed = {n: hashlib.sha256((target / n).read_bytes()).hexdigest() for n in module.PATCHES}
    try:
        module.apply(target)
    except RuntimeError:
        pass
    else:
        raise AssertionError('Source drift was not rejected')
    assert changed == {n: hashlib.sha256((target / n).read_bytes()).hexdigest() for n in module.PATCHES}
print(json.dumps({'status': 'PASS', 'scope': 'Pinned upstream source patch contracts, NOT native compilation/runtime', 'checks': ['all hooks apply', 'repeat rejected', 'source drift rejected before source mutation'], 'upstreamSha': '1872235d9331ad74ba7f57de49e8346a55580be6'}, indent=2))
