"""Exercise the actual frontend event handlers using synthetic assets, UI geometry and a monotonic clock."""
import argparse
from pathlib import Path
import subprocess
import tempfile

root=Path(__file__).resolve().parents[1]
src=root/'app/src/main/java/org/openbw/androidtest'
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--java-home',type=Path)
args=parser.parse_args()
surface=(src/'NativeSurface.java').read_text()

def method(signature):
    pos=surface.index('  private void '+signature+'(')
    return surface[pos:surface.index('\n  }',pos)+4]

with tempfile.TemporaryDirectory() as tmp:
    work=Path(tmp)
    methods='\n'.join(method(s) for s in ('stopMenuCues225','startScoreCount','tickScoreCount','selectResultsTab','sfx','updateHover'))
    harness=(root/'tests/menu_feedback224.java.in').read_text().replace('/*ACTUAL HANDLERS*/',methods)
    java=work/'MenuFeedbackTest.java'
    java.write_text(harness)
    clock=work/'SystemClock.java'
    clock.write_text('package android.os; public class SystemClock { public static long now; public static long uptimeMillis(){return now;} }')
    subprocess.run([args.java_home/'bin/javac' if args.java_home else 'javac','-d',work,src/'ResultTally224.java',java,clock],check=True)
    subprocess.run([args.java_home/'bin/java' if args.java_home else 'java','-cp',work,'org.openbw.androidtest.MenuFeedbackTest'],check=True)
