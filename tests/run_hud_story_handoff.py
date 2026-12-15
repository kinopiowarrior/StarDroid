#!/usr/bin/env python3
"""Exercise resource layout and story frame handoff using deterministic display and codec adapters."""
from pathlib import Path
import os
import subprocess
import tempfile
from run_lobby_ui94 import method

root = Path(__file__).resolve().parents[1]
src = root / 'app/src/main/java/org/openbw/androidtest'
java = Path(os.environ.get('JAVA_HOME', '')) / 'bin/java'
javac = Path(os.environ.get('JAVA_HOME', '')) / 'bin/javac'
with tempfile.TemporaryDirectory() as tmp:
    dest = Path(tmp)
    hud = (src / 'NativeHud.java').read_text().replace('  static int number(', '  public static int number(')
    methods = '\n'.join(method(hud, x) for x in ['drawResources', 'supplyLabel', 'number'])
    story = (src / 'RemasteredStory.java').read_text().replace('import android.graphics.*;', '')
    (dest / 'RemasteredStory.java').write_text(story)
    fixture = (root / 'tests/HudStoryHandoffTest.java.in').read_text().replace('/* RESOURCE_METHODS */', methods)
    (dest / 'HudStoryHandoffTest.java').write_text(fixture)
    subprocess.run([str(javac) if javac.is_file() else 'javac', '--release', '8', '-d', str(dest),
                    str(dest / 'RemasteredStory.java'), str(dest / 'HudStoryHandoffTest.java'),
                    str(src / 'FrontendViewport131.java'), str(src / 'StoryScript151.java'), str(src / 'HudCache165.java')], check=True)
    subprocess.run([str(java) if java.is_file() else 'java', '-cp', str(dest),
                    'org.openbw.androidtest.HudStoryHandoffTest', str(dest)], check=True)
