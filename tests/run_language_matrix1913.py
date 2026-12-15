#!/usr/bin/env python3
"""Run production locale selection for every supported combination, without user game assets."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
src=root/'app/src/main/java/org/openbw/androidtest'
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--json-jar',type=Path,default=root/'build-native/test-deps/json.jar')
parser.add_argument('--report',type=Path)
args=parser.parse_args()
with tempfile.TemporaryDirectory() as tmp:
    out=Path(tmp)
    files=[]
    stubs={'NativeBridge':'static int calls; static byte[] table; static java.util.Map<String,byte[]> tables=new java.util.HashMap<>(); static byte[] archiveText(String p){calls++;return tables.getOrDefault(p,table);}',
           'NearbyProtocol':'static final int MAX_MAP=64*1024*1024;',
           'NativeMapArchive':'static void inspect(java.io.File f,long max){throw new AssertionError("unexpected map import");}'}
    for name,body in stubs.items():
        f=out/(name+'.java')
        f.write_text('package org.openbw.androidtest; class '+name+'{'+body+'}')
        files.append(f)
    names='ImportGeneration160 CampaignVoiceIndex207 LaunchTiming205 LocaleAvailability150 GameLocales149 InstalledLanguageKeys149 GameLanguage NativeScenarioText NativeMapInfo MapExpansion116 PortText StockText143 ClassicLayouts140 NativeData ProjectFiles CampaignData CampaignCatalog StoryScript151'.split()
    sources=files+[src/(n+'.java') for n in names]+[root/'tests/LanguageMatrix1913Test.java',root/'tests/ClassicLocaleCache205Test.java',root/'tests/LanguageStartup206Test.java',root/'tests/CampaignVoice207Test.java']
    java=Path(os.environ['JAVA_HOME'])/'bin' if 'JAVA_HOME' in os.environ else Path('')
    subprocess.run([str(java/'javac'),'--release','8','-encoding','UTF-8','-cp',str(args.json_jar),'-d',str(out),*map(str,sources)],check=True)
    run=subprocess.run([str(java/'java'),'-cp',os.pathsep.join(map(str,[out,args.json_jar])),'org.openbw.androidtest.LanguageMatrix1913Test',str(out)],check=True,text=True,stdout=subprocess.PIPE)
    for phase in ('prime','restart'):
        subprocess.run([str(java/'java'),'-cp',os.pathsep.join(map(str,[out,args.json_jar])),
                        'org.openbw.androidtest.ClassicLocaleCache205Test',str(out),phase],check=True)
    subprocess.run([str(java/'java'),'-cp',os.pathsep.join(map(str,[out,args.json_jar])),
                    'org.openbw.androidtest.LanguageStartup206Test',str(out/'startup'),
                    str(root/'tests/fixtures/content128/StarDroid-Terran01.zip')],check=True)
    for phase in ('first','restart'):
        subprocess.run([str(java/'java'),'-Xmx512m','-cp',os.pathsep.join(map(str,[out,args.json_jar])),
                        'org.openbw.androidtest.CampaignVoice207Test',str(out/'voice207'),phase],check=True)
    receipt=json.loads(run.stdout)
    receipt.update({'build':207,'campaignVoiceIndexChecks':True,'classicCacheChecks':True,'startupDiagnosticsChecks':True,
                    'scope':'Host JVM using production locale and startup reporting code, synthetic localized assets, and clock, logging and MPQ text adapters.'})
    print(json.dumps(receipt))
    if args.report:args.report.write_text(json.dumps(receipt,indent=2)+'\n')
