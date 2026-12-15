#!/usr/bin/env python3
"""Rebuild only replay after the bounded-MTXM retained-test correction.

This is deliberately narrow: every recorded source and binary must still match
except tests/native_replay81.cpp, and only ums_replay95 may depend on that file.
The full retained runtime suite must then run with its existing strict guards.
"""
from pathlib import Path
import argparse
import ast
import datetime
import hashlib
import json
import os
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
CHANGED = 'tests/native_replay81.cpp'
TARGET = 'ums_replay95'


def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def source_snapshot():
    runner = ROOT/'tests/run_retained_regressions98.py'
    tree = ast.parse(runner.read_text())
    definitions = [node for node in tree.body
                   if isinstance(node, ast.FunctionDef) and node.name in ('sha', 'sources')]
    scope = dict(root=ROOT, stage=ROOT/'native-engine', Path=Path, os=os, re=re, hashlib=hashlib,
                 __file__=str(runner))
    exec(compile(ast.Module(body=definitions, type_ignores=[]), str(runner), 'exec'), scope)
    return scope['sources']()


def dependencies(source):
    pending = [source, ROOT/'native/generated/wasm_backend.cpp']
    seen = set()
    while pending:
        path = pending.pop().resolve()
        if path in seen:
            continue
        seen.add(path)
        for include in re.findall(r'^\s*#\s*include\s*"([^"]+)"', path.read_text(errors='replace'), re.M):
            for directory in (path.parent, ROOT/'native-engine', ROOT/'native-engine/ui', ROOT/'native-engine/web'):
                candidate = (directory/include).resolve()
                if candidate.is_file():
                    pending.append(candidate)
                    break
    return {path.relative_to(ROOT).as_posix() for path in seen}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--output', required=True, type=Path,
                        help='Existing retained98 binary directory with binary-inputs98.json')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/ums-retained-rebuild98.json')
    args = parser.parse_args()
    out = args.output.resolve()
    receipt_path = out/'binary-inputs98.json'
    old_bytes = receipt_path.read_bytes()
    old = json.loads(old_bytes)
    current = source_snapshot()
    delta = {name for name in set(old['sourceSha256']) | set(current)
             if old['sourceSha256'].get(name) != current.get(name)}
    if delta != {CHANGED}:
        raise RuntimeError(f'Rebuild requires exactly the retained replay test correction; changed: {sorted(delta)}')
    if any(sha(out/name) != digest for name, digest in old['binarySha256'].items()):
        raise RuntimeError('A recorded binary changed; full fresh build required')
    source_for = {name: ROOT/'tests'/('native_'+name+'.cpp') for name in old['binarySha256']}
    source_for['extract'] = ROOT/'tests/extract_interface46.cpp'
    closures = {name: dependencies(path) for name, path in source_for.items()}
    affected = sorted(name for name, closure in closures.items() if CHANGED in closure)
    if affected != [TARGET]:
        raise RuntimeError(f'Unexpected dependency reachability: {affected}')
    # Preserve the exact former receipt; reused binaries keep their original
    # build provenance, supplemented by an explicit unchanged-dependency proof.
    prior = out/'binary-inputs98-before-replay-test.json'
    prior.write_bytes(old_bytes)
    commands = []

    def run(name, command):
        command = list(map(str, command))
        log = out/(name+'.log')
        with log.open('w') as stream:
            result = subprocess.run(command, cwd=ROOT, stdout=stream, stderr=subprocess.STDOUT)
        commands.append(dict(name=name, command=command, exitCode=result.returncode,
                             log=str(log), logSha256=sha(log)))
        if result.returncode:
            raise RuntimeError(log.read_text()[-8000:])

    stage = ROOT/'native-engine'
    run('rebuild-replay-smacker', ['gcc', '-O2', '-c', ROOT/'vendor/libsmacker/smacker.c', '-o', out/'smacker-replay98.o'])
    run('rebuild-ums_replay95', [os.environ.get('CXX', 'g++'), '-std=c++17', '-O1', '-g1', '-rdynamic', '-pthread',
        '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
        *['-I'+str(stage/part) for part in ('', 'ui', 'web')], source_for[TARGET],
        ROOT/'native/generated/wasm_backend.cpp', out/'smacker-replay98.o', '-o', out/TARGET])
    if source_snapshot() != current:
        raise RuntimeError('Source changed during targeted rebuild; full fresh build required')
    reused = {name: digest for name, digest in old['binarySha256'].items() if name != TARGET}
    if any(sha(out/name) != digest for name, digest in reused.items()):
        raise RuntimeError('Reused binary changed during targeted rebuild')
    evidence = dict(build=98, passed=True, createdUtc=datetime.datetime.now(datetime.timezone.utc).isoformat(),
        sourceSha256=current, sourcesUnchangedDuringRun=True,
        helperSha256=sha(__file__), priorReceipt=str(prior), priorReceiptSha256=sha(prior),
        changedSources={CHANGED: dict(before=old['sourceSha256'][CHANGED], after=current[CHANGED])},
        affectedTranslationUnits={TARGET: str(source_for[TARGET].relative_to(ROOT))},
        dependencyClosure={name: sorted(closure) for name, closure in closures.items()},
        reusedBinarySha256=reused, rebuiltBinarySha256={TARGET: sha(out/TARGET)}, commands=commands,
        scope='Test-only correction for valid short MTXM overlays. No production source changed. Runtime validation must follow separately.')
    args.report.parent.mkdir(parents=True, exist_ok=True)
    args.report.write_text(json.dumps(evidence, indent=2)+'\n')
    updated = dict(old)
    updated['sourceSha256'] = current
    updated['binarySha256'] = {name: sha(out/name) for name in old['binarySha256']}
    updated['targetedRebuild98'] = dict(receipt=str(args.report.resolve()), receiptSha256=sha(args.report),
                                      priorReceiptSha256=sha(prior), helperSha256=sha(__file__))
    receipt_path.write_text(json.dumps(updated, indent=2)+'\n')
    print(json.dumps(dict(passed=True, affected=affected, reusedBinaries=len(reused), report=str(args.report))))


if __name__ == '__main__':
    main()
