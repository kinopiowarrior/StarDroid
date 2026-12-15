"""Run the retail 223 briefing and leaderboard fixtures with a JDK and org.json."""
import argparse
import os
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
tests=root/"tests"
src=root/"app/src/main/java/org/openbw/androidtest"
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument("--java-home", type=Path, required=True)
parser.add_argument("--json-jar", type=Path, required=True)
args=parser.parse_args()
java=args.java_home/"bin/java"
javac=args.java_home/"bin/javac"
compiler=[javac] if javac.exists() else [java,"-m","jdk.compiler/com.sun.tools.javac.Main"]
sources=["NativeCampaign","NativeMapInfo","NativeScenarioText","MapExpansion116","GameLanguage","UmsLeaderboard"]
with tempfile.TemporaryDirectory() as classes:
    subprocess.run([*compiler,"-encoding","UTF-8","-cp",args.json_jar,"-d",classes,
                    *[src/(name+".java") for name in sources], tests/"PausedTransmission219Test.java",
                    tests/"retail_briefing223.java"],check=True)
    subprocess.run([java,"-cp",classes+os.pathsep+str(args.json_jar),
                    "org.openbw.androidtest.retail_briefing223"],check=True)
