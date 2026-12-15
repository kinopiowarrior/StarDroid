#!/usr/bin/env python3
"""Exercise menu axes and attachment over both transitions using the installed BIN controls."""
import argparse
import shutil
import tempfile
from pathlib import Path

from run_menu199 import ROOT, TEST, WEB, compiler, fixture, java_tools, native, run


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--data', required=True, type=Path, help='Directory of installed core MPQs')
    args = p.parse_args()
    with tempfile.TemporaryDirectory() as tmp:
        directory = Path(tmp)
        tsv, _, _ = fixture(directory, None)
        run(['node', TEST/'browser.cjs', ROOT/WEB, tsv, 'bottom203'])
        classes = directory / 'classes'
        native(classes, ROOT, tsv)
        javac, java = java_tools()
        harness = directory / 'BottomMotion203.java'
        shutil.copy(TEST / 'BottomMotion203.java.in', harness)
        run([javac, '--release', '8', '-cp', classes, '-d', classes, harness])
        extract = directory / 'extract'
        run([*compiler(), '-std=c++17', '-O1', '-w', '-I'+str(ROOT/'native-engine'),
             ROOT/'tests/extract_interface46.cpp', '-o', extract])
        for name in ('glulogin','glucustm','gluconn','glujoin','glurdyt','glurdyp','glurdyz','glucmpgn','gluexpcmpgn','gluchat'):
            for archive in ('patch_rt.mpq', 'BrooDat.mpq', 'StarDat.mpq'):
                try:
                    run([extract,args.data/archive,'rez\\'+name+'.bin', directory/(name+'.bin')])
                    break
                except RuntimeError:
                    continue
            else:
                raise RuntimeError('No installed BIN for '+name)
        print(run([java,'-cp',classes,'org.openbw.androidtest.BottomMotion203',directory]).decode().strip())

if __name__ == '__main__':
    main()
