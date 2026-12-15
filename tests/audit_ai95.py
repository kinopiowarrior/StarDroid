#!/usr/bin/env python3
"""Conservative reachable-opcode audit of original caller-owned AI scripts.
Shapes from PyMS AIBIN.py bfc5d3aad0b5614a5aff72c223f8efa00afddfa4.
Follow all branch outcomes, calls, spawned threads and expansion blocks.
This proves opcode coverage/decoding, not retail AI behavior or progression.
"""
from pathlib import Path
import argparse,hashlib,json,re,struct
SHAPES = ['A', '2A', '2', '', '', '1A', '121', '121', '21', '12', '12', '', '12', '', '', '', '', '', '', '12', '12', '12', '12', '12', '12', '12', '12', '', '', '', '', '1', '', '', '1', '', '', '', '', 'AS', '', '', '', '', '', '1', '2', '', '1A', '1A', '', '', '', '', '', '2', '', 'AAA', '1A', '1', 'A', '21', '12', '2', 'A', '', 'A', '1', 'A', '12', '12', '', 'A', '1A', '2', '12', '12', '', '12', '1', '', '', '', '112', '22A', '', '', '1', '1', '', '', '', '', '2A', '22A', '11A', '12', '', '', '', '', '', '', '', '', '4', '2A', '', '222', '22', '', '1A', '1A', '']
NAMES = ['goto', 'notowns_jump', 'wait', 'start_town', 'start_areatown', 'expand', 'build', 'upgrade', 'tech', 'wait_build', 'wait_buildstart', 'attack_clear', 'attack_add', 'attack_prepare', 'attack_do', 'wait_secure', 'capt_expand', 'build_bunkers', 'wait_bunkers', 'defensebuild_gg', 'defensebuild_ag', 'defensebuild_ga', 'defensebuild_aa', 'defenseuse_gg', 'defenseuse_ag', 'defenseuse_ga', 'defenseuse_aa', 'defenseclear_gg', 'defenseclear_ag', 'defenseclear_ga', 'defenseclear_aa', 'send_suicide', 'player_enemy', 'player_ally', 'default_min', 'defaultbuild_off', 'stop', 'switch_rescue', 'move_dt', 'debug', 'fatal_error', 'enter_bunker', 'value_area', 'transports_off', 'check_transports', 'nuke_rate', 'max_force', 'clear_combatdata', 'random_jump', 'time_jump', 'farms_notiming', 'farms_timing', 'build_turrets', 'wait_turrets', 'default_build', 'harass_factor', 'start_campaign', 'race_jump', 'region_size', 'get_oldpeons', 'groundmap_jump', 'place_guard', 'wait_force', 'guard_resources', 'call', 'return', 'eval_harass', 'creep', 'panic', 'player_need', 'do_morph', 'wait_upgrades', 'multirun', 'rush', 'scout_with', 'define_max', 'train', 'target_expansion', 'wait_train', 'set_attacks', 'set_gencmd', 'make_patrol', 'give_money', 'prep_down', 'resources_jump', 'enter_transport', 'exit_transport', 'sharedvision_on', 'sharedvision_off', 'nuke_location', 'harass_location', 'implode', 'guard_all', 'enemyowns_jump', 'enemyresources_jump', 'if_dif', 'easy_attack', 'kill_thread', 'killable', 'wait_finishattack', 'quick_attack', 'junkyard_dog', 'fake_nuke', 'disruption_web', 'recall_location', 'set_randomseed', 'if_owned', 'create_nuke', 'create_unit', 'nuke_pos', 'help_iftrouble', 'allies_watch', 'try_townpoint', 'if_towns']

def audit(script_dir,engine):
    dispatch=(engine/'web/campaign_ai.h').read_text().split('void ai_run(',1)[1].split('bool ai_idle(',1)[0]
    supported={int(x)for x in re.findall(r'case (\d+):',dispatch)}
    # Observed in decoded G4 action slots, plus paired ExTr and ZSUP coverage.
    wanted={'PSUP','TSUP','T12N','ZSUP','ZSUx','TSUx','PSUx','EnTr','ExTr','EnBk','VluA','HaHe','NuHe','ReHe','+Vi0','+Vi1','+Vi2','+Vi6','+Vi7'};results=[]
    for file,stride in [('aiscript.bin',16),('bwscript.bin',8)]:
        b=(script_dir/file).read_bytes();end=struct.unpack_from('<I',b)[0]
        for i in range(end,len(b)-stride+1,stride):
            name=b[i:i+4].decode('latin1');entry=struct.unpack_from('<I',b,i+4)[0]
            if name not in wanted or not entry:continue
            seen={};todo=[entry];errors=[]
            while todo:
                at=todo.pop()
                if at in seen:continue
                if not 4<=at<end:errors.append(['invalid address',at]);continue
                op=b[at];pc=at+1
                if op>=len(SHAPES):errors.append(['invalid opcode',at,op]);continue
                targets=[]
                try:
                    for shape in SHAPES[op]:
                        n=b.index(0,pc,end)-pc+1 if shape=='S' else 2 if shape=='A' else int(shape)
                        if pc+n>end:raise ValueError('argument exceeds script data')
                        if shape=='A':targets.append(int.from_bytes(b[pc:pc+n],'little'))
                        pc+=n
                except (ValueError,IndexError)as e:errors.append([str(e),at,op]);continue
                seen[at]=op;todo.extend(targets)
                if op not in (0,36,37,40,57,65,97):todo.append(pc)
            ops=sorted(set(seen.values()));missing=[{'opcode':op,'name':NAMES[op]}for op in ops if op not in supported]
            results.append(dict(script=name,file=file,sha256=hashlib.sha256(b).hexdigest(),entry=entry,instructions=len(seen),opcodes=ops,missing=missing,errors=errors,passed=not missing and not errors))
    found={r['script']for r in results}
    return dict(passed=found==wanted and all(r['passed']for r in results),missingScripts=sorted(wanted-found),scripts=results)
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('scripts',type=Path);p.add_argument('--engine',type=Path,default=Path(__file__).resolve().parents[1]/'native-engine');a=p.parse_args();r=audit(a.scripts,a.engine);print(json.dumps(r,indent=2));raise SystemExit(0 if r['passed']else 1)
