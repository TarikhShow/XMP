#!/usr/bin/env python3
"""Package complete clean upstream compose output; never accepts a GTA install.
No downloads. Run only after actual Windows validation from this checkout.
"""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import struct
import subprocess
import zipfile

ROOT = Path(__file__).resolve().parents[1]
PIN = '1872235d9331ad74ba7f57de49e8346a55580be6'
PRIMARY = {'core':'mta/core.dll','client':'mods/deathmatch/client.dll','cgui':'mta/cgui.dll','game_sa':'mta/game_sa.dll','multiplayer_sa':'mta/multiplayer_sa.dll','engine-bootstrap':'Multi Theft Auto.exe'}
REQUIRED = list(PRIMARY.values()) + ['mta/netc.dll','mta/pthread.dll','mta/cefweb.dll','mta/libcef.dll','mta/icudtl.dat','mta/resources.pak','mta/chrome_100_percent.pak','mta/chrome_200_percent.pak','mods/deathmatch/lua5.1c.dll','mods/deathmatch/pcre2.dll','XMP.exe','tools/xmp-control.exe']


def digest(p):
    h = hashlib.sha256()
    with p.open('rb') as f:
        for block in iter(lambda: f.read(1024*1024), b''): h.update(block)
    return h.hexdigest()


def pe(path):
    b = path.read_bytes()
    if len(b)<128 or b[:2]!=b'MZ': raise ValueError(f'Invalid PE: {path.name}')
    off=struct.unpack_from('<I',b,60)[0]
    if b[off:off+4]!=b'PE\0\0': raise ValueError('Invalid PE signature')
    machine,sections=struct.unpack_from('<HH',b,off+4)
    optional=off+24;magic=struct.unpack_from('<H',b,optional)[0]
    arch={0x14c:'x86',0x8664:'x64',0xaa64:'arm64'}.get(machine)
    if not arch or magic not in (0x10b,0x20b): raise ValueError('Unknown PE architecture')
    size=struct.unpack_from('<H',b,off+20)[0]; table=optional+size
    def rva(value):
        for i in range(sections):
            vsize,va,rawsize,raw=struct.unpack_from('<IIII',b,table+i*40+8)
            if va<=value<va+max(vsize,rawsize): return raw+value-va
        raise ValueError('Unmapped import RVA')
    imports=[];directory=optional+(96 if magic==0x10b else 112)
    address=struct.unpack_from('<I',b,directory+8)[0]
    if address:
        entry=rva(address)
        while any(b[entry:entry+20]):
            name=rva(struct.unpack_from('<I',b,entry+12)[0]);end=b.index(0,name)
            imports.append(b[name:end].decode('ascii').lower());entry+=20
    return arch,sorted(set(imports))


