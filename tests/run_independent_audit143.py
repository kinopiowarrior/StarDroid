#!/usr/bin/env python3
"""Independent text/input regression audit; owned stock TBL remains an external input.

Reuses the historical mnemonic assertions and executes current HUD name methods.
This is a host Java audit, not a phone or controller-driver test.
"""
from pathlib import Path
import argparse, ast, hashlib, json, os, re, struct, subprocess

ROOT = Path(__file__).resolve().parents[1]
SRC = ROOT / 'app/src/main/java/org/openbw/androidtest'
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--java-home', type=Path, required=True)
p.add_argument('--stock-table', type=Path, required=True)
p.add_argument('--output', type=Path, required=True)
p.add_argument('--report', type=Path, required=True)
a = p.parse_args()
a.output.mkdir(parents=True, exist_ok=True)

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def method(text, pattern):
    start = re.search(pattern, text, re.M).start()
    end = text.index('{', start) + 1
    depth = 1
    while depth:
        depth += (text[end] == '{') - (text[end] == '}')
        end += 1
    return text[start:end]

old = ast.parse((ROOT / 'tests/run_menu_hotkeys11.py').read_text())
old_java = next(n.value.value for n in old.body
    if isinstance(n, ast.Assign) and isinstance(n.value, ast.Constant)
    and isinstance(n.value.value, str) and 'static void textCases()' in n.value.value)
old_method = method(old_java, r'^ static void textCases\(')
hud = (SRC / 'NativeHud.java').read_text()
hud_methods = '\n'.join(method(hud, r'^  String ' + name + r'\(')
    for name in ('unitName', 'commandUnitLabel', 'requirement'))

harness = r'''
package org.openbw.androidtest;
import java.nio.file.*;import java.nio.charset.*;import java.io.*;import java.util.*;
public final class Independent143Test {
 static int checks;
 static void check(boolean okay,String why){checks++;if(!okay)throw new AssertionError(why);}
 static String plain(String value){return NativeArt.clean(value);}
 /* HISTORICAL_MNEMONIC_ASSERTIONS */
 static void word(byte[] b,int p,int n){b[p]=(byte)n;b[p+1]=(byte)(n>>>8);}
 static void dword(byte[] b,int p,int n){word(b,p,n);word(b,p+2,n>>>16);}
 static NativeScenarioText scenario(String... values)throws Exception {
  ByteArrayOutputStream body=new ByteArrayOutputStream();byte[] offsets=new byte[2+2*values.length];word(offsets,0,values.length);
  for(int i=0;i<values.length;i++){word(offsets,2+i*2,offsets.length+body.size());body.write(values[i].getBytes("UTF-8"));body.write(0);}
  byte[] all=new byte[8+offsets.length+body.size()];System.arraycopy("STR ".getBytes("US-ASCII"),0,all,0,4);dword(all,4,all.length-8);
  System.arraycopy(offsets,0,all,8,offsets.length);System.arraycopy(body.toByteArray(),0,all,8+offsets.length,body.size());
  return new NativeScenarioText(all,NativeMapInfo.scan(all),StandardCharsets.UTF_8);
 }
 public static void main(String[] args)throws Exception {
  PortText.load(Files.newInputStream(Paths.get(args[0])));
  StockText143.load(Files.newInputStream(Paths.get(args[1])));
  StockText143.load(Files.newInputStream(Paths.get(args[2])));
  textCases();int mnemonicChecks=checks;
  Hud143 h=new Hud143();String[] originals={"\u0003Élite 第三隊","A\tB\nC\rD\fE","Marine","Начать","Repetir","Supply Depot"};
  h.scenarioText=scenario(originals);
  for(String language:new String[]{"en","ru","de","es","fr","zh","zh-TW","ko","ja"}) {
   PortText.select(language);
   for(int type:new int[]{0,7,109,194,215,227})for(int i=0;i<originals.length;i++) {
    NativeBridge.indices[type]=i+1;
    String expected=originals[i].replace('\t',' ').replace('\n',' ').replace('\r',' ').replace('\f',' ');
    check(h.unitName(type,"fallback").equals(expected),"Custom name altered: "+language+"/"+type+"/"+i);
    check(h.commandUnitLabel(new String[]{"m","Old unit name","1",Integer.toString(type)}).equals(expected),"Production tooltip lost custom name");
   }
   NativeBridge.indices[0]=1;
   for(String label:new String[]{"Select Larva","Build Nydus Exit","Build Interceptor","Build Scarab","Merge Archon","Merge Heroes","Dark Archon"})
    check(h.commandUnitLabel(new String[]{"x",label,"1","0"}).equals(label),"Unit icon replaced action label: "+label);
   for(String authored:new String[]{"\u0003Custom spell","Начать","Marine","Supply Depot"}) {
    String[] f=new String[19];Arrays.fill(f,"");f[1]=authored;f[3]="0";f[7]=authored;f[18]="4";
    check(h.commandUnitLabel(f).equals(authored),"EUD button caption replaced");
    check(h.requirement(f).equals(authored),"EUD requirement caption replaced");
   }
   NativeBridge.indices[0]=999;check(h.unitName(0,"fallback").equals(StockText143.unit(0,"fallback")),"Invalid string did not fall back to stock");
   check(h.unitName(-1,"Unknown").equals("Unknown")&&h.unitName(99999,"Unknown").equals("Unknown"),"Invalid table bounds changed");
   check(StockText143.unit(-1,"Unknown").equals("Unknown")&&StockText143.unit(228,"Unknown").equals("Unknown"),"Invalid unit bounds changed");
  }
  PortText.select("en");h.scenarioText=null;
  check(h.unitName(0,"fallback").equals("Terran Marine"),"Melee retained scenario override");
  System.out.println("PASS "+checks+" checks: "+mnemonicChecks+" historical mnemonic assertions; current HUD names/commands/requirements preserve multilingual CHK and EUD text across9 interface languages");
 }
}
final class NativeArt {
 static class Widget {String text;int flags;}
 static String clean(String value){return value==null?"":value.replaceAll("[\\x01-\\x08\\x0b-\\x1f]","");}
}
final class NativeBridge {static int[]indices=new int[228];static int value(int query,int n){return query==34&&n>=0&&n<indices.length?indices[n]:-1;}static byte[] archiveText(String path){return null;}}
final class Hud143 {
 NativeScenarioText scenarioText;
 final StockText143 stockText143=new StockText143(new String[0]);
 final Maps maps=new Maps();
 String string(int i,String fallback){return stockText143.string(i,fallback);}
 static int number(String[] fields,int i,int fallback){try{return Integer.parseInt(fields[i]);}catch(Exception e){return fallback;}}
 /* CURRENT_HUD_METHODS */
}
final class Maps {JSONObject optJSONObject(String key){return null;}}
final class JSONObject {int optInt(String k,int d){return d;}String optString(String k,String d){return d;}}
'''.replace('/* HISTORICAL_MNEMONIC_ASSERTIONS */', old_method).replace('/* CURRENT_HUD_METHODS */', hud_methods)
generated = a.output / 'Independent143Test.java'
generated.write_text(harness)
real = [SRC / (name+'.java') for name in ('PortText','MenuLabels','StockText143','NativeMapInfo','NativeScenarioText','MapExpansion116','GameLanguage')]
tracked = real + [SRC/'NativeHud.java',SRC/'MainActivity.java',ROOT/'tests/run_menu_hotkeys11.py',ROOT/'tests/UmsText90Test.java',
    ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'app/src/main/assets/native/game-ui-languages143.tsv',
    ROOT/'app/src/main/assets/native/stock-labels143.tsv',Path(__file__)]
