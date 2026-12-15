#!/usr/bin/env python3
"""Render the production map screens/modal with original assets on an AWT adapter.

Requires caller-owned game archives and a JDK. Assets and captures stay in the
ignored build directory; this does not claim Android device testing.
"""
from pathlib import Path
import argparse, hashlib, json, os, re, shutil, subprocess

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT/'app/src/main/java/org/openbw/androidtest'
OUT = ROOT/'build-native/lobby-ui94'

def launch(command, **kwargs):
    executable=Path(str(command[0]))
    if executable.is_file() and not os.access(executable,os.X_OK):
        executable.chmod(executable.stat().st_mode|0o111)
    return subprocess.run(command,**kwargs)

def method(source, name):
    starts=list(re.finditer(r'^  (?:@Override )?(?:private |public |protected )(?:static )?[^{}\n;]+\b'+name+r'\(',source,re.M))
    if not starts: starts=list(re.finditer(r'^  [A-Za-z][A-Za-z0-9_<>,\[\]?]*[ \t]+'+name+r'\(',source,re.M))
    if not starts: raise RuntimeError('Missing production method '+name)
    return '\n\n'.join(extract_method(source,start) for start in starts)

def extract_method(source,start):
    opening=source.index('{',start.start()); index=opening+1; depth=1; state='code'
    while depth:
        ch=source[index]; nxt=source[index:index+2]
        if state=='line':
            if ch=='\n':state='code'
        elif state=='block':
            if nxt=='*/':state='code';index+=1
        elif state in ('"',"'"):
            if ch=='\\':index+=1
            elif ch==state:state='code'
        elif nxt=='//':state='line';index+=1
        elif nxt=='/*':state='block';index+=1
        elif ch in ('"',"'"):state=ch
        elif ch=='{':depth+=1
        elif ch=='}':depth-=1
        index+=1
    return source[start.start():index]

