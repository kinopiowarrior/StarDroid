"""Make a standalone viewer from the saved paired measurements."""
from collect import *

labels={
  'plague':('Plague at the edge','Units with Plague','A moving SCV disappears during the cast. At frame 13, four units have Plague on PC. The older build reached only two.'),
  'web':('Disruption Web','Field center','The Ultralisk disappears before the Web appears. The Corsair now centers the field on its last position. Coordinates are map pixels.'),
  'swarm':('Dark Swarm','Field center','The last target position shifts the center of this Swarm by 25 pixels horizontally and 12 vertically. Coordinates are map pixels.'),
  'reaver':('Reaver queue','Queue head','The first Scarab finished. The next item moved to physical slot 1. Both versions kept the same production order.'),
  'carrier':('Carrier queue','Queue head','The first Interceptor finished. Build 250 continued to report slot 0. The cursor also advances when the final item leaves the queue.'),
  'expiry':('Damage after expiry','SCV HP','This test makes a direct damage call while the original sprite still exists. The PC applied 9 damage to a unit with 12 HP. A regular attack follows a different path.'),
  'worker':('Worker path reuse','Stored word','A one-step route kept a value in reused storage. The engine preserves it as a number and checks its range before looking up a region. The worker took the same steps.'),
  'scourge':('Scourge explosion','Primary layer','The main layer ended and its slot was reused for an explosion. A dash means the primary slot was outside the live image list. The front layer is numbered 0.'),
  'effect':('Infested Terran attack','Effect count','When the classic attack animation is missing, the PC also creates a sprite 124 pixels above the unit. This counter follows that sprite type.'),
  'velocity':('Reused projectile','Speed register','A recycled slot keeps its last speed until movement overwrites it. The number is a fixed-point register value. It does not measure distance traveled this tick.'),
  'impact':('Impact on a moving unit','Target position','When the shot enters its impact state, it records the target’s latest position. Coordinates are in map pixels.'),
  'lost':('Target removed','Target position','The target moved again after impact. Clearing the target link records its last position.'),
  'miss':('Missed shot','Target position','A missed shot travels to an offset point. The target record still follows the unit at the state transition.')}
def build(folder,target):
    doc=load(folder/'observations251.json.gz')
    summary=load(folder/'checks251.json')
    old=load(validation/'observations250.json.gz')
    former={q['case']:q for block in [*old['blocks'].values(),old['stress'],doc['prior']] for q in block}
    rows=[]
    for cohort,items in doc['blocks'].items():
        for q in items:
            a=q['audit'];b=former.get(q['case'])
            rows.append([q['suite'].replace('_',' '),q['case'],q['frames'],a['actors'],
                a['effects']['sprites'],a['flights']['records'],None if b is None else flags(b),flags(q)])
    examples=[dict(x,label=labels[x['key']])for x in doc['examples']]
    names=load(validation/'parity249.json')['replays']
    captures={x['id']:x['result']['samples']for x in doc['recordings']}
    replays=[[ref['id'],ref['map'],ref['frames'],ref['total']-ref['frames'],'continued'in ref,
              ref['ref']==r['hashes'],*r['hashes'],captures.get(ref['id']),ref['ref'] if ref['ref']!=r['hashes'] else None] for ref,r in zip(names,doc['replays'],strict=True)]
    content=(here/'viewer.html').read_text()
    values=json.dumps(dict(stats=summary,examples=examples,cases=rows,replays=replays),
                      separators=(',',':'),ensure_ascii=False).replace('<','\\u003c')
    target.write_text(content.replace('@@RESULTS@@',values))
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]))
