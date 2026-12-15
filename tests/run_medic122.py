#!/usr/bin/env python3
"""Verify native Medic permissions/dispatch and production Android slot binding."""
from pathlib import Path
import argparse,datetime,fcntl,hashlib,json,re,struct,subprocess
ROOT=Path(__file__).resolve().parents[1]
SRC=ROOT/'app/src/main/java/org/openbw/androidtest'
def sha(p):return hashlib.sha256(Path(p).read_bytes()).hexdigest()
def sources():
    paths=[p for folder in ('native-engine','native','vendor') for p in (ROOT/folder).rglob('*') if p.is_file() and p.suffix in {'.h','.cpp','.c'}]
    paths += [ROOT/p for p in ('tests/native_medic122.cpp','tests/run_medic122.py','tests/native_ums_integration89.cpp','patches/native-medic122.patch','app/src/main/assets/native/commands.json','web/classic.js')]
    paths += [SRC/n for n in ('NativeHud.java','CommandSlots.java')]
    return {str(p.relative_to(ROOT)):sha(p) for p in sorted(set(paths))}
def extract(text,name):
    m=re.search(r'^  (?:private )?(?:static )?[\w<>\[\]]+ '+name+r'\(',text,re.M);assert m,name
    end=text.index('{',m.end())+1;depth=1
    while depth:
        if text[end]=='{':depth+=1
        elif text[end]=='}':depth-=1
        end+=1
    return text[m.start():end]
def stock_slots(icons=False):
    header=(ROOT/'native-engine/web/eud_stock_buttons96.h').read_text().split('words[]={',1)[1].split('};',1)[0]
    b=b''.join(struct.pack('<I',int(x,16)) for x in re.findall(r'0x([0-9a-f]+)u',header));base=0x515be8
    count,pointer,_=struct.unpack_from('<III',b,0x5187e8+34*12-base)
    labels={0x424440:'Move',0x4233f0:'Stop',0x424140:'Patrol',0x423370:'Hold',0x4239e0:'Heal'}
    result={}
    for i in range(count):
        pos,icon,req,action,req_arg,arg,label,unused=struct.unpack_from('<HHIIHHHH',b,pointer+20*i-base)
        name=labels.get(action)
        if action==0x423f70:name={24:'Restoration',30:'Optical Flare'}[arg]
        assert name and name not in result
        result[name]=icon if icons else pos-1
    assert len(result)==7
    return result
def java_test(out,java,slots):
    text=(SRC/'NativeHud.java').read_text()
    methods='\n'.join(extract(text,n) for n in ('number','commandBindings','commandHitForSlot','map'))
    maps=json.loads((ROOT/'app/src/main/assets/native/commands.json').read_text())
    entries=[]
    for group,values in maps.items():
        if all(isinstance(v,int) for v in values.values()):
            for k,v in values.items():entries.append('DATA.put('+json.dumps(group+'\t'+k)+','+str(v)+');')
    expected=''.join('expected.put('+json.dumps(k)+','+str(v)+');' for k,v in slots.items())
    files={
      'org/openbw/androidtest/NativeHud.java':'package org.openbw.androidtest;import java.util.*;import org.json.JSONObject;final class NativeHud{String previous="";int page;JSONObject maps=new JSONObject();static class Hit{int slot=-1;String[]fields;boolean more;}'+methods+'}',
      'org/openbw/androidtest/NativeBridge.java':'package org.openbw.androidtest;final class NativeBridge{static int value(int a,int b){return 0;}static byte[] archiveText(String path){return null;}}',
      'org/json/JSONObject.java':'package org.json;import java.util.*;public final class JSONObject{static final Map<String,Integer>DATA=new HashMap<>();static{'+''.join(entries)+'}String prefix="";public JSONObject(){}private JSONObject(String p){prefix=p;}public JSONObject optJSONObject(String key){return new JSONObject(prefix+key+"\\t");}public int optInt(String key,int fallback){return DATA.getOrDefault(prefix+key,fallback);}}',
      'org/openbw/androidtest/Medic122.java':r'''package org.openbw.androidtest;import java.util.*;import java.nio.file.*;public final class Medic122{
static int checks;static void need(boolean v,String s){++checks;if(!v)throw new AssertionError(s);}
public static void main(String[]args)throws Exception{Map<String,Integer>expected=new HashMap<>();EXPECTED
 for(String path:args){String wire=new String(Files.readAllBytes(Paths.get(path)),java.nio.charset.StandardCharsets.UTF_8);NativeHud hud=new NativeHud();
  Set<String>found=new HashSet<>();for(int slot=0;slot<9;++slot){NativeHud.Hit hit=hud.commandHitForSlot(slot,wire,34);if(hit==null)continue;
   need(!hit.more,"Medic card unexpectedly paginates");String label=hit.fields[1];need(expected.containsKey(label),"Unexpected Medic command "+label);
   need(expected.get(label)==slot,"Wrong retail slot for "+label+" in "+path);need(found.add(label),"Duplicate command");
  }
  need(found.contains("Heal"),"Heal disappeared");need(hud.commandHitForSlot(2,wire,34)==null,"Top right should remain empty");
  need(hud.commandHitForSlot(5,wire,34)==null,"Middle right should remain empty");
  if(path.endsWith("patriots-blood.tsv")){need(hud.commandHitForSlot(7,wire,34)!=null,"Mission Restoration absent");need(hud.commandHitForSlot(8,wire,34)==null,"Mission forbidden Flare visible");}
  // EUD-author positions still take priority over standard labels/slots.
  String[] lines=wire.split("\n");for(int i=1;i<lines.length;++i){String[] f=lines[i].split("\t",-1);if(f[1].equals("Heal")){f[18]="2";lines[i]=String.join("\t",f);}}
  String authored=String.join("\n",lines);NativeHud.Hit authoredHeal=hud.commandHitForSlot(2,authored,34);
  need(authoredHeal!=null&&authoredHeal.fields[1].equals("Heal"),"Authored slot overridden");need(hud.commandHitForSlot(6,authored,34)==null,"Authored Heal duplicated");
 }
 System.out.println("PASS "+checks+" Android binding checks; 17 actual native cards; stock retail positions; EUD precedence");}}
'''.replace('EXPECTED',expected)}
    files['org/openbw/androidtest/CommandSlots.java']=(SRC/'CommandSlots.java').read_text()
    for name,data in files.items():p=out/name;p.parent.mkdir(parents=True,exist_ok=True);p.write_text(data)
    subprocess.run([str(java/'bin/javac'),'-d',str(out/'classes'),*[str(out/n) for n in files]],check=True)
    cards=sorted(out.glob('*.tsv'));assert len(cards)==17
    run=subprocess.run([str(java/'bin/java'),'-cp',str(out/'classes'),'org.openbw.androidtest.Medic122',*map(str,cards)],capture_output=True,text=True,errors='replace')
    print(run.stdout,run.stderr);assert run.returncode==0
    return dict(output=run.stdout,checks=int(re.search(r'PASS (\d+)',run.stdout)[1]),cardSha256={p.name:sha(p) for p in cards})
