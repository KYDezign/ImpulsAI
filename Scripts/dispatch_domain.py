"""One-time adapter. Runtime reads only the versioned local domain snapshot."""
import json, math, sys
from pathlib import Path
root=Path(__file__).resolve().parents[1]
target=root/'Content/ImpulsAI/Dispatch/domain.json'
def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))
def single(tags,prefix):
    values=[t[len(prefix):] for t in tags if t.startswith(prefix)]
    if len(values)>1: raise ValueError(values)
    return values[0] if values else ''
def binding(tags):
    return single(tags,'Impulse.Id.') or 'unit.'+single(tags,'Impulse.Unit.')
def convert(folder,inventory):
    legacy=lambda key:read(folder/(key+'.json'))
    nodes=legacy('cds_levels')['nodes']
    units={v['Name']:v for v in legacy('unit_cards')}
    fleet={v['Name']:v for v in legacy('veh_cards')}
    case=legacy('cds_case')
    functions={'CDS':dict(title='ЦДС',parent=''),'MNPZ':dict(title='МНПЗ',parent='CDS'),
               'FLEET':dict(title='Транспорт',parent='MNPZ')}
    for i in range(7):
        key='MNPZ.P'+str(i)
        functions[key]=dict(title=nodes[key]['title'],parent='MNPZ')
    entities={}
    facts={}
    review=[]
    for label,tags in inventory.items():
        key=binding(tags)
        vehicle='Impulse.Vehicle' in tags
        src=(fleet if vehicle else units).get(key)
        node=nodes.get(key,{})
        title=key
        role=''
        details={}
        if vehicle and src:
            title=key+' · '+src['Kind']
            role='FLEET'
            details={k:src[k] for k in ('Model','Cargo','Trip','Status','Capacity')}
        elif src:
            title=src['Title']
            candidates=[k for k,v in functions.items() if v['title'].split(' (')[0]==src['Group']]
            role=node.get('parent') or (candidates[0] if len(candidates)==1 else '')
            if candidates and role not in candidates:
                review.append([key,'conflictingFunction',role,candidates[0]])
                role=''
            details={'inputs':[v['Name'] for v in src['In']],'outputs':[v['Name'] for v in src['Out']],
                     'equipment':node.get('equipment',[])}
        else:
            review.append([key,'unmatched'])
            title=key.removeprefix('unit.').replace('_','-')+' · без паспорта'
        if key in entities: raise ValueError(key)
        entities[key]=dict(title=title,type='Vehicle' if vehicle else 'Installation',
            location='MNPZ',function=role,editorLabel=label,details=details)
    for k in sorted((set(units)|set(fleet))-set(entities)):
        if k not in entities:review.append([k,'noActor'])
    for key in list(functions)+list(entities)+['MLSP','UMBA','AT']:
        if key in nodes and nodes[key]['strip']:
            facts[key]=[{k:r[k] for k in ('id','title','unit','plan','fact','delta','st')} for r in nodes[key]['strip']]
    chains=[]
    for product in case['products']:
        steps=[]
        for stage in case['stages'][product['key']]:
            ref=stage['camera']['target']
            steps.append(dict(id=stage['id'],title=stage['title'],target=ref if ref in entities else '',
                              messages=[v['text'] for v in stage['msgs']],
                              layer=stage['camera']['level'].removeprefix('L_CDS_')))
        chains.append(dict(id=product['key'],title=product['title'],steps=steps))
    return dict(version=1,source='ImpulsDigitalXR / cds_levels, unit_cards, veh_cards, cds_case',
        period=case['period'],quality='demo',functions=functions,locations={'MNPZ':{'title':'Московский НПЗ'}},
        entities=entities,metrics=facts,chains=chains,review=review)
def validate(d,inventory=None):
    catalog=read(root/'Data/catalog.json')
    assert d['version']==1 and d['quality']=='demo' and d['period']=='2026-10'
    def ancestry(key,parents):
        seen=set()
        while key:
            assert key not in seen and key in parents,key
            seen.add(key)
            key=parents[key]
        return seen
    parents={k:v['parent'] for k,v in d['functions'].items()}
    for k in parents:assert 'CDS' in ancestry(k,parents)
    labels=set()
    for key,e in d['entities'].items():
        assert key and key!='unit.' and key not in d['functions']
        assert e['type'] in catalog['types'] and 'Asset' in ancestry(e['type'],catalog['classes'])
        assert e['location'] in d['locations']
        assert e['function'] in parents or (not e['function'] and any(r[0]==key for r in d['review']))
        assert e['editorLabel'] not in labels
        labels.add(e['editorLabel'])
        if inventory is not None:assert binding(inventory[e['editorLabel']])==key
    if inventory is not None:assert labels==set(inventory)
    for key,rows in d['metrics'].items():
        assert key in parents or key in d['entities'] or key in ('MLSP','UMBA','AT')
        assert len({r['id'] for r in rows})==len(rows)
        for r in rows:
            assert all(isinstance(r.get(k),str) and r[k].strip() for k in ('id','title','unit','delta'))
            assert type(r.get('st')) is int and 0 <= r['st'] <= 4
            assert all(type(r.get(f)) in (int,float) and math.isfinite(r[f]) for f in ('plan','fact'))
    assert len({c['id'] for c in d['chains']})==len(d['chains'])==6
    for c in d['chains']:
        assert len(c['steps'])==11
        for s in c['steps']:
            assert not s['target'] or s['target'] in d['entities']
            assert s['layer'] in ('MLSP','UMBA','MNPZ','Map','Depots','Net','AT'),s['layer']
if __name__=='__main__':
    tags=read(root/'Saved/dispatch-tags.json') if '--scene' in sys.argv else None
    if '--migrate' in sys.argv:
        assert tags
        data=convert(Path(sys.argv[sys.argv.index('--migrate')+1]),tags)
        validate(data,tags)
        target.parent.mkdir(exist_ok=True)
        target.write_text(json.dumps(data,ensure_ascii=False,indent=2)+'\n',encoding='utf8')
    data=read(target)
    validate(data,tags)
    print('DOMAIN',len(data['entities']),len(data['metrics']),data['review'])