before = {str(f.relative_to(ROOT)):sha(f) for f in tracked}
classes = a.output/'classes';classes.mkdir(exist_ok=True)
subprocess.run([a.java_home/'bin/javac','-encoding','UTF-8','-d',classes,*real,generated],check=True)
run = subprocess.run([a.java_home/'bin/java','-cp',classes,'org.openbw.androidtest.Independent143Test',
    ROOT/'app/src/main/assets/native/ui-languages.tsv',ROOT/'app/src/main/assets/native/game-ui-languages143.tsv',
    ROOT/'app/src/main/assets/native/stock-labels143.tsv'],capture_output=True,text=True)
print(run.stdout+run.stderr,end='');run.check_returncode()

# Compare the complete canonical table against the private owner-provided
# English table. The report contains hashes/counts, never bundled game data.
stock=(SRC/'StockText143.java').read_text()
head=stock[stock.index('static final String[] UNITS'):stock.index('private static final Map')]
units=re.findall(r'^\s*"(.*?)", // (\d+)',head,re.M)
table=a.stock_table.read_bytes()
diffs=[]
def original(index):
    offset=struct.unpack_from('<H',table,2+index*2)[0]
    return table[offset:table.index(b'\0',offset)].decode('cp1252')
for value,index in units:
    i=int(index)
    if value.replace('\\"','"') != original(i):diffs.append(i)
assert len(units)==228,'Incomplete canonical unit table'
assert not diffs,'Canonical unit labels differ at IDs '+str(diffs)
labels=re.findall(r'LABELS.put\((\d+),"([^"]*)"\)',stock)
for index,key in labels:
    value=re.sub(r'[\x00-\x09\x0b-\x1f]','',original(int(index))).strip()
    assert key==value,'Stock label differs at ID '+index
ranks=re.findall(r'"([^"]*)"',re.search(r'String\[\] ranks=\{([^}]+)\}',stock).group(1))
assert len(ranks)==23,'Rank table is incomplete'
for i,key in enumerate(ranks):
    assert key==original(1301+i),'Rank differs at ID '+str(1301+i)
assert before=={name:sha(ROOT/name) for name in before},'Audited source changed during tests'
report={'passed':True,'physicalAndroid':False,'scope':'Independent review and host execution; preserved historical menu mnemonic assertions plus production HUD name/requirement methods and real CHK string decoder. Original unit table supplied externally. No physical-controller or phone-rendering coverage.',
    'result':run.stdout.strip(),'canonicalUnitEntriesCompared':len(units),'canonicalUnitMismatches':[],
    'explicitStockLabelsCompared':len(labels),'rankEntriesCompared':len(ranks),
    'stockTableSha256':sha(a.stock_table),'sourceSha256':before,'generatedHarnessSha256':sha(generated)}
a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
