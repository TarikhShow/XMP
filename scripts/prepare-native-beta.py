#!/usr/bin/env python3
"""Compose Phase15 maintenance/acceptance scripts with exact Phase14 validated binaries.
No engine recompilation claim: both executable and packaging provenance are explicit.
Input must be the independently verified Phase14 complete ZIP (workflow pins its digest).
"""
import argparse, hashlib, importlib.util, json, pathlib, shutil, subprocess
ROOT=pathlib.Path(__file__).resolve().parents[1]
BASE='86ce88a3e793b1b53768bbf6b56fc773e25d4782'
spec=importlib.util.spec_from_file_location('package_native',ROOT/'scripts/package-native-runtime.py')
package=importlib.util.module_from_spec(spec);spec.loader.exec_module(package)
def digest(p): return hashlib.sha256(p.read_bytes()).hexdigest()
def prepare(source,dest):
    source=pathlib.Path(source);dest=pathlib.Path(dest)
    current=subprocess.check_output(['git','rev-parse','HEAD'],cwd=ROOT,text=True).strip()
    subprocess.run(['git','diff','--exit-code',BASE,current,'--','engine','scripts/apply-native-runtime.py','scripts/apply-native-client.py','scripts/apply-bridge.py','scripts/apply-branding.py','scripts/desktop-engine.py'],cwd=ROOT,check=True,stdout=subprocess.DEVNULL)
    m=json.loads((source/'runtime-manifest.json').read_text(encoding='utf-8-sig'))
    if m['sourceCommit']!=BASE or m['upstreamCommit']!=package.PIN or m['gameIncluded'] or not m['fullComposeOutput']:raise ValueError('Not the exact validated Phase14 engine')
    listed=set()
    for f in m['files']:
        path=pathlib.PurePosixPath(f['path'])
        if path.is_absolute() or '..' in path.parts or '\\' in f['path'] or ':' in f['path']:raise ValueError('Unsafe source entry')
        p=source/f['path'];listed.add(f['path'])
        if p.is_symlink() or digest(p)!=f['sha256'] or p.stat().st_size!=f['bytes']:raise ValueError('Base payload mismatch')
    actual={p.relative_to(source).as_posix() for p in source.rglob('*') if p.is_file()}
    if actual != listed|{'runtime-manifest.json'}:raise ValueError('Unexpected base payload')
    if dest.exists():raise ValueError('Refusing existing output')
    shutil.copytree(source,dest)
    for name in ['Manage-XmpRuntime.ps1','Invoke-XmpGameDiagnostic.ps1','Read-XmpAcceptanceEvidence.ps1','Show-XmpAcceptanceReport.ps1','Test-XmpPrerequisites.ps1','Find-XmpGta.ps1','Verify-XmpInstallation.ps1']:
        shutil.copy2(ROOT/'scripts'/name,dest/name)
    shutil.copy2(ROOT/'docs/architecture/XMP-NATIVE-RUNTIME-QUICKSTART.md',dest/'README-XMP.md')
    m.update(sourceCommit=current,engineSourceCommit=BASE,packagingSourceCommit=current,baseManifestSha256=digest(source/'runtime-manifest.json'),betaVersion='0.15.0-beta')
    records=[]
    old={f['path']:f for f in m['files']}
    for p in sorted(dest.rglob('*')):
        if not p.is_file() or p.name=='runtime-manifest.json':continue
        relative=p.relative_to(dest).as_posix()
        if relative in old and p.suffix.lower() in ('.dll','.exe'):
            if digest(p)!=old[relative]['sha256']:raise ValueError('Executable changed without engine validation')
            records.append(old[relative]);continue
        records.append(dict(path=relative,bytes=p.stat().st_size,sha256=digest(p),architecture='data',imports=[]))
    m['files']=records
    (dest/'runtime-manifest.json').write_text(json.dumps(m,indent=2),encoding='utf-8')
    print(json.dumps(dict(sourceCommit=current,engineSourceCommit=BASE,files=len(records),gameplay='BLOCKED',scope='Verified Phase14 binaries unchanged; Phase15 packaging/acceptance scripts')))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('--source',required=True);p.add_argument('--output',required=True);a=p.parse_args();prepare(a.source,a.output)
