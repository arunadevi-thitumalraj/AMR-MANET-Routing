"""Route-level comparators, not implementations of the named published protocols."""
from mobility import generate
import networkx as nx
import numpy as np
from scipy.spatial.distance import cdist

def geographic(x):
    d=cdist(x,x)
    p=[0]
    entry=np.inf
    seen=set()
    while p[-1]!=49 and len(p)<100:
        a=p[-1]
        nb=np.where((d[a]>0)&(d[a]<=245))[0]
        if not len(nb):return []
        b=nb[d[nb,49].argmin()]
        if d[a,49]<entry and d[b,49]<d[a,49]:
            entry=np.inf
        else:
            start=d[a,49]<entry
            if start:entry=d[a,49]
            # Gabriel planarization and right-hand face walk
            cand=[j for j in nb if np.all(d[a]**2+d[j]**2>=d[a,j]**2-1e-7)]
            if not cand:return []
            def angle(j):return np.arctan2(*(x[j]-x[a])[::-1])
            base=angle(49 if start else p[-2])
            b=min(cand,key=lambda j:(angle(j)-base)%(2*np.pi) or 2*np.pi)
        if (a,b) in seen:return []
        seen.add((a,b))
        if b in p:return []
        p.append(b)
    return p if p[-1]==49 else []

def routes(x,y,prev,age):
    d=cdist(x,x)
    g=nx.from_numpy_array((d>0)&(d<=245))
    try:
        p=nx.shortest_path(g,0,49)
    except nx.NetworkXNoPath:p=[]
    a=p
    if p and np.linalg.norm(y[0]-y[p[1]])>245:
        g.remove_edges_from(zip(p,p[1:]))
        try:a=nx.shortest_path(g,0,49)
        except nx.NetworkXNoPath:a=[]
    pred=x+(x-prev)*age/5
    risk=cdist(pred,pred)
    h=nx.from_numpy_array((d>0)&(d<=245)&(risk<=245))
    try:q=nx.shortest_path(h,0,49)
    except nx.NetworkXNoPath:q=p
    return a,geographic(x),geographic(pred),q
for s in range(1,31):
    z=generate(s,0)[0]
    with open(f'geo/{s}','w') as f:
        for t in range(10):
            j=t-int(t%3==1)
            np.savetxt(f,z[t+1],fmt='%.9f')
            for p in routes(z[j],z[t+1],z[max(0,j-1)],5*(t+1-j)):
                print(len(p),*p,file=f)
        for t in range(10,100):
            np.savetxt(f,z[t+1],fmt='%.9f')
            print('0 0 0 0',file=f)
