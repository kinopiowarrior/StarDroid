#!/usr/bin/env python3
"""Retain gamepad81 assertions and pixel-test actual resource HUD translation.

Uses the original AWT drawing shim and caller-owned artwork; no Android device
or physical controller is emulated. Historical test files remain unchanged.
"""
from pathlib import Path
import argparse,ast,hashlib,json,os,re,subprocess,shutil
r=Path(__file__).resolve().parents[1];src=r/'app/src/main/java/org/openbw/androidtest'
def snapshot102():
 paths=[*sorted((r/'app/src/main/java').rglob('*.java')),Path(__file__),*[r/'tests'/n for n in ['run_gamepad81.py','run_map_scroll79.py','run_menu_recovery.py','run_menu_tests.py'] if (r/'tests'/n).exists()],r/'app/src/main/assets/native/ui-languages.tsv']
 return {str(p.relative_to(r)):hashlib.sha256(p.read_bytes()).hexdigest() for p in paths}
before102=snapshot102()
p=argparse.ArgumentParser(description=__doc__)
for name in ['data','extract','java-home','android-jar','json-jar','report']:p.add_argument('--'+name,type=Path,required=True)
a=p.parse_args()
for name,value in vars(a).items():setattr(a,name,value.resolve())
os.environ['PATH']=str(a.java_home/'bin')+os.pathsep+os.environ['PATH']
b=r/'build-native/gamepad102';b.mkdir(parents=True,exist_ok=True);assets=b/'assets'
asset_names={'rez/glucustm.bin'}|{'glue/palnl/'+x for x in ['backgnd.pcx','tfont.pcx','teffect.pcx','dlg.grp','tile.grp']}
asset_names|={prefix+'font'+size+'.fnt' for prefix in ['font/','files/font/'] for size in ['8','10','14','16','16x']}
asset_names|={'dlgs/terran.grp','tileset/badlands.wpe','game/tfontgam.pcx','game/icons.grp'}
archive_names={x.name.lower():x for x in a.data.iterdir() if x.is_file()}
input_before102={str(f):hashlib.sha256(f.read_bytes()).hexdigest() for f in archive_names.values()}
def extract(name):
 for slot,archive in enumerate(['stardat.mpq','broodat.mpq','patch_rt.mpq']):
  target=assets/str(slot)/name;target.parent.mkdir(parents=True,exist_ok=True)
  result=subprocess.run([str(a.extract),str(archive_names[archive]),name,str(target)],capture_output=True)
  if result.returncode:target.unlink(missing_ok=True)
for name in asset_names:extract(name)
more=set()
for binary in assets.rglob('*.bin'):more|={name.decode('cp1252').replace('\\','/').lower() for name in re.findall(rb'(?:glue|GLUE)[^\x00]*?\.[pP][cC][xX]',binary.read_bytes())}
for name in more-asset_names:extract(name)

