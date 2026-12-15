#!/usr/bin/env python3
"""Compare real menu draw calls and the web UI's frame clock with the shipped timings."""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import subprocess
import tempfile
import zipfile

from run_audio197 import compiler, java_tools
from run_menu_hover153 import method, block

ROOT=Path(__file__).resolve().parents[1]
TEST=ROOT/'tests/menu199'
JAVA=Path('app/src/main/java/org/openbw/androidtest')
WEB=Path('app/src/main/assets/game')
CAMPAIGNS=('glucmpgn','gluexpcmpgn')
STYLES=('Classic','Remastered','Carbot')

def run(command):
    p=subprocess.run(list(map(str,command)),capture_output=True)
    if p.returncode:
        raise RuntimeError(p.stdout.decode(errors='replace')+p.stderr.decode(errors='replace'))
    return p.stdout

def archived(root,path):
    if root.is_dir():
        f=root/path
        return f.read_text() if f.is_file() else None
    with zipfile.ZipFile(root) as z:
        entry=next((f for f in z.namelist() if f.endswith('/'+str(path))),None)
        return z.read(entry).decode() if entry else None

def fixture(out,data):
    rows=[];pixels={};bins={}
    if data is not None:
        exe=out/'extract'
        run([*compiler(),'-std=c++17','-O1','-w','-I'+str(ROOT/'native-engine'),ROOT/'tests/extract_interface46.cpp','-o',exe])
        def extract(name):
            dest=out/'asset'
            for file in ['patch_rt.mpq','BrooDat.mpq','StarDat.mpq','StarCraft.mpq']:
                proc=subprocess.run([exe,data/file,name.replace('/','\\'),dest],capture_output=True)
                if not proc.returncode:return dest.read_bytes()
            raise ValueError(name)
        for screen in CAMPAIGNS:
            b=extract(f'rez/{screen}.bin')
            bins[screen]=hashlib.sha256(b).hexdigest()
            short=lambda n:struct.unpack_from('<H',b,n)[0]
            word=lambda n:struct.unpack_from('<I',b,n)[0]
            widget=word(66)
            while widget:
                layer=word(widget+66)
                while layer:
                    off=word(layer+10)
                    movie=b[off:b.index(0,off)].decode().lower().replace('\\','/')
                    rows.append((screen,short(widget+32),short(widget+4),short(widget+6),short(layer+4),movie,short(widget+12),short(widget+14),word(widget+24),*(short(widget+d) for d in (54,56,58,60))))
                    if short(layer+4)==7:
                        smk=extract(movie);f=out/'clip.smk';f.write_bytes(smk)
                        rgb=run(['ffmpeg','-v','error','-i',f,'-an','-frames:v','1','-f','rawvideo','-pix_fmt','rgb24','-threads','1','-'])
                        assert len(rgb)>0 and max(rgb)>160,movie
                        pixels[movie]={'smkSha256':hashlib.sha256(smk).hexdigest(),'firstFrameRgbChannelSum':sum(rgb),'atQuarterBrightness':sum(v//4 for v in rgb)}
                    layer=word(layer)
                widget=word(widget)
    else:
        for screen,folder,prefix in zip(CAMPAIGNS,['campaign','expcampaign'],['','x']):
            for id,race in [(6,'prot'),(7,'terr'),(8,'zerg')]:
                for flags,stem in [(4,'disk'),(7,prefix+race),(12,prefix+race+'on')]:
                    rows.append((screen,id,(8-id)*160,10,flags,'glue/'+folder+'/'+stem+'.smk',120,240,16,1,1,118,238))
    assert len(rows)==18
    path=out/'campaigns.tsv'
    path.write_text(''.join('\t'.join(map(str,row))+'\n' for row in rows))
    return path,bins,pixels

def native(out,root,tsv):
    out.mkdir()
    glue=archived(root,JAVA/'NativeGlue.java')
    helpers=['slideDistance','shift','campaignChoice','labelVisible','projector','projectorIntro','startAppearance']
    if 'bottomPanel203(' in glue:helpers+=['bottomPanel203','shiftY']
    if 'int transitionDuration(' in glue:helpers+=['transitionDuration','transitionDone']
    if 'ColorMatrixColorFilter brightnessFilter(' in glue:helpers+=['brightnessFilter']
    src=[block(glue,'  static final class Layer {'),*(method(glue,h) for h in helpers),block(glue,'  void draw(Canvas c, double dt, float viewportWidth) {')]
    if 'ColorMatrixColorFilter brightnessFilter(' in glue:
        src += [line for line in glue.splitlines() if 'static final ColorMatrixColorFilter DIM_' in line]
    results=archived(root,JAVA/'NativeResults.java')
    result_draw=block(results,'  void draw(Canvas c, double dt, float viewportWidth) {')
    motion=result_draw.split('animationElapsed += Math.max(0, dt);')[1].split('RemasteredArt.drawBackdrop(')[0]
    assert 'c.translate(-distance, 0)' in result_draw
    main=out/'NativeMenu.java'
    surface=archived(root,JAVA/'NativeSurface.java')
    hover=method(surface,'updateHover').replace('private void updateHover','void updateHover')
    widget=block(archived(root,JAVA/'NativeArt.java'),'  static final class Widget {')
    adapter=(TEST/'NativeMenu.java.in').read_text().replace('@ACTION_ID@',method(archived(root,JAVA/'ReplayMenuLayout160.java'),'actionId') if 'bottomPanel203(' in glue else '')
    main.write_text(adapter.replace('@METHODS@','\n'.join(src)).replace('@RESULTS_OFFSET@',motion)
                    .replace('@HOVER@',hover).replace('@WIDGET@',widget))
    sources=[main]
    timing=archived(root,JAVA/'MenuMotion195.java')
    if timing:
        f=out/'MenuMotion195.java';f.write_text(timing);sources.append(f)
    javac,java=java_tools();run([javac,'--release','8','-d',out,*sources])
    output={}
    for screen in CAMPAIGNS:
        for style,mode in zip(STYLES,range(3)):
            output[screen+' '+style]=run([java,'-cp',out,'org.openbw.androidtest.NativeMenu',screen,mode,tsv]).decode().splitlines()
    return output

def verify(lines,hd):
    curve={};hover=[]
    for line in lines:
        kind,*v=line.split()
        if kind in ('in','out'):
            ms=int(v[0]);left,right=map(float,v[1:3])
            end=365 if kind=='out' else 670
            r=(1-min(1,ms/end))**3
            progress=1-r if kind=='out' else r
            assert abs(left+(240+(128 if hd else 0))*progress)<.00003,line
            assert abs(right-(300+(128 if hd else 0))*progress)<.00003,line
            assert (v[3]=='true')==(kind=='in' and ms>=670)
            curve[kind+str(ms)]=left
        elif kind=='panel':
            name,offset=v;assert abs(float(offset)+(210+(128 if hd else 0))/8)<.0001,line
        elif kind=='results':
            leaving=v[0]=='true';ms=int(v[1]);offset=float(v[2]);r=(1-min(1,ms/(365 if leaving else 670)))**3
            assert abs(offset+(640+(128 if hd else 0))*(1-r if leaving else r))<.00015,line
        elif kind=='layer':
            hot,id,flags,draws=map(int,v[:4]);brightness=float(v[4]);alpha=int(v[5])
            assert draws==(0 if flags==12 and hot!=id else 1),line
            if draws:
                assert brightness==(.25 if flags==7 and hot!=id else 1),line
                assert alpha==255,line
            hover.append(line)
        else: assert line=='static 0.0 true',line
    assert len(hover)==45 and len(curve)==15
    return curve

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data',type=Path,help='Installed MPQs, including original campaign art')
    p.add_argument('--historical',type=Path,help='1.9.13 source ZIP or unpacked project')
    p.add_argument('--regressed',type=Path,help='1.9.17 source ZIP or unpacked project')
    p.add_argument('--same-regression',type=Path,action='append',default=[],help='Earlier releases to compare with the regressed native renderer')
    p.add_argument('--report',type=Path)
    args=p.parse_args()
    with tempfile.TemporaryDirectory(prefix='stardroid-menu199-') as tmp:
        out=Path(tmp);tsv,bins,pixels=fixture(out,args.data)
        current=native(out/'current',ROOT,tsv)
        curves={k:verify(v,not k.endswith('Classic')) for k,v in current.items()}
        browser=run(['node',TEST/'browser.cjs',ROOT/WEB,tsv]).decode().strip()
        report={'passed':True,'menuSetups':list(current),'installedClassicBins':bins,'classicFrames':pixels,'nativeEntryMs':670,'nativeExitMs':365,'otherMenus':['registry','custom','Terran briefing','Protoss briefing','Zerg briefing','connection','lobby','join','saves/replays','results'],
                'classicLeftPanel':curves['glucmpgn Classic'],'browser':browser,'limits':'Host adapters record production Android draw calls. FFmpeg decodes installed Classic first frames when --data is supplied. HD and Carbot share the tested production layer scheduler. Retail HD/Carbot pixels, physical Android display and physical pointer events were not captured.'}
        if args.historical:
            history=native(out/'historical',args.historical,tsv)
            for key in current:
                # Scores historically rounded the cubic fraction to float before multiplying.
                # Compare that renderer's subpixel positions with a float tolerance.
                for now,old in zip(current[key],history[key]):
                    if now.startswith('results '):
                        new,prev=now.split(),old.split();assert new[:3]==prev[:3] and abs(float(new[3])-float(prev[3]))<=.00015
                    else:assert now==old,(key,now,old)
                assert len(current[key])==len(history[key])
            old_web=out/'historical-web';old_web.mkdir()
            for path in ('ui-original.js','title.js'):
                (old_web/path).write_text(archived(args.historical,WEB/path))
            assert run(['node',TEST/'browser.cjs',old_web,tsv]).decode().strip()==browser
            report['matchesNativeAndWeb1913']=True
        if args.regressed:
            old=native(out/'regressed',args.regressed,tsv)
            for rec in old.values():
                assert any(s.startswith('layer -1 6 7 1 1.00') for s in rec)
                assert next(s for s in rec if s.startswith('in 335 '))!=next(s for s in current['glucmpgn Classic'] if s.startswith('in 335 '))
            report['reproduced1917']={'idleBrightness':1,'classicMidEntry':next(s for s in old['glucmpgn Classic'] if s.startswith('in 335 '))}
            hashes={}
            for name in ('MenuMotion195.java','NativeGlue.java','NativeResults.java'):
                src=archived(args.regressed,JAVA/name);hashes[name]=hashlib.sha256(src.encode()).hexdigest()
                for earlier in args.same_regression:assert archived(earlier,JAVA/name)==src,(earlier.name,name)
            report['matchingPreviousRendererFiles']={file.name:hashes for file in [*args.same_regression,args.regressed]}
        if args.report:args.report.write_text(json.dumps(report,indent=2)+'\n')
        print(json.dumps({key:report[key] for key in ('menuSetups','nativeEntryMs','nativeExitMs','browser')}))

if __name__=='__main__':main()
