#!/usr/bin/env python3
"""SIMULATED patch contracts against exact source; no Windows/game runtime."""
import importlib.util
import pathlib
import sys
import tempfile

sys.dont_write_bytecode = True
ROOT = pathlib.Path(__file__).resolve().parents[1]
spec = importlib.util.spec_from_file_location('native_patch', ROOT / 'scripts/apply-native-client.py')
patch = importlib.util.module_from_spec(spec)
spec.loader.exec_module(patch)
original = (pathlib.Path(sys.argv[1]) / patch.NAME).read_bytes()
with tempfile.TemporaryDirectory() as directory:
    root = pathlib.Path(directory)
    target = root / patch.NAME
    target.parent.mkdir(parents=True)
    target.write_bytes(original)
    patch.apply(root)
    applied = target.read_bytes()
    assert applied.count(b'm_pCommands->Add("xmpstatus"') == 1
    assert b'network && network->IsConnected()' in applied
    assert b'core.IsNetworkReady()' in applied
    assert b'}, false, false);' in applied
    assert (target.parent / 'XmpNativeStatus.h').read_bytes() == (ROOT / 'engine/XmpNativeStatus.h').read_bytes()
    try:
        patch.apply(root)
        raise AssertionError('reapplication accepted')
    except RuntimeError:
        assert target.read_bytes() == applied
    # Later anchor drift must not leave the earlier include replacement behind.
    target.write_bytes(original.replace(patch.EDITS[1][0].encode(), b'// drift'))
    before = target.read_bytes()
    try:
        patch.apply(root)
        raise AssertionError('drift accepted')
    except RuntimeError:
        assert target.read_bytes() == before
print('SIMULATED: pinned-source application, repeat/drift rejection and header copy verified; no game execution')
