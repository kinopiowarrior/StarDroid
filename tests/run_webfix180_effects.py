#!/usr/bin/env python3
"""Reproduce the black Web, then require authored RGBA over the same lit background.

Owned game files are external inputs. This runs the production native CPU and
GLES renderers, including the optimized lighting field, with material caches warm.
"""
from pathlib import Path
import argparse, csv, hashlib, json, os, subprocess, time
from concurrent.futures import ThreadPoolExecutor
from PIL import Image, ImageDraw, ImageChops

ROOT=Path(__file__).resolve().parents[1]
def sha(p):
    h=hashlib.sha256()
    with Path(p).open('rb') as f:
        for b in iter(lambda:f.read(4<<20),b''):h.update(b)
    return h.hexdigest()
def source_snapshot(root):
    paths=[root/'scripts/prepare_native.py']
    for folder in ('native','native-engine','vendor/libsmacker','patches'):
        paths.extend(p for p in (root/folder).rglob('*') if p.is_file())
    return {str(p.relative_to(root)):sha(p) for p in sorted(paths)}
def fixture_snapshot():
    return {str(p.relative_to(ROOT)):sha(p) for p in (
        Path(__file__),ROOT/'tests/native_webfix180.cpp',ROOT/'tests/native_final_effects192.cpp',
        ROOT/'tests/gpu132_egl.h',ROOT/'app/src/main/assets/native/weave.scx')}
