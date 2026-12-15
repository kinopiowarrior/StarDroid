"""Use the existing batch runner and the expanded PC observer."""
import runpy,sys
from pathlib import Path
here=Path(__file__).resolve().parent
if __name__=='__main__':
    if '--pc' not in sys.argv:
        sys.argv.extend(['--pc',str(here/'pc.py')])
    runpy.run_path(str(here.parent/'compare250/run.py'),run_name='__main__')
