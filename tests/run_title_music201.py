#!/usr/bin/env python3
"""Run the startup music path with an original private music ZIP and the normal native mixer."""
import argparse, hashlib, os, shutil, subprocess, tempfile
from pathlib import Path
root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--music-bundle',type=Path,required=True)
parser.add_argument('--menu-sound-archive',type=Path,help='original core MPQ containing the ordinary front-end menu press')
parser.add_argument('--extractor',type=Path,help='prebuilt tests/native_mission_extract.cpp')
parser.add_argument('--json-jar',type=Path,default=root/'build-native/test-deps/json.jar')
a=parser.parse_args()
jdk=Path(os.environ.get('JAVA_HOME',next((root/'.tools').glob('jdk*'),Path('/usr'))))/'bin'
java=root/'app/src/main/java';package=Path('org/openbw/androidtest');tests=root/'tests'
with tempfile.TemporaryDirectory(prefix='stardroid-title-audio-') as private:
 p=Path(private);classes=p/'classes';classes.mkdir();content=p/'game';content.mkdir();(content/'StarDroid-Music.zip').symlink_to(a.music_bundle.resolve());stubs=p/'android/content';stubs.mkdir(parents=True)
 (stubs/'Context.java').write_text('package android.content; public class Context {}')
 (stubs/'SharedPreferences.java').write_text('package android.content; public interface SharedPreferences {boolean getBoolean(String k,boolean d);float getFloat(String k,float d);}')
 fixture=p/'TitleMusic201Test.java';shutil.copy(tests/'TitleMusic201Test.java.in',fixture)
 subprocess.run([jdk/'javac','-encoding','UTF-8','-sourcepath',java,'-cp',a.json_jar,'-d',classes,*stubs.glob('*.java'),fixture,java/package/'LaunchMusic201.java'],check=True)
 extractor=a.extractor.resolve() if a.extractor else p/'extract'
 if not a.extractor:subprocess.run(['c++','-std=c++17','-O1','-I'+str(root/'native-engine'),tests/'native_mission_extract.cpp','-o',extractor],check=True)
 subprocess.run([jdk/'java','-Dqa.dir='+str(p),'-Dmpq.extract='+str(extractor),'-cp',str(classes)+os.pathsep+str(a.json_jar),'org.openbw.androidtest.TitleMusic201Test',content],check=True)
 print('Decoded title SHA-256',hashlib.sha256((p/'title.wav').read_bytes()).hexdigest(),flush=True)
 binary=p/'mixer';subprocess.run(['c++','-O1','-std=c++17',tests/'native_title_music201.cpp','-o',binary],check=True)
 args=[binary,p/'title.wav']
 if a.menu_sound_archive:
  press=p/'press.wav'
  subprocess.run([extractor,a.menu_sound_archive,'sound/glue/mousedown2.wav',press],check=True)
  print('Decoded menu press SHA-256',hashlib.sha256(press.read_bytes()).hexdigest(),flush=True)
  args.append(press)
 subprocess.run(args,check=True)
