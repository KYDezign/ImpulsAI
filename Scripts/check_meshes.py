"""Run in Blender with the target .blend opened and StreamXR Bridge installed."""
import sys, json, os
from pathlib import Path
root=Path(__file__).resolve().parents[1]
if os.getenv('STREAMXR_BLENDER_PLUGIN'):
    sys.path.insert(0,os.environ['STREAMXR_BLENDER_PLUGIN'])
    import streamxr_blender as bridge
else:
    import streamxr_bridge as bridge
rows=bridge.TOOLS['blender_stats']({'topology':True})['topology']
models=json.loads((root/'Art/Blender/MNPZ/Detailed/manifest.json').read_text())
baseline={v['mesh']: v['inheritedNonManifold'] for v in models.values()}
assert len(baseline)==27 and set(rows)==set(baseline),set(rows)^set(baseline)
(root/'Saved').mkdir(exist_ok=True)
(root/'Saved/mesh-check.json').write_text(json.dumps(rows,indent=2))
print('STREAMXR_TOPOLOGY',len(rows),{k:sum(row[k] for row in rows.values()) for k in next(iter(rows.values()))})
for name,row in rows.items():
    assert row['nonManifold']<=baseline[name] and not row['invalidCoordinates'] and not row['nonUniform'],(name,row)