def package(upstream, evidence, output):
    upstream=Path(upstream).resolve();evidence=Path(evidence).resolve();output=Path(output).resolve()
    current=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
    if subprocess.check_output(['git','-C',str(upstream),'rev-parse','HEAD'],text=True).strip()!=PIN: raise ValueError('Wrong upstream pin')
    summary=json.loads((evidence/'validation.json').read_text(encoding='utf-8-sig'))
    if summary.get('sourceCommit')!=current or summary.get('upstreamCommit')!=PIN or summary.get('mode')!='patched' or summary.get('build')!='PASS' or summary.get('controlBuild')!='PASS': raise ValueError('Actual successful same-commit patched Windows evidence required')
    # Bind the six validated engine outputs and the independently built native owner/control.
    source=upstream/'InstallFiles'
    files={p.relative_to(source).as_posix().lower():p for p in source.rglob('*') if p.is_file()}
    for label,relative in PRIMARY.items():
        match=next(b for b in summary['binaries'] if b['file']==label)
        if relative.lower() not in files or digest(files[relative.lower()])!=match['sha256']: raise ValueError(f'Validated output mismatch: {label}')
    if output.exists(): raise ValueError('Refusing existing package output; preserve prior evidence')
    output.mkdir(parents=True)
    stage=output/'runtime';stage.mkdir()
    for p in source.rglob('*'):
        relative=p.relative_to(source)
        if p.is_symlink() or (hasattr(p,'is_junction') and p.is_junction()): raise ValueError('Reparse/symlink in compose output')
        if relative.parts[0].lower() in ('audio','models','anim','text') or p.name.lower() in ('gta_sa.exe','gta-sa.exe','gta_sa.set','vorbisfile.dll','vorbishooked.dll'): raise ValueError('GTA installation content prohibited')
        if p.is_file():
            dest=stage/relative;dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
    shutil.copy2(evidence/'XMP.exe',stage/'XMP.exe')
    (stage/'tools').mkdir(exist_ok=True);shutil.copy2(evidence/'xmp-control.exe',stage/'tools/xmp-control.exe')
    for label,name in [('native-owner','XMP.exe'),('xmp-control','tools/xmp-control.exe')]:
        expected=next(b for b in summary['binaries'] if b['file']==label)
        if digest(stage/name)!=expected['sha256']: raise ValueError('Native owner/control differs from validation')
    licenses=stage/'licenses';licenses.mkdir()
    shutil.copy2(ROOT/'LICENSE',licenses/'XMP-GPL-3.0.txt')
    shutil.copy2(upstream/'LICENSE',licenses/'MTA-LICENSE.txt')
    shutil.copy2(upstream/'Shared/data/eula.txt',licenses/'MTA-EULA.txt')
    for p in (upstream/'vendor').rglob('*'):
        if p.is_file() and p.name.lower().startswith(('license','copying','notice','copyright','eula')) and p.suffix.lower() in ('','.txt','.md','.html'):
            dest=licenses/'vendor'/p.relative_to(upstream/'vendor');dest.parent.mkdir(parents=True,exist_ok=True);shutil.copy2(p,dest)
    (licenses/'SOURCE.txt').write_text(f'XMP corresponding source: https://github.com/TarikhShow/XMP/tree/{current}\nMTA corresponding source: https://github.com/multitheftauto/mtasa-blue/tree/{PIN}\nIncludes upstream officially provisioned dependencies under their respective licenses; retain all notices. No GTA game files.\n',encoding='utf-8')
    shutil.copy2(ROOT/'scripts/Manage-XmpRuntime.ps1',stage/'Manage-XmpRuntime.ps1')
    shutil.copy2(ROOT/'scripts/Invoke-XmpGameDiagnostic.ps1',stage/'Invoke-XmpGameDiagnostic.ps1')
    shutil.copy2(ROOT/'scripts/Read-XmpAcceptanceEvidence.ps1',stage/'Read-XmpAcceptanceEvidence.ps1')
    shutil.copy2(ROOT/'scripts/Show-XmpAcceptanceReport.ps1',stage/'Show-XmpAcceptanceReport.ps1')
    shutil.copy2(ROOT/'scripts/Test-XmpPrerequisites.ps1',stage/'Test-XmpPrerequisites.ps1')
    shutil.copy2(ROOT/'scripts/Find-XmpGta.ps1',stage/'Find-XmpGta.ps1')
    shutil.copy2(ROOT/'scripts/Verify-XmpInstallation.ps1',stage/'Verify-XmpInstallation.ps1')
    shutil.copy2(ROOT/'scripts/Update-XmpClient.ps1',stage/'Update-XmpClient.ps1')
    shutil.copy2(ROOT/'docs/architecture/XMP-NATIVE-RUNTIME-QUICKSTART.md',stage/'README-XMP.md')
    paths={p.relative_to(stage).as_posix().lower():p for p in stage.rglob('*') if p.is_file()}
    for name in REQUIRED:
        if name.lower() not in paths: raise ValueError(f'Missing runtime dependency: {name}')
    for prefix in ['mta/cgui/','mta/locale/','mta/data/','mta/cef/locales/','skins/']:
        if not any(n.startswith(prefix) for n in paths): raise ValueError(f'Missing runtime data: {prefix}')
    records=[]
    for key,p in sorted(paths.items()):
        binary=p.suffix.lower() in ('.exe','.dll');arch,imports=pe(p) if binary else ('data',[])
        if key in {n.lower() for n in REQUIRED} and binary and arch!='x86': raise ValueError(f'Client dependency not x86: {key}')
        records.append({'path':p.relative_to(stage).as_posix(),'architecture':arch,'bytes':p.stat().st_size,'sha256':digest(p),'imports':imports})
    # Resolve static imports against packaged same-architecture modules or installed Windows prerequisites.
    import os
    windows=Path(os.environ.get('WINDIR','C:/Windows'));external=set()
    for f in records:
        if f['architecture']=='data' or f['path'].lower().startswith('server/'): continue
        for name in f['imports']:
            if any(Path(g['path']).name.lower()==name and g['architecture']==f['architecture'] for g in records): continue
            if name.startswith(('api-ms-','ext-ms-')): external.add(name);continue
            system=windows/('SysWOW64' if f['architecture']=='x86' else 'System32')/name
            if not system.is_file() and not (name in {'d3dx9_43.dll','xinput1_3.dll','d3dcompiler_43.dll'} and 'redist/dxwebsetup.exe' in paths): raise ValueError(f"Unresolved static import: {f['path']} -> {name}")
            external.add(name)
    manifest={'schema':1,'product':'XMP native runtime','sourceCommit':current,'upstreamCommit':PIN,'engineArchitecture':'x86','gameIncluded':False,'fullComposeOutput':True,'gameplay':'BLOCKED','externalWindowsDependencies':sorted(external),'files':records}
    (stage/'runtime-manifest.json').write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf-8')
    archive=output/f'XMP-Native-{current[:12]}-UNVALIDATED-GAMEPLAY.zip'
    with zipfile.ZipFile(archive,'x',compression=zipfile.ZIP_DEFLATED) as z:
        for p in sorted(stage.rglob('*')):
            if p.is_file(): z.write(p,p.relative_to(stage).as_posix())
    result={'classification':'PASS (complete compose packaging/static import and integrity checks only)','sourceCommit':current,'files':len(records),'bytes':archive.stat().st_size,'sha256':digest(archive),'archive':archive.name,'gameplay':'BLOCKED'}
    (output/'package-result.json').write_text(json.dumps(result,indent=2)+'\n')
    print('::notice title=complete-runtime-package::'+json.dumps(result,separators=(',',':')))
    return result


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--upstream',required=True);p.add_argument('--evidence',required=True);p.add_argument('--output',required=True);a=p.parse_args()
    try: package(a.upstream,a.evidence,a.output)
    except Exception as error:
        message=f'{type(error).__name__}: {error}'
        out=Path(a.output);out.mkdir(parents=True,exist_ok=True)
        (out/'package-failure.json').write_text(json.dumps({'classification':'FAIL','error':message})+'\n')
        print('::error title=runtime-packaging::'+message.replace('%','%25').replace('\r','%0D').replace('\n','%0A'))
        raise
