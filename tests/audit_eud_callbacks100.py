#!/usr/bin/env python3
"""Inventory EUD callback identities against the caller-owned exact1.16.1 table."""
import argparse,hashlib,json,re,struct
from pathlib import Path
ROOT=Path(__file__).resolve().parents[1]
REFERENCE_SHA='ad6b58b27b8948845ccfa69bcfcc1b10d6aa7a27a371ee3e61453925288c6a46'
# Numeric callback names from the pinned primary reference in the report.
CALLBACK_NAMES={'0x4deb40': 'Slow Down Replay', '0x4deaf0': 'Speed Up Replay', '0x4deac0': 'PlayorPause Replay', '0x4282d0': 'Always', '0x428e60': 'Can Create UnitorBuilding', '0x428e00': 'Can Build Subunit', '0x428da0': 'Mixed Group MoveorPatrolorHold Position', '0x428d40': 'Mixed Group Stop', '0x428f30': 'Unit Has A Weapon', '0x428ed0': 'Attacking Building', '0x428530': 'Cancel Last', '0x428920': 'Cancel AddOn', '0x428500': 'Larva Exists Upgrading Only', '0x429520': 'Rally Point', '0x429740': 'Rally Point While Upgrading Only', '0x4284e0': 'ConstructionorMutation Underway', '0x428900': 'Upgrade Underway', '0x4288e0': 'Research Underway', '0x4284b0': 'Unit Is Carrying Nothing Gather Probe', '0x428480': 'Unit Is Carrying Something Return Cargo Probe', '0x428ff0': 'Unit Capacity Has Not Been Met', '0x428ea0': 'Carrying Some Units', '0x429500': 'Tech Spell Not Researched', '0x4294e0': 'Spell Researched', '0x429470': 'Has Spidermine and Is Researched', '0x429450': 'Upgrade Not At Max Level', '0x4293e0': 'Can Cloak', '0x429370': 'Can Decloak', '0x4292c0': 'Can Cloak Mixed', '0x429210': 'Can Decloak Mixed', '0x4291c0': 'Tank Is In Tank Mode', '0x429170': 'Tank Is In Siege Mode', '0x428860': 'Tank Is In Tank Mode Move', '0x428810': 'Nuke Available', '0x428440': 'Recharge Shields', '0x428420': 'Building Can Move And Has Lifted Off', '0x4283f0': 'Building Has Lifted Off', '0x4287d0': 'Building Has Landed', '0x4290f0': 'Ability Is Researched', '0x429070': 'Is Using Ability', '0x429720': 'Morph To Lurker', '0x4283c0': 'Not Burrowed MoveorStoporPatrolorHold Position', '0x428fa0': 'Not Burrowed Attack', '0x428780': 'Has No Cargo Gather Drone', '0x428730': 'Has Cargo Return Cargo Drone', '0x428360': 'Burrowed Stop Lurker', '0x428340': 'Has No Exit', '0x428cb0': 'Zerg Basic Buildings', '0x428c30': 'Zerg Advanced Buildings', '0x4286e0': 'Has Interceptors', '0x4286a0': 'Has Scarabs', '0x4296f0': 'Two Units Selected and Not Researched Archon Merge', '0x4296b0': 'Two Units Selected Archon Warp', '0x429680': 'Two Units Selected and Not Researched Dark Archon Meld', '0x429640': 'Two Units Selected Dark Archon Meld', '0x428b80': 'Protoss Basic Buildings', '0x428ad0': 'Protoss Advanced Buildings', '0x428310': 'Is Constructing Halt SCV', '0x428670': 'Move SCV', '0x428640': 'Stop SCV', '0x428610': 'Attack SCV', '0x4285e0': 'Repair SCV', '0x4285a0': 'Gather SCV', '0x428560': 'Return Cargo SCV', '0x428a10': 'Terran Basic Buildings', '0x428990': 'Terran Advanced Buildings', '0x428960': 'Nuke Train', '0x423180': 'Cancel Infestation', '0x4244a0': 'Rally Point', '0x423930': 'Select Larva', '0x4234b0': 'Create Unit', '0x423490': 'Cancel Last', '0x423470': 'Tank Mode', '0x423450': 'Siege Mode', '0x423430': 'Cancel Construction', '0x423410': 'Cancel Morph', '0x424440': 'Move', '0x4233f0': 'Stop', '0x424380': 'Attack', '0x424320': 'Attack Suicide', '0x4242c0': 'Attack Building', '0x424260': 'Move CarrierorReaver', '0x4233d0': 'Stop Carrier', '0x4233b0': 'Stop Reaver', '0x424200': 'Attack Carrier', '0x4241a0': 'Attack Reaver', '0x423390': 'Build Subunit', '0x424140': 'Patrol', '0x423370': 'Hold Position', '0x423350': 'Research Technology', '0x423330': 'Cancel Technology Research', '0x423f70': 'Use Technology', '0x4234d0': 'StimPack', '0x423310': 'Research Upgrade', '0x4232f0': 'Cancel Upgrade Research', '0x4232d0': 'Cancel AddOn', '0x423eb0': 'Create Building Terran', '0x423e90': 'Place COP', '0x423dd0': 'Create Building Protoss', '0x423d10': 'Create AddOn', '0x423c50': 'Create Building Zerg', '0x423c40': 'Place Nydus Canal Exit', '0x423860': 'Building Morph', '0x423c30': 'Land', '0x423bd0': 'Repair', '0x423790': 'Unit Morph', '0x423b70': 'Gather', '0x423760': 'Return Cargo', '0x4232b0': 'Burrow', '0x423290': 'Unburrow', '0x423730': 'Cloak', '0x423270': 'Decloak', '0x423230': 'Lift Off', '0x423b40': 'Load', '0x423b00': 'Unload', '0x423210': 'Archon Warp', '0x4231f0': 'Dark Archon Meld', '0x423aa0': 'Recharge Shields', '0x423a40': 'Nuclear Strike', '0x4231d0': 'Cancel Nuclear Strike', '0x4239e0': 'Heal', '0x4df300': 'Slow Down Replay', '0x4df2c0': 'PlayorPause Replay', '0x4df260': 'Speed Up Replay', '0x429770': 'Cancel', '0x429780': 'Cancel Place Building', '0x459af0': 'Change Displayed Buttons', '0xffff': 'currentSubUnitButtonIcon', '0xff': 'mainOrderIdHolderSubUnit BL'}
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()
def allowlist(path):
 source=path.read_text()
 if 'static bool eud98_button_requirement98' in source:
  req=source.split('static bool eud98_button_requirement98',1)[1].split('static bool eud98_button_action98',1)[0]
  act=source.split('static bool eud98_button_action98',1)[1].split('static bool eud95_button_callbacks95',1)[0]
 else:
  part=source.split('static bool eud95_button_callbacks95',1)[1].split('void eud95_validate_buttons95',1)[0]
  req,act=part.split('switch(b.requirement)',1)[1].split('switch(b.action)',1)
 return [{int(v,16) for v in re.findall(r'case (0x[0-9a-fA-F]+)',part)} for part in (req,act)]

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--reference',type=Path,required=True);p.add_argument('--baseline-header',type=Path);p.add_argument('--output',type=Path,default=ROOT/'validation/eud-callback-inventory100.json');a=p.parse_args()
 raw=a.reference.read_bytes()
 if hashlib.sha256(raw).hexdigest()!=REFERENCE_SHA:raise RuntimeError('Reference is not the verified1.16.1 executable')
 entries=[];sets=[]
 for ident in range(250):
  count,pointer,connected=struct.unpack_from('<III',raw,0x5187e8-0x400000+ident*12)
  if count>64:raise RuntimeError('Unexpected reference count')
  sets.append(dict(id=ident,count=count,pointer=hex(pointer),connected=connected))
  for index in range(count):
   values=struct.unpack_from('<HHIIHHHH',raw,pointer-0x400000+index*20)
   entries.append(dict(set=ident,index=index,address=hex(pointer+index*20),position=values[0],icon=values[1],requirement=values[2],action=values[3],requirementArgument=values[4],actionArgument=values[5]))
 def inventory(header):
  req,act=allowlist(header);allreq={r['requirement'] for r in entries};allact={r['action'] for r in entries}
  unknownreq=[dict(address=hex(v),name=CALLBACK_NAMES.get(hex(v),'Unknown'),sets=sorted({r['set'] for r in entries if r['requirement']==v})) for v in sorted(allreq-req)]
  unknownact=[dict(address=hex(v),name=CALLBACK_NAMES.get(hex(v),'Unknown'),sets=sorted({r['set'] for r in entries if r['action']==v})) for v in sorted(allact-act)]
  return dict(headerSha256=sha(header),recognizedRequirements=len(req),recognizedActions=len(act),unsupportedRequirements=unknownreq,unsupportedActions=unknownact,
   completeNonemptySetsByIdentity=[s['id'] for s in sets if s['count'] and all(r['requirement'] in req and r['action'] in act for r in entries if r['set']==s['id'])])
 header=ROOT/'native-engine/web/eud_buttons95.h'
 report=dict(build=100,referenceSha256=REFERENCE_SHA,stockSets=len(sets),stockRowsIncludingAliases=len(entries),uniqueStockRows=len({r['address'] for r in entries}),current=inventory(header),
   scope='Exact numeric stock callback identity inventory. Argument validity, state-dependent visibility, native effects and original-map gameplay require their separate tests.',
   primaryReferences=['https://github.com/BoomerangAide/GPTP/blob/ce321f0fa83174aee741b91f1b2eaec30300773e/GPTP/hooks/interface/buttonsets.cpp'],sets=sets)
 if a.baseline_header:report['baseline99']=inventory(a.baseline_header)
 a.output.parent.mkdir(parents=True,exist_ok=True);a.output.write_text(json.dumps(report,indent=2)+'\n')
 print(json.dumps({k:report[k] for k in ('stockSets','stockRowsIncludingAliases','uniqueStockRows')}));print('Current recognized identities:',report['current']['recognizedRequirements'],report['current']['recognizedActions'])
if __name__=='__main__':main()