HUD_CHECKS=r'''
 static void hudPositionChecks102(Controls81Test h,String directory)throws Exception{
  NativeBridge.resources102="800\t600\t24\t60\t7\t11\t50\t24\t60\t7\t20";
  int renders=0;
  for(int width:new int[]{640,960})for(float scale:new float[]{1,1.25f,1.5f}){
   h.hud.resourceScale=scale;
   Bitmap original=Bitmap.createBitmap(width,480,Bitmap.Config.ARGB_8888);
   NativeBridge.hudX102=NativeBridge.hudY102=0;h.hud.drawResources(new Canvas(original),width);
   Bitmap moved=Bitmap.createBitmap(width,480,Bitmap.Config.ARGB_8888);
   NativeBridge.hudX102=-220;NativeBridge.hudY102=64;Canvas c=new Canvas(moved);h.hud.drawResources(c,width);
   int dx=Math.round(-220*scale),dy=Math.round(64*scale),visible=0;
   for(int y=0;y<480;y++)for(int x=0;x<width;x++){
    int ox=x-dx,oy=y-dy,expected=ox>=0&&ox<width&&oy>=0&&oy<480?original.image.getRGB(ox,oy):0;
    check(moved.image.getRGB(x,y)==expected,"Actual resource HUD pixel translation differs at width/scale "+width+"/"+scale);
    if(expected!=0)visible++;
   }
   check(visible>100,"Resource pixel test rendered no imported artwork");
   Paint ink=new Paint();ink.setColor(0xffa2b3c4);c.drawRect(0,0,3,3,ink);
   check(moved.image.getRGB(1,1)==0xffa2b3c4,"Resource HUD leaked its Canvas transform");
   NativeBridge.hudX102=NativeBridge.hudY102=0;Bitmap restored=Bitmap.createBitmap(width,480,Bitmap.Config.ARGB_8888);h.hud.drawResources(new Canvas(restored),width);
   for(int y=0;y<480;y++)for(int x=0;x<width;x++)check(original.image.getRGB(x,y)==restored.image.getRGB(x,y),"Zero resource overlay changed ordinary HUD pixels");
   ImageIO.write(original.image,"png",Paths.get(directory,"hud-original-"+width+"-"+scale+".png").toFile());
   ImageIO.write(moved.image,"png",Paths.get(directory,"hud-moved-"+width+"-"+scale+".png").toFile());renders+=2;
  }
  NativeBridge.hudX102=32767;NativeBridge.hudY102=-32768;
  Bitmap outside=Bitmap.createBitmap(640,480,Bitmap.Config.ARGB_8888);h.hud.drawResources(new Canvas(outside),640);
  for(int y=0;y<480;y++)for(int x=0;x<640;x++)check(outside.image.getRGB(x,y)==0,"Intentional offscreen resource position was clamped");
  NativeBridge.hudX102=NativeBridge.hudY102=0;NativeBridge.resources102=null;h.hud.resourceScale=1;
  System.out.println("PASS "+renders+" actual resource HUD pixel renders, adaptive width, scale, original baseline, signed offscreen origin and Canvas restoration");
 }
'''
def adapt102():
 key='org/openbw/androidtest/Controls81Test.java'
 h=sources[key]
 fields=''.join('final EudScroll102 '+name+'=new EudScroll102(i->NativeBridge.value(50,i));\n' for name in ['eudDesktopScroll102','eudTouchScroll102','eudPadScroll102'])
 h=h.replace(' final DesktopSettings desktopSettings=',fields+' final DesktopSettings desktopSettings=')
 h=h.replace('int selections,imports,commandPercent=100,','int selections,imports,groupPercent=100,commandPercent=100,')
 h=h.replace('h.commandPercent=command;','h.groupPercent=command;h.commandPercent=command;').replace('h.commandPercent=size[0];','h.groupPercent=size[0];h.commandPercent=size[0];')
 h=h.replace('int selections,imports,groupPercent=100,','float mapDetailsOffset;float mapDetailsMaxOffset(){return 0;}void pickMapImport(){} int selections,imports,groupPercent=100,')
 h=h.replace(' public static void main(String[]args)throws Exception{',HUD_CHECKS+'\n public static void main(String[]args)throws Exception{')
 h=h.replace(' for(int i=0;i<3;i++)h.hud.supplyIcons[i]=NativeArt.grp(icons,4+i,h.hud.palette,true,false);',' for(int i=0;i<3;i++)h.hud.supplyIcons[i]=NativeArt.grp(icons,4+i,h.hud.palette,true,false);hudPositionChecks102(h,args[1]);')
 h=h.replace(' public static void main(String[]args)throws Exception{','\n'+production('currentListOffset')+'\n'+production('scrollMapDetails')+'\n'+production('centerPortrait')+'\n public static void main(String[]args)throws Exception{')
 sources[key]=h
 key='org/openbw/androidtest/NativeBridge.java';bridge=sources[key]
 bridge=bridge.replace('static int commands,lastOp,selection;', 'static int hudX102,hudY102;static String resources102;static int commands,lastOp,selection;')
 bridge=bridge.replace('static String text(int id){return ', 'static String text(int id){if(resources102!=null)return resources102;return ')
 bridge=bridge.replace('return a==21?groups[b]:0;', 'return a==52?hudX102:a==53?hudY102:a==21?groups[b]:0;')
 sources[key]=bridge
 # Exercise the real multi-race supply parsing rather than the older shim's
 # always-default helper. Keep all original retained assertions intact.
 key='org/openbw/androidtest/NativeHud.java'
 sources[key]=sources[key].replace('int unload=-1','int centerUnit=-1,unload=-1')
 sources[key]=sources[key].replace('static int number(String[]f,int i,int d){return d;}', 'static int number(String[]f,int i,int d){try{return Integer.parseInt(f[i]);}catch(Exception e){return d;}}')
 sources['org/openbw/androidtest/MapDetailsLayout.java']=(src/'MapDetailsLayout.java').read_text()
 sources['org/openbw/androidtest/EudScroll102.java']=(src/'EudScroll102.java').read_text()

# Execute the retained harness construction and all its assertions, replacing
# only obsolete setup paths, added production fields, and the output receipt.
script=(r/'tests/run_gamepad81.py').read_text().replace("str(r/'.tools/android-35/android.jar')","str(a.android_jar)")
tree=ast.parse(script);active=False;adapted=False
for node in tree.body:
 if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='old' for t in node.targets):active=True
 if not active:continue
 if isinstance(node,ast.For) and isinstance(node.target,ast.Tuple) and [x.id for x in node.target.elts if isinstance(x,ast.Name)]==['name','text']:
  adapt102();adapted=True
 if isinstance(node,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='jar' for t in node.targets):
  jar=a.json_jar;continue
 if isinstance(node,ast.Expr) and isinstance(node.value,ast.Call) and isinstance(node.value.func,ast.Attribute) and node.value.func.attr=='write_text':continue
 exec(compile(ast.Module(body=[node],type_ignores=[]),str(r/'tests/run_gamepad81.py'),'exec'))
assert adapted
files=[*files,src/'EudScroll102.java',r/'tests/run_gamepad81.py',r/'tests/run_map_scroll79.py',r/'tests/run_menu_recovery.py',r/'tests/run_menu_tests.py']
files=[f for f in files if f.exists()]
a.report.parent.mkdir(parents=True,exist_ok=True)
a.report.write_text(json.dumps(dict(build=102,passed=True,physicalAndroid=False,retainedBaseline='run_gamepad81.py all original assertions',
 scope='Actual controller/group methods and actual NativeHud.drawResources pixels through retained AWT/JNI shims; not physical Android execution',
 methods=names+['touch','drawResources'],result=result.stdout.strip(),
 sourceSha256={str(f.relative_to(r)):hashlib.sha256(f.read_bytes()).hexdigest() for f in files},
 artworkInputSha256={str(f):hashlib.sha256(f.read_bytes()).hexdigest() for f in archive_names.values()},
 pixelRenders=[str(f.relative_to(r)) for f in sorted(b.glob('hud-*.png'))]),indent=2)+'\n')

receipt=json.loads(a.report.read_text());receipt['sourceSha256']=before102;receipt['sourcesUnchangedDuringRun']=before102==snapshot102();receipt['originalInputsUnchangedDuringRun']=receipt['artworkInputSha256']==input_before102;receipt['passed']=receipt['passed'] and receipt['sourcesUnchangedDuringRun'] and receipt['originalInputsUnchangedDuringRun'];a.report.write_text(json.dumps(receipt,indent=2)+'\n')
if not receipt['passed']:raise SystemExit(1)