def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--data',type=Path,required=True)
    parser.add_argument('--warning-map',type=Path,help='Optional caller Lurker Defense SOLO 1.37 map to verify its obsolete capacity warning is removed; never bundled')
    parser.add_argument('--owner-map',type=Path,action='append',default=[],help='Optional original map whose nonstandard-owner/EUD warning is rendered and checked')
    parser.add_argument('--java-home',type=Path,default=Path(os.environ['JAVA_HOME']) if os.environ.get('JAVA_HOME') else None)
    args=parser.parse_args();OUT.mkdir(parents=True,exist_ok=True)
    base=ROOT/'build-native/menu76';assets=OUT/'assets'
    (base/'extract-interface').chmod((base/'extract-interface').stat().st_mode|0o111)
    if not (base/'extract-interface').exists() or not (base/'android').is_dir():
        raise SystemExit('First run tests/run_menu_recovery.py with your game archive directory.')
    shutil.copytree(base/'android',OUT/'android',dirs_exist_ok=True)
    shutil.copytree(base/'assets',assets,dirs_exist_ok=True)
    names={'rez/'+n+'.bin' for n in ['glucustm','gluchat']}
    names|={'font/font.gid','game/tminimap.pcx'}
    names|={prefix+'font'+size+'.fnt' for prefix in ['files/font/','font/'] for size in ['8','10','12','14','16','16x','32','50']}
    names|={'glue/chatroom/'+n for n in ['pjoin.pcx','plist.pcx']}
    names|={'tileset/'+tile+suffix for tile in ['badlands','platform','install','ashworld','jungle','desert','ice','twilight'] for suffix in ['.cv5','.vx4','.vr4','.wpe']}
    def extract(name):
        results=[]
        for slot,archive in enumerate(['STARDAT.MPQ','BROODAT.MPQ','patch_rt.mpq']):
            target=assets/str(slot)/name;target.parent.mkdir(parents=True,exist_ok=True)
            result=launch([str(base/'extract-interface'),str(args.data/archive),name,str(target)],capture_output=True)
            if result.returncode:target.unlink(missing_ok=True)
            else:results.append(target.read_bytes())
        return results
    extra=set()
    for name in sorted(names):
        for data in extract(name):
            if name.endswith('.bin'):
                extra|={s.decode('cp1252').replace('\\','/').lower() for s in re.findall(rb'(?:glue|GLUE)[^\x00]*?\.[pP][cC][xX]',data)}
    for name in sorted(extra-names):extract(name)
    chk=OUT/'weave.chk'
    launch([str(base/'extract-interface'),str(ROOT/'app/src/main/assets/native/weave.scx'),'staredit\\scenario.chk',str(chk)],check=True,capture_output=True)
    community=OUT/'eclectic-defense.chk'
    launch([str(base/'extract-interface'),str(ROOT/'app/src/main/assets/ums/EclecticDefense_v1.scx'),'staredit\\scenario.chk',str(community)],check=True,capture_output=True)
    warning_args=[''];warning_input=None;owner_inputs=[];owner_args=[]
    if args.warning_map:
        warning_input={'name':args.warning_map.name,'mapSha256':hashlib.sha256(args.warning_map.read_bytes()).hexdigest()}
        warning_chk=OUT/'caller-warning-map.chk'
        launch([str(base/'extract-interface'),str(args.warning_map),'staredit\\scenario.chk',str(warning_chk)],check=True,capture_output=True)
        warning_input['chkSha256']=hashlib.sha256(warning_chk.read_bytes()).hexdigest()
        warning_args=[str(warning_chk)]
    for index,owner_map in enumerate(args.owner_map):
        owner_chk=OUT/('owner-warning-'+str(index)+'.chk')
        launch([str(base/'extract-interface'),str(owner_map),'staredit\\scenario.chk',str(owner_chk)],check=True,capture_output=True)
        owner_inputs.append({'path':str(owner_map),'name':owner_map.name,'mapSha256':hashlib.sha256(owner_map.read_bytes()).hexdigest(),'chkSha256':hashlib.sha256(owner_chk.read_bytes()).hexdigest()})
        owner_args.append(str(owner_chk))
    canvas=OUT/'android/graphics/Canvas.java';code=(base/'android/graphics/Canvas.java').read_text()
    code=code.replace('public int save(){','public void drawRoundRect(RectF r,float rx,float ry,Paint p){g.setColor(new java.awt.Color(p.color,true));g.fill(new java.awt.geom.RoundRectangle2D.Float(r.left,r.top,r.width(),r.height(),rx*2,ry*2));}public int save(){')
    code=code.replace('public int save(){','public void clipRect(RectF r){clipRect(r.left,r.top,r.right,r.bottom);}public void drawColor(int color){g.setColor(new java.awt.Color(color,true));g.fillRect(0,0,10000,10000);}public int save(){')
    code=code.replace('public void drawBitmap(Bitmap b,float x,float y,Paint p){','public void drawBitmap(Bitmap b,float x,float y,Paint p){filter(p);').replace('public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){','public void drawBitmap(Bitmap b,Object src,RectF dst,Paint p){filter(p);')
    code=code.replace('public int save(){','private void filter(Paint p){g.setRenderingHint(RenderingHints.KEY_INTERPOLATION,p!=null&&p.filtered?RenderingHints.VALUE_INTERPOLATION_BILINEAR:RenderingHints.VALUE_INTERPOLATION_NEAREST_NEIGHBOR);}public int save(){')
    code=code.replace('filter(p);g.drawImage(b.image,AffineTransform.getTranslateInstance(x,y),null);','filter(p);Composite old=g.getComposite();g.setComposite(AlphaComposite.getInstance(AlphaComposite.SRC_OVER,p==null?1f:p.alpha/255f));g.drawImage(b.image,AffineTransform.getTranslateInstance(x,y),null);g.setComposite(old);')
    code=code.replace('g.drawImage(b.image,t,null);','Composite old=g.getComposite();g.setComposite(AlphaComposite.getInstance(AlphaComposite.SRC_OVER,p==null?1f:p.alpha/255f));g.drawImage(b.image,t,null);g.setComposite(old);')
    canvas.write_text(code)
    rect=OUT/'android/graphics/RectF.java';code=(base/'android/graphics/RectF.java').read_text().replace('public float width(){','public float centerX(){return (left+right)/2;}public float centerY(){return (top+bottom)/2;}public float width(){');rect.write_text(code)
    testdir=OUT/'org/openbw/androidtest';testdir.mkdir(parents=True,exist_ok=True)
    bridge=(base/'org/openbw/androidtest/NativeBridge.java').read_text()
    bridge=bridge.replace('static int[] movieOpen(byte[] b,boolean audio){throw new UnsupportedOperationException();}', 'static int syntheticMovieColor,nextMovie;static Map<Integer,Integer> movieColors=new HashMap<>();static int[] movieOpen(byte[] b,boolean audio){if(syntheticMovieColor==0)throw new UnsupportedOperationException();int id=++nextMovie;movieColors.put(id,syntheticMovieColor);return new int[]{id,32,32,2,100};}')
    bridge=bridge.replace('static void movieFrame(int id,double t,boolean loop,Bitmap bitmap){}','static void movieFrame(int id,double t,boolean loop,Bitmap bitmap){Integer color=movieColors.get(id);if(color!=null)for(int y=0;y<bitmap.getHeight();y++)for(int x=0;x<bitmap.getWidth();x++)bitmap.image.setRGB(x,y,color);}')
    (testdir/'NativeBridge.java').write_text(bridge)
    (testdir/'NativeHud.java').write_text('package org.openbw.androidtest;final class NativeHud {static int number(String[] f,int i,int fallback){try{return Integer.parseInt(f[i]);}catch(Exception e){return fallback;}}}')
    surface=(SRC/'NativeSurface.java').read_text()
    routing={
        'modalClearsUnderlyingButtons':method(surface,'drawModal').index('buttons.clear()')<method(surface,'drawModal').index('drawMapDetails(c)'),
        'renderFlushesThenShieldsBackground':bool(re.search(r'flushMenuButtons\(\);\s*buttons.clear\(\);\s*menuBehindModal=false;\s*drawModal\(c\)',surface)),
        'backClosesDetails': 'if(modal.equals("map-details")){closeMapDetails();return;}' in method(surface,'modalBack'),
        'escapeRoutesToBack':'KEYCODE_ESCAPE' in method(surface,'desktopKey') and 'resetDesktop(false);back();' in method(surface,'desktopKey'),
        'enterClosesDetails':'symbol==13' in method(surface,'desktopKey') and 'closeMapDetails();' in method(surface,'desktopKey'),
        'keyboardScrollKeys':'mapDetailsScrollKey(key)' in method(surface,'desktopKey') and 'scrollMapDetails' in method(surface,'desktopKey'),
        'wheelScrollIsModalScoped':'modal.equals("map-details")' in method(surface,'desktopWheel') and 'scrollMapDetails' in method(surface,'desktopWheel'),
        'touchDescriptionRoutesToSharedList':'new MapDetailsLayout(logicalWidth).description.contains(x,y) ? "map-details"' in surface,
        'openDismissesChatKeyboard':'if(chatEditing)closeChat();' in method(surface,'openMapDetails'),
        'thumbnailOnly': 'Map information' not in surface,
        'backClosesColors':'if(modal.equals("lobby-colors")){closeLobbyColors();return;}' in method(surface,'modalBack'),
        'colorModalRoutes':'drawLobbyColorPicker(c)' in method(surface,'drawModal'),
        'creditsRemoved':'Bundled map credits' not in surface and 'map-credits' not in surface,
        'importBackGuarded':'if(modal.equals("map-import")){closeMapImport();return;}' in method(surface,'modalBack'),
    }
    if not all(routing.values()):raise RuntimeError('Input routing regression: '+repr(routing))
    template=(ROOT/'tests/LobbyUi94Harness.java.in').read_text()
    selected=json.loads((ROOT/'tests/lobby_ui94_methods.json').read_text())
    methods='\n\n'.join(method(surface,name) for name in selected)
    (testdir/'LobbyUi94Harness.java').write_text(template.replace('/* PRODUCTION_METHODS */',methods))
    production=[SRC/(name+'.java') for name in ['NativeArt','NativeGlue','NativeResults','MenuLabels','MenuHotkeys','ClassicFontCipher','GameLanguage','PortText','MatchSetup','NativeMaps','NativeMapInfo','NativeMapCheck','NativeMapPreview','MapDetailsLayout','MapImportState','GameDataOperation']]
    files=list((OUT/'android').rglob('*.java'))+list(testdir.glob('*.java'))+production+[ROOT/'tests/CampaignReveal92Test.java',ROOT/'tests/Punctuation92Test.java']
    java=args.java_home/'bin/java' if args.java_home else Path(shutil.which('java'))
    javac=args.java_home/'bin/javac' if args.java_home else Path(shutil.which('javac'))
    jar=ROOT/'build-native/json-20240303.jar';classpath=os.pathsep.join(map(str,[OUT/'classes',jar]))
    tracked=production+[SRC/'NativeSurface.java',Path(__file__),ROOT/'tests/LobbyUi94Harness.java.in',ROOT/'tests/lobby_ui94_methods.json',ROOT/'tests/CampaignReveal92Test.java',ROOT/'tests/Punctuation92Test.java']
    before={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
    launch([str(javac),'-encoding','UTF-8','--release','8','-cp',str(jar),'-d',str(OUT/'classes'),*map(str,files)],check=True)
    run=launch([str(java),'-Djava.awt.headless=true','-Xmx256m','-cp',classpath,'org.openbw.androidtest.LobbyUi94Harness',str(assets),str(OUT),str(chk),str(ROOT/'app/src/main/assets/native/ui-languages.tsv'),str(community),*warning_args,*owner_args],capture_output=True,text=True,timeout=120)
    (OUT/'test.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr,end='');run.check_returncode()
    reveal=launch([str(java),'-Djava.awt.headless=true','-cp',classpath,'org.openbw.androidtest.CampaignReveal92Test',str(assets),str(OUT)],capture_output=True,text=True,timeout=120)
    print(reveal.stdout+reveal.stderr,end='');reveal.check_returncode()
    punctuation=launch([str(java),'-Djava.awt.headless=true','-cp',classpath,'org.openbw.androidtest.Punctuation92Test',str(assets),str(OUT)],capture_output=True,text=True,timeout=120)
    print(punctuation.stdout+punctuation.stderr,end='');punctuation.check_returncode()
    after={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
    if warning_input and warning_input['mapSha256']!=hashlib.sha256(args.warning_map.read_bytes()).hexdigest():raise RuntimeError('Caller map changed during rendering')
    for owner_input,owner_map in zip(owner_inputs,args.owner_map):
        if owner_input['mapSha256']!=hashlib.sha256(owner_map.read_bytes()).hexdigest():raise RuntimeError('Caller owner-warning map changed during rendering')
    if before!=after:raise RuntimeError('Production source changed during rendering: rerun final QA.')
    report={'passed':True,'physicalAndroid':False,'renderer':'Production NativeSurface methods/NativeGlue/NativeArt with caller original art and AWT Canvas adapter','output':run.stdout.strip(),'callerWarningMap':warning_input,'callerOwnerWarningMaps':owner_inputs,'images':json.loads((OUT/'captures.json').read_text()),'sourceSha256':after,'inputsUnchangedDuringExecution':True,'inputRoutingSourceChecks':routing,'bounds640':{'panel':[20,28,620,452],'preview':[42,148,278,384],'description':[292,148,576,384],'close':[240,408,400,436]},'limitations':['Desktop AWT adapter; not physical Android touch/gamepad input','Animated glue movies omitted by host adapter; static original artwork and fonts used','Keyboard Back/Escape/wheel routing inspected in production source; touch scrolling, map import snapshot delivery, and modal button callbacks executed on host','Real-community captures use original Eclectic Defense metadata/terrain; caller-Lurker captures verify metadata and layout for the supplied map; simulation compatibility is tested separately; capacity-3500 captures use synthetic placements with a long description; remaining captures use synthetic edge cases with Weave terrain or aspect-ratio fixtures']}
    report['teamLabels']={'default':'Team 1 through Team 4 for UMS; Team 1 through Team 8 for adjustable melee teams','umsNames':'Original FORC string IDs resolved from classic STR and STRx; map team titles drawn literally without UI translation or mnemonic substitution','longNames':'Smaller original font, two lines when row height permits, then bounded ellipsis; full titles included in existing scrollable map-info popup','multiplayerColumns':{'player':[52,164],'race':[172,248],'team':[256,356]},'soloColumns':{'player':[33,159],'race':[167,245],'team':[253,356]},'alliances':'Authored FORC player groups and alliance flags unchanged','network':'Display labels are parsed independently from the same transferred scenario; no protocol or serialized setup change'}
    (ROOT/'validation/font-punctuation94.json').write_text(json.dumps({'passed':True,'output':punctuation.stdout.strip(),'sourceSha256':after,'inputsUnchangedDuringExecution':before==after,'limitations':['Original bitmap fonts with desktop system-font Unicode fallback','Android fallback rasterization may differ; no physical Android validation']},indent=2)+'\n')
    (ROOT/'validation/campaign-reveal94.json').write_text(json.dumps({'passed':True,'output':reveal.stdout.strip(),'sourceSha256':after,'inputUnchangedDuringExecution':before==after,'limitations':['Original BIN metadata and production NativeGlue/NativeArt.Movie draw path','Movie pixels supplied by synthetic opaque frames; original campaign movie assets unavailable','Desktop AWT alpha compositing; no physical Android validation']},indent=2)+'\n')
    (ROOT/'validation/lobby-ui94.json').write_text(json.dumps(report,indent=2)+'\n')

if __name__=='__main__':main()
