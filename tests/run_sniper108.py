#!/usr/bin/env python3
"""Run unchanged Sniper safe controls and a separate observational defeat trace."""
from pathlib import Path
import argparse,datetime,hashlib,json,shutil,subprocess,time
ROOT=Path(__file__).resolve().parents[1]
MAP_SHA='30307b4a60ca7854ee73e030af689f5b612455ad422d6917061d49ee21a1816f'
def sha(path):return hashlib.sha256(Path(path).read_bytes()).hexdigest()
def sources(root):
    suffix={'.h','.hpp','.c','.cc','.cpp','.inc','.ipp','.inl'}
    paths=[p for name in ('native','native-engine','vendor') for p in (root/name).rglob('*') if p.is_file() and p.suffix in suffix]
    paths += [root/'tests'/n for n in ('run_sniper108.py','instrument_sniper108.py','native_sniper108.cpp','native_ums_integration89.cpp')]
    return {str(p.relative_to(root)):sha(p) for p in sorted(set(paths))}
def main():
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('--data',type=Path,required=True);p.add_argument('--map',type=Path,required=True);p.add_argument('--compile-lock',type=Path,required=True);p.add_argument('--expected-build',type=int,default=108)
    p.add_argument('--output',type=Path,default=ROOT/'build-native/sniper108-final');p.add_argument('--report',type=Path,default=ROOT/'validation/eud-sniper108.json');p.add_argument('--diagnostic-report',type=Path,default=ROOT/'validation/sniper-diagnostic108.json');p.add_argument('--skip-build',action='store_true');a=p.parse_args()
    assert sha(a.map)==MAP_SHA,'Original Sniper archive differs'
    assert 'sniper_events108' not in (ROOT/'native-engine/bwgame.h').read_text(),'Production is instrumented'
    before=sources(ROOT);inputs={str(x.resolve()):sha(x) for x in [a.map,*[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]]}
    out=a.output.resolve();out.mkdir(parents=True,exist_ok=True);snapshot=out/'snapshot';normal=out/'native-sniper108';diagnostic=out/'native-sniper-observe108';receipt=out/'compiled-sources.json';steps=[]
    def run(name,command,timeout=1800):
        command=list(map(str,command));start=time.monotonic();log=out/(name+'.log')
        with log.open('w') as f:
            try:code=subprocess.run(command,cwd=ROOT,stdout=f,stderr=subprocess.STDOUT,timeout=timeout).returncode
            except subprocess.TimeoutExpired:code=-1;f.write('\nTIMEOUT\n')
        text=log.read_text();row={'name':name,'command':command,'passed':code==0,'exitCode':code,'seconds':round(time.monotonic()-start,3),'log':str(log),'logSha256':sha(log)}
        row['summaries']=[json.loads(x[7:]) for x in text.splitlines() if x.startswith('RESULT ')]
        row['observations']=[json.loads(x[7:]) for x in text.splitlines() if x.startswith('EVENTS ')]
        for summary in row['summaries']:
            if summary.get('testedBuild')!=a.expected_build or summary.get('passed') is not True:row['passed']=False
        if name.startswith(('safe-','causal-')) and len(row['summaries'])!=1:row['passed']=False
        steps.append(row);print(name,'PASS' if row['passed'] else 'FAIL',flush=True)
        if not row['passed']:print(text[-6000:],flush=True)
        return row['passed']
    def compile_cpp(root,exe,observe):
        return run('build-'+exe.name,['flock',a.compile_lock,'g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*(['-DSNIPER108_OBSERVATION'] if observe else []),*['-I'+str(root/'native-engine'/s) for s in ('','ui','web')],root/'tests/native_sniper108.cpp',root/'native/generated/wasm_backend.cpp',out/'smacker.o','-o',exe])
    if a.skip_build:
        saved=json.loads(receipt.read_text());assert saved['sourceSha256']==before and saved['diagnosticSourceSha256']==sources(snapshot) and saved['normalBinarySha256']==sha(normal) and saved['diagnosticBinarySha256']==sha(diagnostic),'Compiled Sniper sources differ';diag_sources=saved['diagnosticSourceSha256'];built=True
    else:
        if snapshot.exists():shutil.rmtree(snapshot)
        snapshot.mkdir()
        for name in ('native','native-engine','vendor'):shutil.copytree(ROOT/name,snapshot/name)
        (snapshot/'tests').mkdir()
        for name in before:
            if name.startswith('tests/'):shutil.copyfile(ROOT/name,snapshot/name)
        built=run('instrument',['python3',snapshot/'tests/instrument_sniper108.py','--engine',snapshot/'native-engine/bwgame.h'])
        diag_sources=sources(snapshot)
        if built:built=run('build-smacker',['flock',a.compile_lock,'gcc','-O0','-c',ROOT/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'])
        if built:built=compile_cpp(ROOT,normal,False)
        if built:built=compile_cpp(snapshot,diagnostic,True)
        if built:receipt.write_text(json.dumps({'sourceSha256':before,'diagnosticSourceSha256':diag_sources,'normalBinarySha256':sha(normal),'diagnosticBinarySha256':sha(diagnostic)},indent=2)+'\n')
    primary_ok=built;diag_ok=built
    if built:
        for timing in (1,2):
            for solo in (1,0):primary_ok=run(f'safe-{timing}-{solo}',[normal,a.data.resolve(),a.map.resolve(),timing,solo,'safe'],240) and primary_ok
            diag_ok=run(f'causal-{timing}',[diagnostic,a.data.resolve(),a.map.resolve(),timing,1,'diagnostic'],240) and diag_ok
    stable=before==sources(ROOT);diag_stable=diag_sources==sources(snapshot);input_stable=all(sha(n)==h for n,h in inputs.items())
    common={'build':a.expected_build,'testedBuild':a.expected_build,'sourceSha256':before,'sourceRoot':str(ROOT),'inputSha256':inputs,'sourcesUnchangedDuringRun':stable,'originalInputsUnchangedDuringRun':input_stable,'createdUtc':datetime.datetime.now(datetime.timezone.utc).isoformat(),'fullPlaythrough':False,'productionModified':False}
    primary={**common,'passed':primary_ok and stable and input_stable,'scope':'Unchanged original map, normal safe up/return/up commands in Classic/Modern solo/multiplayer; production source, saved continuation and exact replay.','binaryPath':str(normal),'binarySha256':sha(normal) if normal.exists() else None,'steps':[x for x in steps if x['name'].startswith(('safe-','build-native-sniper108','build-smacker'))],'limits':['Only the bounded ordinary-control route is admitted; no full-map win or general playthrough claim.','The earlier left-move outcome is preserved and separately traced as expected combat defeat.','No original-client parity, physical Android or radio-network validation is claimed.']}
    diag={**common,'passed':diag_ok and stable and diag_stable and input_stable,'scope':'Observation-only exact cause of the retained solo left-move Defeat; counterfactual and causal save/replay.','diagnosticOnly':True,'mapCompatibilityPassed':False,'observationOnlyHooks':True,'eventKinds':{'1':'projectile hit','2':'HP damage','3':'kill','4':'Defeat action'},'observationFields':['kind','frame','victimUnitId','victimHpRaw','damageRaw','sourceUnitId','sourceOwner','sourceUnitType','sourceX','sourceY','projectileWeaponId','triggerNode','actionIndex','victimX','victimY','weaponBaseDamage','weaponBonusDamage','weaponUpgradeLevel','preMitigationDamageRaw','targetArmorRaw','weaponDamageType','targetSize','damageFactor256','damageDivisor','targetShieldRaw','targetMatrixRaw','targetAcidSpores','targetHallucinated','targetBaseArmor','targetArmorUpgradeLevel','sourceGroundWeaponId','projectileWeaponMaxRange','bulletHitFlags','targetHasShield','weaponHitType','weaponCooldown'],'diagnosticSourceSha256':diag_sources,'diagnosticSourceRoot':str(snapshot),'diagnosticSourcesUnchangedDuringRun':diag_stable,'binaryPath':str(diagnostic),'binarySha256':sha(diagnostic) if diagnostic.exists() else None,'steps':[x for x in steps if x['name'].startswith(('causal-','instrument','build-native-sniper-observe108','build-smacker'))],'limits':['The observational snapshot logs bullet/HP/kill/Defeat events without editing game state.','This is expected combat loss, not an engine fix or a failed-map repair.','Original-client parity and full winning playthrough are not established.']}
    for path,report in ((a.report,primary),(a.diagnostic_report,diag)):
        path.parent.mkdir(parents=True,exist_ok=True);path.write_text(json.dumps(report,indent=2)+'\n')
    return 0 if primary['passed'] and diag['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
