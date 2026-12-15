#!/usr/bin/env python3
"""Compile every application Java source against the pinned Android SDK."""
from pathlib import Path
import hashlib,json,subprocess,shutil
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def main():
 out=ROOT/'build-native/replay-java165';out.mkdir(parents=True, exist_ok=True);classes=out/'classes';shutil.rmtree(classes,ignore_errors=True)
 build=out/'BuildConfig.java';build.write_text('package org.openbw.androidtest; public final class BuildConfig {public static final boolean DEBUG=false;public static final String VERSION_NAME="1.8.23";public static final int VERSION_CODE=165;}')
 files=sorted((ROOT/'app/src/main/java').rglob('*.java'))+[ROOT/'vendor/android-resource-cache/R.java'];tracked=files+[Path(__file__)];before={str(p.relative_to(ROOT)):sha(p)for p in tracked}
 jar=ROOT/'.tools/android-35/android.jar';jdk=ROOT/'.tools/jdk-17.0.21+9/bin'
 run=subprocess.run([str(jdk/'javac'),'-source','8','-target','8','-encoding','UTF-8','-cp',str(jar),'-d',str(classes),*map(str,files),str(build)],capture_output=True,text=True)
 (out/'compile.log').write_text(run.stdout+run.stderr);print(run.stdout+run.stderr,end='');run.check_returncode()
 assert before=={str(p.relative_to(ROOT)):sha(p)for p in tracked},'Sources changed during full Java compile'
 report={'passed':True,'build':165,'sourceSha256':before,'androidJarSha256':sha(jar),'buildConfigSha256':sha(build),'logSha256':sha(out/'compile.log'),'scope':'All application Java sources compile against Android35 SDK with build165 BuildConfig. No physical Android execution.'}
 (ROOT/'validation/java-ui165.json').write_text(json.dumps(report,indent=2)+'\n')
if __name__=='__main__':main()
