"""Compare independent game and AI hashes after restoring each checkpoint."""
import csv, json, os, subprocess, sys, concurrent.futures
from pathlib import Path
root = Path(__file__).resolve().parents[2]
runner, data, target = [Path(s).resolve() for s in sys.argv[1:]]
missions = json.loads((root/'missions.json').read_bytes())
tests = [(m['code'], 0, level, 226) for m in missions for level in (0,)]
for mission, frame in [(401, 2000), (510, 1850), (505, 140), (501, 210), (8, 900), (8, 155), (8, 280), (401, 203), (401, 258), (401, 302), (510, 64), (509, 72), (306, 3)]:
    for level in (0,):
        tests.append((mission, 0, level, frame))
def check(case):
    code = case[0]
    archive = data / ('StarCraft.mpq' if code < 300 else 'BroodWar.mpq')
    p = subprocess.run([runner, data, archive, *map(str, case), '720'], cwd=root,
                       capture_output=True, text=True)
    if p.returncode or not p.stdout.strip():
        raise RuntimeError(f'{case} failed. {p.stderr[-350:]}')
    values = list(map(int, p.stdout.strip().splitlines()[-1].split()))
    assert values[:4] == list(case) and len(values) == 10 and 0 < values[4] <= 720
    if values[-3:] != [1,-1,-1]:
        print("Discrepancy", values, flush=True)
    return values
columns = 'code style hard checkpoint length phases gathering bytes_equal first_ai_diff first_game_diff'.split()
with concurrent.futures.ThreadPoolExecutor(max_workers=int(os.environ.get('JOBS',3))) as pool:
    rows = list(pool.map(check, tests))
with target.open('w', newline='') as f:
    out = csv.writer(f)
    out.writerow(columns)
    out.writerows(rows)
failures = sum(r[-3:] != [1,-1,-1] for r in rows)
print(len(rows),'restores,',sum(r[4] for r in rows),'frames,',failures,'differences')
if failures:
    sys.exit(1)
