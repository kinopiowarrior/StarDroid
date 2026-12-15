"""Prepare an isolated desktop diagnostic. Do not replace the standard reference."""
from pathlib import Path
import argparse
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('original',type=Path)
p.add_argument('work',type=Path)
args=p.parse_args()
target=args.work/'ReplayCommandExecutor.java'
if args.original.resolve()==target.resolve():raise SystemExit('Select a separate output folder')
src=args.original.read_text()
for signature,guard in [('void restartGame(@NotNull Game game) {',''),('void pauseOrResume(@NotNull Game game, int slot, boolean pause) {','pause && ')]:
    if src.count(signature)!=1:raise SystemExit('Unexpected desktop revision')
    src=src.replace(signature,signature+'\n        if ('+guard+'game.getCurrentFrame() >= Integer.getInteger("audit.frame", Integer.MAX_VALUE)) return;')
args.work.mkdir(exist_ok=True,parents=True)
target.write_text(src)
