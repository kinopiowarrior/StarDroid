"""Run the actual release metadata, network response, staging, and identity verification code."""
from pathlib import Path
import argparse,json,os,subprocess,tempfile
ROOT=Path(__file__).resolve().parents[1]
def main():
 p=argparse.ArgumentParser(description=__doc__)
 p.add_argument('--android-jar',type=Path,default=ROOT/'.tools/android-35/android.jar')
 p.add_argument('--json-jar',type=Path,default=ROOT/'build-native/json-20240303.jar')
 p.add_argument('--receipt',type=Path)
 p.add_argument('--apk',type=Path,help='Optional real signed 1.9.17 candidate')
 p.add_argument('--previous',type=Path,help='Previous signed 1.9.16 release (used with --apk)')
 a=p.parse_args()
 if bool(a.apk)!=bool(a.previous):p.error("Supply --apk and --previous together")
 jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
 tools=lambda name:str(jdk/name) if (jdk/name).is_file() else name
 cp=os.pathsep.join(map(str,[a.json_jar.resolve(),a.android_jar.resolve()]))
 with tempfile.TemporaryDirectory() as tmp:
  d=Path(tmp)
  names=['ReleaseUpdates198','UpdateInstaller198']
  src=ROOT/'app/src/main/java/org/openbw/androidtest'
  subprocess.run([tools('javac'),'--release','8','-encoding','UTF-8','-cp',cp,'-d',d,
      *[src/(n+'.java') for n in names],ROOT/'tests/ReleaseUpdates198Test.java'],check=True)
  actual=[];inputs=[]
  if a.apk:
   from run_install_smoke198 import package_info
   old=package_info(a.previous,'1.9.16',197,ROOT/'.tools')
   new=package_info(a.apk,'1.9.17',198,ROOT/'.tools')
   actual=[old,new]
   inputs=[a.apk.resolve(),new['apkSha256'],old['package'],new['package'],'1.9.17',new['version'],
           str(old['versionCode']),str(new['versionCode']),old['signerSha256'],new['signerSha256'],old['version']]
  output=subprocess.check_output([tools('java'),'-cp',str(d)+os.pathsep+cp,'org.openbw.androidtest.ReleaseUpdates198Test',d,*inputs],text=True).strip()
  result={'build':198,'version':'1.9.17','items':[61,90],'passed':True,'cases':output,
          'scope':'Host JVM with bounded release fixtures, injected HTTP responses and production metadata, staging and package identity functions. Android PackageInstaller UI requires a device.',
          'feed':'https://api.github.com/repos/kinopiowarrior/StarDroid/releases/latest',
          'references':['https://docs.github.com/en/rest/releases/releases#get-the-latest-release','https://docs.github.com/en/rest/releases/assets','https://developer.android.com/reference/android/content/pm/PackageInstaller.Session','https://developer.android.com/reference/android/content/pm/PackageManager']}
  if actual:result['sealedArtifactStagingAndIdentity']={'passed':True,'artifacts':actual}
  print(output)
  if a.receipt:a.receipt.write_text(json.dumps(result,indent=2)+'\n')
if __name__=='__main__':main()
