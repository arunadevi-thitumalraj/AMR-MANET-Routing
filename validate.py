"""Independent epigraph MILP for small exported scenario tables."""
from scipy.optimize import milp,Bounds,LinearConstraint
import numpy as np
import csv
with open('cases.txt') as f,open('checks.csv','w') as out:
    w=csv.writer(out)
    w.writerow(['seed','enumeration','milp','abs_error','cap0','cap1','cap2','cap3','cap4'])
    for seed in range(1,31):
        val,L,B=map(float,next(f).split())
        L,B=int(L),int(B)
        paths=[list(map(int,next(f).split())) for _ in range(L)]
        a=np.array([list(map(float,next(f).split())) for _ in range(10)])
        fail=a[:,1+B::2].astype(int)
        cost=a[:,2+B::2]-a[:,0,None]
        def block(g):
            # one binary root variable per (path,budget) and one binary per group action
            root=[]; groups=[]; cols=[];ks=[]
            for i,p in enumerate(paths):
                for k in range(5):
                    r=len(cols);root.append(r);cols.append(np.full(len(g),k*.045));ks.append(k)
                    for e in np.unique(fail[g,i]):
                        members=(fail[g,i]==e)
                        actions=[]
                        for j,q in enumerate(paths):
                            changes=len(set(q)-set(p))
                            if i!=j:
                                if e<0 or changes>k:continue
                                h=p.index(e)
                                if p[:h]!=q[:h] or q[h]==e:continue
                            actions.append(len(cols))
                            cols.append(members*(cost[g,j]+.12*changes))
                            ks.append(0)
                        groups.append((r,actions))
            size=len(cols)+1
            H=np.zeros((1+len(groups),size));H[0,root]=1
            for h,(r,acts) in enumerate(groups,1):
                H[h,r]=-1;H[h,acts]=1
            rhs=np.eye(1,len(H))[0]
            G=np.column_stack([np.array(cols).T,-np.ones(len(g))])
            c=np.zeros(size);c[-1]=1
            def opt(k):
                ub=np.r_[(np.array(ks)<=k)*1.,np.inf]
                res=milp(c,integrality=1-c,bounds=Bounds(0,ub),constraints=[LinearConstraint(H,rhs,rhs),LinearConstraint(G,-np.inf,0)],options={'mip_rel_gap':0})
                assert res.success
                return res.fun
            return np.array([opt(k) for k in range(5)])
        scores=[]
        for b in range(B):
            bits=a[:,1+b]
            if b and len(set(bits))<2:continue
            scores.append(.09*(b>0)+np.max([block(np.flatnonzero(bits==v)) for v in set(bits)],axis=0))
        caps=np.min(scores,axis=0)
        w.writerow([seed,val,caps[-1],abs(val-caps[-1]),*caps])
        assert np.max(np.diff(caps))<1e-5 and abs(val-caps[-1])<1e-5
