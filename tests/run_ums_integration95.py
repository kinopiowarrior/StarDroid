#!/usr/bin/env python3
"""Run actual UMS simulation fixtures and a separately supplied map corpus.

The corpus directory and game archives stay outside the source/APK. Successful
unattended progress is reported separately from full scenario completion.
"""
from pathlib import Path
import argparse, hashlib, json, os, subprocess, sys, time
from eud_classification95 import classify_failure

ROOT=Path(__file__).resolve().parents[1]

def execute(command, timeout, log, env=None):
    started=time.monotonic()
    try:
        # Materialized workspaces can drop mode bits between subprocesses.
        # Restore the caller-supplied local harness just before each launch.
        executable=Path(command[0])
        if executable.is_file():executable.chmod(executable.stat().st_mode|0o111)
        p=subprocess.run(list(map(str,command)),capture_output=True,text=True,encoding='utf-8',errors='replace',timeout=timeout,env=env)
        code=p.returncode;text=p.stdout+p.stderr
    except subprocess.TimeoutExpired as exc:
        code=-1
        def decoded(v):return v.decode('utf-8',errors='replace') if isinstance(v,bytes) else (v or '')
        text=decoded(exc.stdout)+decoded(exc.stderr)+'\nTIMEOUT\n'
    except OSError as exc:
        code=-2;text='HARNESS ERROR: '+str(exc)+'\n'
    log.parent.mkdir(parents=True,exist_ok=True);log.write_text(text,encoding='utf-8')
    return {'passed':code==0,'exitCode':code,'seconds':round(time.monotonic()-started,3),'log':log.name},text

