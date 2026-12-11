"""Space vehicles on their own imported routes, accounting for all other routes."""
import json,math,itertools
from pathlib import Path

def layout(root):
    data=json.loads((root/'Content/ImpulsAI/Traffic/routes.json').read_text())
    routes=data['routes']
    fleet=data['fleet']
    obstacles=data['obstacles']
    occupied=[]
    result={}
    for name,car in sorted(fleet.items()):
        route=car['route']
        peers=sorted(n for n,c in fleet.items() if c['route']==route)
        points=routes[route]
        segments=[(a,b,math.dist(a,b)) for a,b in zip(points,points[1:]) if math.dist(a,b)>1]
        length=sum(s[2] for s in segments)
        for step in range(512):
            distance=length*((peers.index(name)+.35)/len(peers)+step/512)%length
            left=distance
            for a,b,d in segments:
                if left<=d:break
                left-=d
            x,y,z=[a[i]+(b[i]-a[i])*left/d for i in range(3)]
            if any(math.hypot(x-u,y-v)<2800 for u,v in occupied):continue
            if any(math.hypot(x-u,y-v)<r+1350 for u,v,r in obstacles['circles']):continue
            if any(abs(x-u)<w+1350 and abs(y-v)<h+1350 for u,v,w,h in obstacles['boxes']):continue
            result[name]=(x,y,z,math.degrees(math.atan2(b[1]-a[1],b[0]-a[0])),distance)
            occupied.append((x,y))
            break
        else: raise ValueError(name)
    assert len(result)==38
    return result
if __name__=='__main__':
    positions=layout(Path(__file__).resolve().parents[1])
    print('vehicles',len(positions),'min cm',min(math.dist(a[:2],b[:2]) for a,b in itertools.combinations(positions.values(),2)))
