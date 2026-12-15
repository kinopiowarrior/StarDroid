#!/usr/bin/env python3
"""Execute actual menu routing methods with synchronous screen/transition adapters."""
from pathlib import Path
import argparse, hashlib, importlib.util, json, subprocess

ROOT=Path(__file__).resolve().parents[1]
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--java-home',type=Path,required=True)
    args=parser.parse_args()
    out=ROOT/'build-native/multiplayer-navigation114';out.mkdir(parents=True,exist_ok=True)
    source=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
    template=ROOT/'tests/MultiplayerNavigation114Test.java.in'
    helper=ROOT/'tests/run_lobby_ui94.py'
    files=[source,template,helper,Path(__file__),ROOT/'app/build.gradle']
    before={str(p.relative_to(ROOT)):sha(p)for p in files}
    spec=importlib.util.spec_from_file_location('navigation_methods',helper)
    module=importlib.util.module_from_spec(spec);spec.loader.exec_module(module)
    text=source.read_text()
    methods='\n\n'.join(module.method(text,n)for n in ('openMultiplayer114','acceptPlayerId114','chooseGame'))
    registry=module.method(text,'drawRegistry')
    routing={
        'mainOpensChooser':'glueButton(c, 4, null, this::openMultiplayer114);' in text,
        'registryArtworkUsesSharedAction':'glueButton(c, 4, null, this::acceptPlayerId114);' in registry,
        'registryFallbackUsesSharedAction':'acceptPlayerId114();' in registry,
        'registryHasNoExpansionPrompt':'multiplayer-choose' not in registry,
        'backCanReturnToMain':'this::showMain' in registry,
    }
    assert all(routing.values()),routing
    generated=out/'MultiplayerNavigation114Test.java'
    generated.write_text(template.read_text().replace('/* PRODUCTION_METHODS */',methods))
    steps=[];result=None
    for command in ([args.java_home/'bin/javac','--release','8','-d',out,generated],
                    [args.java_home/'bin/java','-cp',out,'MultiplayerNavigation114Test']):
        run=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=60)
        print(run.stdout+run.stderr,end='')
        steps.append(dict(exitCode=run.returncode,output=run.stdout+run.stderr))
        assert run.returncode==0
        for line in run.stdout.splitlines():
            if line.startswith('RESULT '):result=json.loads(line[7:])
    stable=all(sha(ROOT/name)==digest for name,digest in before.items())
    report=dict(testedBuild=114,passed=stable and result['passed'],sourceSha256=before,
        sourcesUnchangedDuringRun=stable,inputSha256={str(args.java_home/'bin'/name):sha(args.java_home/'bin'/name) for name in ('java','javac')},
        result=result,routingChecks=routing,steps=steps,
        limits=['Production navigation methods executed with synchronous screen and preference adapters; no physical Android input test.'])
    (ROOT/'validation/multiplayer-navigation114.json').write_text(json.dumps(report,indent=2)+'\n')
    assert report['passed']
if __name__=='__main__':main()
