#!/usr/bin/env python3
"""Data-free real-engine ability/hero validation and fade-transition regression."""
from pathlib import Path
import subprocess, os, json, hashlib
ROOT=Path(__file__).resolve().parents[1]
OUT=ROOT/'build-native/abilities151';OUT.mkdir(parents=True,exist_ok=True)
source=(ROOT/'native-engine/web/sandbox.h').read_text()
def function(signature):
 start=source.index(signature);opening=source.index('{',start);depth=1;end=opening+1
 while depth:
  depth += (source[end]=='{')-(source[end]=='}');end+=1
 return source[start:end]+'\n'
# Exercise the production body, with real state_functions tech/type/energy predicates.
(OUT/'production151.inc').write_text('struct spell_t { UnitTypes caster; TechTypes tech; Orders order; bool targ_unit; const char* label; char key; };\n'+function('static const spell_t* spells(')+function('bool selected_command_has_energy125('))
assert "if (unit_cloak_active151(u)) card.push_back({'c', \"Decloak\"" in source
assert 'if (energy_shortage) raise_error(E_ENERGY, energy_source);' in source
cmd=[os.environ.get('CXX','g++'),'-std=c++17','-O0','-g0','-pthread','-I'+str(ROOT/'native-engine'),'-I'+str(OUT),str(ROOT/'tests/native_abilities151.cpp'),'-o',str(OUT/'abilities151')]
subprocess.run(cmd,cwd=ROOT,check=True)
r=subprocess.run([str(OUT/'abilities151')],cwd=ROOT,capture_output=True,text=True)
if r.returncode: print(r.stdout+r.stderr);r.check_returncode()
print(r.stdout,end='')
report={'passed':True,'scope':'Data-free native action/tech validation with production UI preflight; 8 cloaking types, duplicate packets, fade-in/fade-out and exact-energy recasts, 25 stock targeted abilities, mixed groups, hero innate abilities and batteries. Synthetic tech costs; no MPQ/gameplay/device run.','results':r.stdout.splitlines(),'sourceSha256':{p:hashlib.sha256((ROOT/p).read_bytes()).hexdigest() for p in ['patches/native-abilities151.patch','tests/native_abilities151.cpp','tests/run_abilities151.py','native-engine/actions.h','native-engine/bwgame.h','native-engine/web/sandbox.h']}}
(ROOT/'validation/abilities151.json').write_text(json.dumps(report,indent=2)+'\n')