def main():
    p=argparse.ArgumentParser();p.add_argument('--data',type=Path,required=True);p.add_argument('--campaign-data',type=Path,required=True);p.add_argument('--java-home',type=Path,required=True);p.add_argument('--skip-build',action='store_true');p.add_argument('--out',type=Path,default=ROOT/'build-native/medic122');p.add_argument('--report',type=Path,default=ROOT/'validation/medic122.json');a=p.parse_args()
    out=a.out.resolve();out.mkdir(parents=True,exist_ok=True);exe=out/'native-medic122';receipt=out/'compile-receipt.json';steps=[]
    commands=[['gcc','-O2','-c',str(ROOT/'vendor/libsmacker/smacker.c'),'-o',str(out/'smacker.o')],['g++','-std=c++17','-O1','-g0','-pthread','-DOPENBW_ENABLE_UI','-DOPENBW_NO_SDL_IMAGE','-DOPENBW_NO_SDL_MIXER',*['-I'+str(ROOT/'native-engine'/d) for d in ('','ui','web')],str(ROOT/'tests/native_medic122.cpp'),str(ROOT/'native/generated/wasm_backend.cpp'),str(out/'smacker.o'),'-o',str(exe)]]
    with (ROOT.parent/'native122-compile.lock').open('a+') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX);before=sources()
        if a.skip_build:
            old=json.loads(receipt.read_text())
            # Only compiled C/C++ inputs bind the executable; Java/Python/JSON
            # are read afresh below and are independently bound in the report.
            compiled=lambda values:{k:v for k,v in values.items() if Path(k).suffix in {'.h','.cpp','.c'}}
            assert compiled(old['sourceSha256'])==compiled(before) and old['binarySha256']==sha(exe) and old['commands']==commands,'Stale Medic binary'
        else:
            for i,cmd in enumerate(commands):
                print('Compile',i,flush=True)
                with (out/f'compile-{i}.log').open('w') as log:r=subprocess.run(cmd,stdout=log,stderr=subprocess.STDOUT)
                assert r.returncode==0,(out/f'compile-{i}.log').read_text()[-6000:]
            assert sources()==before,'Sources changed during compile'
            receipt.write_text(json.dumps(dict(sourceSha256=before,binarySha256=sha(exe),commands=commands),indent=2)+'\n')
    inputs=[a.data/n for n in ('StarDat.mpq','BrooDat.mpq','patch_rt.mpq')]+[a.campaign_data/'BroodWar.mpq']
    input_hash={p.name:sha(p) for p in inputs}
    run=subprocess.run([str(exe),str(a.data.resolve()),str(a.campaign_data.resolve()),str(out)],capture_output=True,text=True,errors='replace')
    (out/'native.log').write_text(run.stdout+run.stderr);print(run.stdout,run.stderr);assert run.returncode==0
    result=json.loads(next(s[7:] for s in run.stdout.splitlines() if s.startswith('RESULT ')))
    slots=stock_slots();icons=stock_slots(icons=True);icon_checks=0
    for card in out.glob('*.tsv'):
        for line in card.read_text().splitlines()[1:]:
            fields=line.split('\t')
            if fields[1] in ('Heal','Restoration','Optical Flare'):
                assert int(fields[10])==icons[fields[1]],'Spell icon differs from retail BUTTONSET: '+fields[1]
                icon_checks+=1
    bindings=java_test(out,a.java_home.resolve(),slots)
    bindings['retailSpellIconChecks']=icon_checks
    # The retained web host shares the same fixed slots.
    web=(ROOT/'web/classic.js').read_text();assert "Restoration:7,'Optical Flare':8,Heal:6" in web
    assert sources()==before and {p.name:sha(p) for p in inputs}==input_hash,'Inputs changed during run'
    report=dict(build=122,passed=True,createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),sourceSha256=before,inputSha256=input_hash,binarySha256=sha(exe),native=result,android=bindings,retailSlotsZeroBased=slots,retailIcons=icons,commands=commands,scope='Actual Patriot\'s Blood rules with a Medic fixture, 16 scenario research states, native ability targeting, and production NativeHud slot lookup from native card wires. Numeric retail BUTTONSET is the layout oracle. No physical Android device assertion.')
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