def main():
    p=argparse.ArgumentParser()
    p.add_argument('--data',type=Path,required=True)
    p.add_argument('--exe',type=Path,default=ROOT/'build-native/host'/('native-ums_integration89.exe' if os.name=='nt' else 'native-ums_integration89'))
    p.add_argument('--replay-exe',type=Path,help='Also run the detailed UMS replay/seek admission suite')
    p.add_argument('--melee-map',type=Path,help='Optional melee regression map for the replay suite')
    p.add_argument('--fixture-dir',type=Path,default=ROOT/'build-native/ums89-fixtures')
    p.add_argument('--corpus',type=Path)
    p.add_argument('--frames',type=int,default=6000)
    p.add_argument('--timeout',type=int,default=240)
    p.add_argument('--output',type=Path,default=ROOT/'validation/ums89-integration.json')
    p.add_argument('--capture-dir',type=Path,help='Optional external directory for final native framebuffer PPMs')
    p.add_argument('--skip-fixtures',action='store_true')
    p.add_argument('--only',action='append',default=[],help='Exact corpus filenames to run')
    p.add_argument('--expect-rejection',action='append',default=[],metavar='FILENAME=EXACT_MESSAGE',
                   help='Verify a documented unsupported map is rejected with this exact error; never counts as runnable compatibility')
    args=p.parse_args();logs=args.output.parent/(args.output.stem+'-logs');results=[]
    expected_rejections={}
    for specification in args.expect_rejection:
        name,separator,message=specification.partition('=')
        if not separator or not name or not message: p.error('--expect-rejection requires FILENAME=EXACT_MESSAGE')
        if name in expected_rejections: p.error('Duplicate expected rejection: '+name)
        expected_rejections[name]=message
    tracked=['tests/native_ums_integration89.cpp','tests/create_ums_fixtures89.py','tests/run_ums_integration95.py','tests/eud_classification95.py',
             'native-engine/bwgame.h','native-engine/actions.h','native-engine/web/sandbox.h',
             'native-engine/ui/ui.h','native-engine/web/campaign.h','native-engine/web/campaign_ai.h',
             'native/save_state.h','native/multiplayer.h','native/replay.h',
             'native/generated/wasm_main.cpp','native/generated/wasm_backend.cpp']
    source_before={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in tracked if (ROOT/p).exists()}
    binary_before=hashlib.sha256(args.exe.read_bytes()).hexdigest()
    if not args.skip_fixtures:
        subprocess.run([sys.executable,str(ROOT/'tests/create_ums_fixtures89.py'),'--output-dir',str(args.fixture_dir)],check=True,capture_output=True)
        result,text=execute([args.exe,args.data,'fixtures',args.fixture_dir],args.timeout,logs/'fixtures.log')
        results.append(dict(kind='original-scenarios',fullPlaythrough=result['passed'],**result));print(text,flush=True)
    if args.replay_exe:
        command=[args.replay_exe,args.data,args.fixture_dir]
        if args.melee_map:command.append(args.melee_map)
        result,text=execute(command,args.timeout,logs/'replay.log')
        results.append(dict(kind='replay-seek-admission',binarySha256=hashlib.sha256(args.replay_exe.read_bytes()).hexdigest(),**result));print(text,flush=True)
    maps=json.loads(args.corpus.read_text(encoding='utf-8'))['maps'] if args.corpus else []
    missing=set(expected_rejections)-{m['filename'] for m in maps}
    if missing:p.error('Expected rejection names absent from corpus: '+', '.join(sorted(missing)))
    for i,m in enumerate(maps):
        if args.only and m['filename'] not in args.only:continue
        item={'kind':'external-map','map':m['filename'],'sha256':m['sha256'],'source':m['source_url'],'fullPlaythrough':False}
        if m['filename'] in expected_rejections:
            path=Path(m['local_path']);assert hashlib.sha256(path.read_bytes()).hexdigest()==m['sha256']
            result,text=execute([args.exe,args.data,'corpus',path,0],args.timeout,logs/f'corpus-{i:02d}-unsupported.log')
            expected=expected_rejections[m['filename']]
            observed=[line.removeprefix('FAIL: ').strip() for line in text.splitlines()]
            rejected=result['exitCode']!=0 and expected in observed
            item.update(result,passed=rejected,expectedUnsupported=True,unsupportedRejected=rejected,
                        expectedRejection=expected,runnableCompatibilityPass=False,
                        reason='Documented unsupported map extension; exact admission rejection tested, not scenario playability.')
            if not rejected:item['failure']=text[-2500:]
            print(m['filename'],'UNSUPPORTED (exact rejection verified)' if rejected else 'FAIL admission',flush=True)
        # This author-documented old-EUD map is a detection fixture, not a claim
        # that arbitrary x86 StarCraft memory operations can run in OpenBW.
        elif m['filename']=='EndWar2014.scx':
            result,text=execute([args.exe,args.data,'corpus',m['local_path'],args.frames],args.timeout,logs/f'corpus-{i:02d}-unsupported.log')
            classification,reason,observed=classify_failure('EndWar2014',text)
            rejected=result['exitCode']!=0 and classification=='unsupported_eud_capability'
            item.update(result,passed=rejected,expectedUnsupported=True,unsupportedRejected=rejected,
                        runnableCompatibilityPass=False,classification=classification,observedRejection=observed,reason=reason)
            if not rejected:item['failure']=text[-2500:]
            print(m['filename'],'UNSUPPORTED (correctly rejected)' if rejected else 'FAIL admission',flush=True)
        else:
            path=Path(m['local_path']);assert hashlib.sha256(path.read_bytes()).hexdigest()==m['sha256']
            env=None;capture=None
            if args.capture_dir:
                args.capture_dir.mkdir(parents=True,exist_ok=True);capture=args.capture_dir/f'corpus-{i:02d}.ppm'
                env=os.environ.copy();env['UMS89_CAPTURE']=str(capture.resolve())
            result,text=execute([args.exe,args.data,'corpus',path,args.frames],args.timeout,logs/f'corpus-{i:02d}.log',env)
            item.update(result)
            if capture and capture.exists():item['nativeFramebufferCapture']=str(capture)
            for line in text.splitlines():
                if line.startswith('RESULT '):
                    observed=json.loads(line[7:]);observed.pop('map',None);item.update(observed)
            if not result['passed']:item['failure']=text[-2500:]
            print(m['filename'], 'PASS' if result['passed'] else 'FAIL',
                  f"frames={item.get('frames','?')}/{args.frames} outcome={item.get('outcome','?')}",flush=True)
        results.append(item)
        partial={'passed':all(r.get('passed',True) for r in results),'complete':False,'results':results}
        args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(partial,indent=2)+'\n',encoding='utf-8')
    fixture_manifest=args.fixture_dir/'fixtures.json'
    source_after={p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in tracked if (ROOT/p).exists()}
    unchanged=source_before==source_after and binary_before==hashlib.sha256(args.exe.read_bytes()).hexdigest()
    report={'passed':all(r.get('passed',True) for r in results),'complete':True,'requestedFramesPerExternalMap':args.frames,'logDirectory':logs.name,
            'sourceSha256':source_before,'inputsUnchangedDuringExecution':unchanged,
            'originalFixtures':json.loads(fixture_manifest.read_text(encoding='utf-8')) if fixture_manifest.exists() else [],
            'binarySha256':binary_before,'results':results,
            'limitations':['Host native tests use the same simulation source as Android; no physical Android testing is implied.',
                           'External maps are observed during unattended simulation. A running map that waits for player choices is not a completed playthrough.',
                           'Original fixtures do complete scripted victory/defeat routes and check save, replay and lockstep determinism.',
                           'Compiled EUD payload behavior is checked separately in eud-maps95; standard corpus smoke is not a full EUD compatibility claim.']}
    report['successfulExternalMapRuns']=sum(r.get('kind')=='external-map' and r.get('passed') and not r.get('expectedUnsupported') for r in results)
    report['verifiedUnsupportedRejections']=sum(bool(r.get('kind')=='external-map' and r.get('expectedUnsupported') and r.get('unsupportedRejected')) for r in results)
    if not unchanged:
        report['passed']=False
        report['sourceAfterSha256']=source_after
        report['validationError']='Native inputs or executable changed during execution; rerun against the final build.'
    args.output.parent.mkdir(parents=True,exist_ok=True);args.output.write_text(json.dumps(report,indent=2)+'\n',encoding='utf-8')
    print(json.dumps({'passed':report['passed'],'output':str(args.output),'cases':len(results)},indent=2))
    return 0 if report['passed'] else 1

if __name__=='__main__':raise SystemExit(main())
