"""Validate a reopened map using StreamXRBridge. No fallback to direct editor operations."""
import sys, json, math
from collections import Counter
from itertools import combinations
from pathlib import Path
import unreal as ue

project = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir()))
sys.path.insert(0, str(project / 'Plugins/StreamXRBridge/Content/Python'))
from streamxr_unreal import TOOLS
expected = {"AT":2,"Depots":8,"Groups":216,"MLSP":2,"MNPZ":725,"Map":104,
            "Net":110,"Regions":434,"UMBA":3}
TOOLS['ue_level']({'action':'load','path':'/Game/ImpulsAI/CDS/Maps/L_CDS_Main'})
actors = TOOLS['ue_tree']({'geometry':True})['actors']
inventory = {a['label']:a['tags'] for a in actors if 'Impulse.Unit' in a['tags'] or 'Impulse.Vehicle' in a['tags'] if 'CDSGroup_MNPZ' in a['tags']}
assert len(inventory)==65
(project/'Saved/dispatch-tags.json').write_text(json.dumps(inventory,sort_keys=True),encoding='utf8')
groups = Counter(t[9:] for a in actors for t in a['tags'] if t.startswith("CDSGroup_"))
assert groups == expected, groups
assert any(a['label']=='Sun' for a in actors)
assert all(a['label'].isascii() for a in actors)
units, cars = {}, {}
for a in actors:
    tags, label = a['tags'], a['label']
    if 'CDSGroup_MNPZ' not in tags: continue
    if 'Impulse.Unit' in tags:
        assert a['mesh']=='SM_'+label[5:]+'_Refined',label
        assert label not in units
        units[label]=(a['center'], a['extent'])
        assert max(a['scale'])-min(a['scale'])<.001,label
    if 'Impulse.Vehicle' in tags:
        assert any(t.startswith('TrafficStart_') for t in tags)
        cars[label]=a['location']
assert len(units)==27 and len(cars)==38
pairs=[]
for (la,(a,ea)),(lb,(b,eb)) in combinations(units.items(),2):
    if all(abs(a[k]-b[k])<ea[k]+eb[k]-.1 for k in range(3)):
        pairs.append([la,lb])
gap=min(math.dist(a[:2],b[:2]) for a,b in combinations(cars.values(),2))
result = {"actors":len(actors),"groups":dict(groups),"units":len(units),"fleet":len(cars),
          "closestVehicleCentersCm":gap,"overlappingUnitBounds":pairs}
(project/'Saved/cds-loaded.json').write_text(json.dumps(result, indent=2))
ue.log("CDS_REOPENED " + str(result))
assert not pairs and gap>=2700,result
