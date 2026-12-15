#!/usr/bin/env python3
"""Prove the UI-only release retains the exact delivered native implementation."""
from pathlib import Path
import argparse, hashlib, json, zipfile
ROOT=Path(__file__).resolve().parents[1]
BASE_SHA='ddfb8447cd569b7f8076652df780dc006ca68cf1ab666f9615d4467c4662a759'
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--base-source',type=Path,required=True)
    a=p.parse_args()
    assert sha(a.base_source)==BASE_SHA,'Unexpected native baseline'
    with zipfile.ZipFile(a.base_source) as z:
        prefix='StarDroid-1.8.24/'
        baseline=json.loads(z.read(prefix+'NATIVE-BUILD.json'))
        names={n[len(prefix):] for n in z.namelist() if n.startswith(prefix) and not n.endswith('/')}
        folders=('native','native-libs','patches','vendor','third_party')
        expected={n for n in names if n.split('/')[0] in folders}
        actual={str(p.relative_to(ROOT)) for folder in folders for p in (ROOT/folder).rglob('*')
                if p.is_file() and '__pycache__' not in p.parts}
        assert actual==expected,'Native implementation inventory changed'
        sources={n:hashlib.sha256(z.read(prefix+n)).hexdigest() for n in sorted(expected)}
        for n,d in sources.items():assert sha(ROOT/n)==d,'Native implementation changed: '+n
        libraries=baseline['nativeLibraries']
        assert len(libraries)==6 and all(sources[n]==d for n,d in libraries.items())
        for key in ('nativeSimulationVersion','nearbyProtocolBuild','multiplayerProtocolBuild'):
            assert baseline[key]==161
        assert baseline['saveSchema']==25
    sources['scripts/verify_native_reuse167.py']=sha(Path(__file__))
    report={'passed':True,'build':167,'baselineSourceSha256':BASE_SHA,
            'nativeRebuilt':False,'nativeLibrariesReused':True,'sourceSha256':sources,
            'libraries':libraries,'nativeSimulationVersion':161,'nearbyProtocolBuild':161,
            'multiplayerProtocolBuild':161,'saveSchema':25,
            'scope':'Byte-identical native sources, dependencies, patch stack and all six ABI libraries from delivered 1.8.24; only Java UI changes are rebuilt.'}
    (ROOT/'validation/native-reuse167.json').write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'nativeInputsUnchanged':len(expected),'librariesReused':len(libraries)}))
if __name__=='__main__':main()