def run(root,out,a):
    out.mkdir(parents=True,exist_ok=True)
    assert not any(out.iterdir()),'A new capture directory is required'
    source=source_snapshot(root);fixture=fixture_snapshot()
    (out/'source.json').write_text(json.dumps(source,indent=2)+'\n')
    (out/'fixture.json').write_text(json.dumps(fixture,indent=2)+'\n')
    subprocess.run(['gcc','-O2','-c',root/'vendor/libsmacker/smacker.c','-o',out/'smacker.o'],check=True)
    command=['g++','-std=c++17','-O0','-g0','-pthread','-DUSE_OZONE','-DOPENBW_ENABLE_UI',
        '-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER','-I'+str(a.gles_include),
        *['-I'+str(root/'native-engine'/d) for d in ('','ui','web')],
        f'-DEFFECT_GPU_HEADER="{root}/native/gpu_renderer.h"',f'-DEFFECT_RUNTIME="{root}/native/runtime.cpp"',
        ROOT/'tests/native_webfix180.cpp',root/'native/generated/wasm_backend.cpp',
        root/'native/gpu_renderer.cpp',out/'smacker.o','-l:libGL.so.1','-l:libEGL.so.1','-o',out/'effects']
    (out/'command.json').write_text(json.dumps([str(x) for x in command],indent=2)+'\n')
    with (out/'compile.log').open('w') as f:subprocess.run(command,stdout=f,stderr=subprocess.STDOUT,check=True)
    started=time.monotonic()
    with (out/'run.log').open('w') as f:
        process=subprocess.run([out/'effects',a.core,a.assets,a.carbot_assets,
            ROOT/'app/src/main/assets/native/weave.scx',out/'captures'],stdout=f,stderr=subprocess.STDOUT,
            env=dict(os.environ,LIBGL_ALWAYS_SOFTWARE='1'),timeout=300)
    (out/'process.json').write_text(json.dumps({'completed':True,'exitCode':process.returncode,
        'elapsedSeconds':time.monotonic()-started},indent=2)+'\n')
    process.check_returncode()
    assert source_snapshot(root)==source,'Native source changed during execution'
    assert fixture_snapshot()==fixture,'Capture fixture changed during execution'
    print('CLEAN RUN',out,flush=True)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('baseline-root','before','after','assets','carbot-assets','core','gles-include'):
        p.add_argument('--'+name,type=Path,required=True)
    p.add_argument('--run',action='store_true')
    p.add_argument('--report',type=Path,default=ROOT/'validation/webfix180-effects.json')
    a=p.parse_args()
    for name in ('baseline_root','before','after','assets','carbot_assets','core','gles_include'):
        setattr(a,name,getattr(a,name).resolve())
    if a.run:
        with ThreadPoolExecutor(max_workers=2) as pool:
            futures=[pool.submit(run,root,out,a) for root,out in ((a.baseline_root,a.before),(ROOT,a.after))]
            for future in futures:future.result()
    reports=[]
    for root,out in ((a.baseline_root,a.before),(ROOT,a.after)):
        source=json.loads((out/'source.json').read_text());assert source_snapshot(root)==source
        assert fixture_snapshot()==json.loads((out/'fixture.json').read_text())
        process=json.loads((out/'process.json').read_text());assert process['completed'] and process['exitCode']==0
        result=json.loads(next(line[7:] for line in (out/'run.log').read_text().splitlines() if line.startswith('RESULT ')))
        assert result['passed'] and result['realGLES'] and 'llvmpipe' in result['renderer']
        rows=list(csv.DictReader((out/'captures/samples.tsv').open(),delimiter='\t'))
        captures={f.name:sha(f) for f in sorted((out/'captures').glob('*.ppm'))}
        reports.append({'result':result,'process':process,'rows':rows,'captureSha256':captures,
            'nativeSourceManifestSha256':sha(out/'source.json'),'executableSha256':sha(out/'effects'),
            'commandSha256':sha(out/'command.json'),'compileLogSha256':sha(out/'compile.log'),
            'runLogSha256':sha(out/'run.log'),'sampleTableSha256':sha(out/'captures/samples.tsv')})
    before,after=reports
    keys=lambda rows:[tuple(r[k] for k in ('style','case','tick','lighting','renderer')) for r in rows]
    assert keys(before['rows'])==keys(after['rows'])
    web=[r for r in after['rows'] if r['case']=='disruption-web']
    assert all(int(r['oracle_max'])<=1 and float(r['oracle_mean'])<.05 for r in web), [r for r in web if int(r['oracle_max'])>1]
    assert all(int(r['material_prewarmed'])==1 for r in web if r['style']=='HD')
    black=[r for r in before['rows'] if r['case']=='disruption-web' and r['style']=='HD' and r['lighting']=='1']
    assert black and all(int(r['oracle_max'])>100 and float(r['actual_bright_mean'])<float(r['expected_bright_mean'])*.5 for r in black)
    assert any(r['renderer']=='gpu-field' for r in black),'Optimized GPU field must reproduce the old defect too'
    unchanged=[]
    for r in after['rows']:
        stem=f"{r['style']}-{r['case']}-{r['tick']}-light{r['lighting']}-{r['renderer']}.ppm"
        if r['case']!='disruption-web' or r['lighting']=='0':
            assert before['captureSha256'][stem]==after['captureSha256'][stem],('Unrelated pixels changed',stem)
            unchanged.append(stem)
    # Backgrounds stay identical; enhanced lighting remains active around Web.
    backgrounds=[n for n in after['captureSha256'] if n.endswith('-background.ppm')]
    assert all(before['captureSha256'][n]==after['captureSha256'][n] for n in backgrounds)
    for style in ('HD','Carbot'):
        off=f'{style}-disruption-web-24-light0-cpu-background.ppm'
        on=f'{style}-disruption-web-24-light1-cpu-background.ppm'
        assert after['captureSha256'][off]!=after['captureSha256'][on], 'Fixture must retain visibly active scene lighting'
    sheet=Image.new('RGB',(1200,650),'#11151b');draw=ImageDraw.Draw(sheet)
    for row,style in enumerate(('HD','Carbot')):
        for column,(folder,suffix,title) in enumerate(((a.before,'cpu','Published179, lighting ON'),
                (a.after,'cpu-authored','Authored RGBA over lit scene'),
                (a.after,'cpu','Corrected180 CPU, lighting ON'),
                (a.after,'gpu-field','Corrected180 GLES field'))):
            name=f'{style}-disruption-web-24-light1-{suffix}.ppm'
            sheet.paste(Image.open(folder/'captures'/name).resize((300,300),Image.Resampling.LANCZOS),(column*300,row*325+25))
            draw.text((column*300+5,row*325+5),f'{style}: {title}',fill='white')
    board=a.after/'web-lighting-comparison.png';sheet.save(board)
    sources=source_snapshot(ROOT);sources.update(fixture_snapshot())
    report={'passed':True,'version':'1.9.2','build':180,'sourceSha256':sources,'sourceUnchangedDuringRun':True,
        'oracle':'Independent straight-alpha compositing of decoded authored baked Web RGB and alpha over the same lit renderer background; no material input or production lighting code is used by the reference.',
        'baselineBlackWebDetected':len(black),'baseline':before,'candidate':after,
        'unchangedGuardCaptures':unchanged,'unchangedLitBackgrounds':backgrounds,
        'maximumAuthoredReferenceError':max(int(r['oracle_max']) for r in web),
        'comparisonSheet':{'file':board.name,'sha256':sha(board)},
        'ownedInputSha256':{'images.rel':sha(a.assets/'images.rel'),'carbot/images.rel':sha(a.carbot_assets/'images.rel'),
            **{'core/'+f.name:sha(f) for f in a.core.iterdir() if f.is_file()}},
        'limits':['Production native renderers executed on Mesa llvmpipe GLES, not a physical Android GPU.',
            'Focused 2x HD/Carbot scenes cover six live Web animation frames, normal and optimized GPU lighting, warm material caches and lighting toggle; this is not a claim of retail-host pixel equivalence.',
            'Owned graphics and scene captures stay external to the source package.']}
    a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'samples':after['result']['samples'],'frames':after['result']['renderedFrames'],
        'oldBlackWebFailures':len(black),'oracleMaximumError':report['maximumAuthoredReferenceError'],
        'unchangedGuardCaptures':len(unchanged),'board':str(board)}),flush=True)

if __name__=='__main__':main()
