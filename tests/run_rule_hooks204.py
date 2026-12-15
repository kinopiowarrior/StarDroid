#!/usr/bin/env python3
"""Exercise the built-in versioned rule with legal melee inputs, two peers, save and replay."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT=Path(__file__).resolve().parents[1]


def command(args, cwd):
    return subprocess.run(args,cwd=cwd,check=True,text=True,stdout=subprocess.PIPE).stdout


def build(source,work,legacy):
    cc=shlex.split(os.environ.get('CC','cc'))
    cxx=shlex.split(os.environ.get('CXX','c++'))
    flags=['-std=c++17','-O1','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',
           '-Inative','-Inative-engine','-Inative-engine/ui','-Inative-engine/web']
    work.mkdir(exist_ok=True,parents=True)
    command([*cc,'-O1','-c','vendor/libsmacker/smacker.c','-o',work/'smacker.o'],source)
    command([*cxx,*flags,'-c','native/generated/wasm_backend.cpp','-o',work/'backend.o'],source)
    exe=work/'rule-hooks'
    extra=['-DLEGACY_RULES204'] if legacy else []
    command([*cxx,*flags,*extra,ROOT/'tests/native_rule_hooks204.cpp',work/'smacker.o',work/'backend.o','-o',exe],source)
    return exe


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--core',type=Path,required=True,help='Installed Classic MPQ directory')
    parser.add_argument('--map',type=Path,required=True,help='Original two-player Bottleneck melee map')
    parser.add_argument('--jdk',type=Path,help='JDK 17')
    parser.add_argument('--previous',type=Path,help='Optional prepared StarDroid 1.9.22 source tree for a direct compatibility comparison')
    args=parser.parse_args()
    jdk=args.jdk.resolve()/'bin' if args.jdk else Path()
    with tempfile.TemporaryDirectory() as directory:
        work=Path(directory)
        jar=ROOT/'build-native/json-20240303.jar'
        command([str(jdk/'javac'),'--release','8','-cp',jar,'-d',work,
                 ROOT/'app/src/main/java/org/openbw/androidtest/MatchSetup.java',ROOT/'tests/RuleManifest204Test.java'],ROOT)
        print(command([str(jdk/'java'),'-cp',str(work)+os.pathsep+str(jar),'org.openbw.androidtest.RuleManifest204Test'],ROOT).strip())
        records=[]
        for label,source in [('current',ROOT)]+([('previous',args.previous.resolve())] if args.previous else []):
            replay=work/(label+'.rep')
            driver=build(source,work/label,label=='previous')
            output=command([driver,args.core.resolve(),args.map.resolve(),replay],ROOT).strip().splitlines()
            if not output or not output[-1].startswith('PASS frames='):raise AssertionError(output)
            records.append((output[-1],digest(replay)))
        if len(records)==2 and records[0]!=records[1]:raise AssertionError('Prior-build behavior or replay bytes changed')
        print(json.dumps({'success':True,'runs':records},indent=2))


if __name__=='__main__':
    main()
