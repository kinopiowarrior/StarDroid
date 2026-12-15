#!/usr/bin/env python3
"""Run focused HUD/cursor/menu/placement raster coverage with player-supplied art.

Pass the same required --classic-data, --generation, --java-home, --json-jar,
--extractor and --output options as run_frontend_visual135.py. --reuse-assets
reuses already extracted private fixtures. Host rendering is not a phone test.
"""
from pathlib import Path
import subprocess, sys, tempfile, importlib.util, hashlib, json
ROOT = Path(__file__).resolve().parents[1]
spec=importlib.util.spec_from_file_location('hud_methods',ROOT/'tests/run_lobby_ui94.py')
helper=importlib.util.module_from_spec(spec);spec.loader.exec_module(helper)
surface=ROOT/'app/src/main/java/org/openbw/androidtest/NativeSurface.java'
placement=ROOT/'app/src/main/java/org/openbw/androidtest/PlacementButtons.java'
template=ROOT/'tests/HudPresentation136Harness.java.in'
tracked=[surface,placement,template,Path(__file__),ROOT/'tests/run_lobby_ui94.py']
before={str(p.relative_to(ROOT)):hashlib.sha256(p.read_bytes()).hexdigest() for p in tracked}
methods='\n'.join(helper.method(surface.read_text(),n) for n in ['drawPlacementButtons','placeBuilding'])
buttons=placement.read_text();buttons=buttons[buttons.index('/**'):].replace('final class PlacementButtons','static final class PlacementButtons',1)
body=template.read_text().replace('/* PRODUCTION_PLACEMENT_BUTTONS */',buttons).replace('/* PRODUCTION_PLACEMENT_SURFACE */',methods)
report=ROOT/'validation/hud-presentation136.json'
if '--report' in sys.argv: report=Path(sys.argv[sys.argv.index('--report')+1])
with tempfile.TemporaryDirectory(prefix='stardroid-hud136-') as temp:
    harness=Path(temp)/'HudPresentation136Harness.java.in';harness.write_text(body)
    subprocess.run([sys.executable,str(ROOT/'tests/run_frontend_visual135.py'),
        '--harness',str(harness),'--tested-build','136','--respect-paint-antialias',
        '--report',str(report),*sys.argv[1:]],check=True)
assert before=={name:hashlib.sha256((ROOT/name).read_bytes()).hexdigest()for name in before},'Placement or harness source changed during capture'
data=json.loads(report.read_text());data['sourceSha256'].update(before)
data['generatedHarnessSha256']=hashlib.sha256(body.encode()).hexdigest()
data['limits'].append('Native simulation values and wire decoder boundary are host adapters. Placement button composition uses production drawPlacementButtons and real HUD panel/font rendering; input dispatch is a minimal adapter. An injected oversized button validates clipping and gap clearing. No phone test is claimed.')
report.write_text(json.dumps(data,indent=2)+'\n')
