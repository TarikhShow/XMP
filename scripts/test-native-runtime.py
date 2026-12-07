#!/usr/bin/env python3
"""SIMULATED source/patch contracts, not a build or a GTA session."""
import hashlib
import importlib.util
import pathlib
import sys
import tempfile
sys.dont_write_bytecode = True
ROOT=pathlib.Path(__file__).resolve().parents[1]
def load(name):
 spec=importlib.util.spec_from_file_location(name,ROOT/'scripts'/f'{name}.py')
 module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module);return module
bridge=load('apply-bridge');native=load('apply-native-client');runtime=load('apply-native-runtime')
source=pathlib.Path(sys.argv[1])
names=set(runtime.PATCHES)|set(bridge.PATCHES)|{native.NAME}
with tempfile.TemporaryDirectory() as tmp:
 root=pathlib.Path(tmp)
 for name in names:
  p=root/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_bytes((source/name).read_bytes())
 native.apply(root);bridge.apply(root)
 originals={name:(root/name).read_bytes() for name in names}
 def hashes():return {str(p.relative_to(root)):hashlib.sha256(p.read_bytes()).hexdigest() for p in root.rglob('*') if p.is_file()}
 runtime.apply(root)
 patched=hashes()
 assert (root/'Client/core/XmpNative/Menu.cpp').is_file()
 assert not (root/'Client/core/XmpNative/control-client.cpp').exists()
 assert 'GetLocalPlayer()' in (root/'Client/mods/deathmatch/CClient.cpp').read_text()
 assert 'GetGame()->Initialize()' in (root/'Client/mods/deathmatch/logic/CClientGame.cpp').read_text()
 assert 'XmpNative::MenuVisible() ||' in (root/'Client/core/CCore.cpp').read_text()
 assert 'XMP-CreateProcess-session-preservation' in (root/'Client/loader/MainFunctions.cpp').read_text()
 assert 'if (XmpNative::CooperativeShutdown()) ExitProcess(0)' in (root/'Client/core/CCore.cpp').read_text()
 assert 'XmpNative::MenuVisible() || m_bCursorToggleControls' in (root/'Client/core/CCore.cpp').read_text()
 assert '(*it)->GetPing()' in (root/'Client/mods/deathmatch/CClient.cpp').read_text()
 assert 'query.offset' in (root/'Client/mods/deathmatch/CClient.cpp').read_text()
 assert 'm_MouseClickHandlers[eventChannel](NewArgs)' in (root/'Client/gui/CGUI_Impl.cpp').read_text(encoding='latin-1')
 assert 'GetDownloadedSize()' in (root/'Client/mods/deathmatch/CClient.cpp').read_text()
 assert 'm_xmpDownloaded = downloadedSizeTotal;' in (root/'Client/mods/deathmatch/logic/CTransferBox.cpp').read_text()
 assert 'const std::string& GetTargetHost()' in (root/'Client/core/CConnectManager.h').read_text()
 assert '!XmpNative::OpenMenu()' in (root/'Client/core/CMessageLoopHook.cpp').read_text(encoding='latin-1')

 try:runtime.apply(root)
 except RuntimeError:pass
 else:raise AssertionError('Repeat accepted')
 assert hashes()==patched
 for name,data in originals.items():(root/name).write_bytes(data)
 # Late anchor failure must not partly modify the earlier core files.
 last='Client/mods/deathmatch/logic/CResourceFileDownloadManager.cpp'
 p=root/last;p.write_text(p.read_text().replace(runtime.PATCHES[last][-1][0],'// upstream drift'))
 before=hashes()
 try:runtime.apply(root)
 except RuntimeError:pass
 else:raise AssertionError('Drift accepted')
 assert hashes()==before
print('SIMULATED: native/bridge/runtime patch composition, copied assets, duplicate and late-drift atomic source validation succeeded')
