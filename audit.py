"""Post-run evaluation only. Ground truth never enters the on-air protocol."""
from pathlib import Path
import pandas as pd
import numpy as np
from scipy.spatial.distance import cdist
from scipy.sparse.csgraph import dijkstra
import sys
def audit(count):
    rows=[]
    for seed in range(1,count+1):
        trace=Path('vtrace',str(seed)).read_text().splitlines()
        assert len(trace)==5200
        frames=[]
        for j in range(100):
            z=trace[52*j:52*j+52]
            x=np.array([list(map(float,l.split())) for l in z[:50]])
            d=cdist(x,x)
            costs=np.where((d<=245)&(d>0),1+.6*(d/245)**2+.08*(np.arange(50)%5),0)
            opt=min(25.,dijkstra(costs,directed=True,indices=0)[49])
            guide=list(map(int,z[51].split()))[1:]
            frames.append((costs,opt,guide))
        for window,folder in [(50,'as'),(500,'al')]:
            for method in ['GuidedVector','AMR','Pilot','Ack']:
                for protocol in ['UDP','TCP']:
                    base={'AMR':'f'+folder[1],'Ack':'w'+folder,'GuidedVector':'f'+folder[1],'Pilot':folder}[method]
                    if method=='GuidedVector' and not Path(base,f'GuidedVector-{protocol}-{seed}.txt').exists():base=folder
                    label=method
                    lines=Path(base,f'{label}-{protocol}-{seed}.txt').read_text().splitlines()
                    assert len(lines)==window//5
                    for j,line in enumerate(lines):
                        idx,*path=map(int,line.split());assert idx==j
                        costs,opt,guide=frames[j]
                        assert not path or (path[0]==0 and path[-1]==49 and len(set(path))==len(path))
                        links=[costs[i,k] for i,k in zip(path,path[1:])]
                        assert all(x>0 for x in links)
                        cost=min(25.,sum(links)) if path else 25.
                        assert cost>=opt-1e-9
                        rows.append([window,seed,method,protocol,j,len(links),float(bool(path)),int(path==guide),cost,opt,max(0.,cost-opt),' '.join(map(str,path))])
    x=pd.DataFrame(rows,columns='seconds seed method transport epoch hops found matched cost oracle excess path'.split())
    print(x.groupby(['seconds','transport','method'])[['hops','found','matched','excess']].mean())
    if count==30:
        x.to_csv('route_audit.csv',index=False)
if __name__=='__main__':audit(int(sys.argv[1]) if len(sys.argv)>1 else 30)
