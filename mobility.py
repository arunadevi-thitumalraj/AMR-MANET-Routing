import numpy as np
from pathlib import Path
sizes=[50,100,150,200,300,400,500]
def generate(s,c):
    n=sizes[c%7]
    v=[10,1,5,20,30,40][c%6]
    mode=['RWP','GM','RPGM'][(c//7+c)%3]
    rng=np.random.default_rng([s,c,4141])
    p=rng.uniform(0,1000,(n,2))
    targets=p.copy()
    vel=rng.normal(size=p.shape)
    def redirect(ids):
        targets[ids]=rng.uniform(0,1000,(ids.sum(),2))
        diff=targets[ids]-p[ids]
        vel[ids]=diff/np.linalg.norm(diff,axis=1)[:,None]*v
    redirect(np.ones(n,bool))
    if mode=='RPGM':
        p=np.clip(np.repeat(p[::5],5,axis=0)+rng.normal(0,55,p.shape),0,1000)
    out=[p.copy()]
    for i in range(500):
        if mode=='RWP':
            redirect(np.linalg.norm(p-targets,axis=1)<v)
        elif mode=='GM':
            vel=.85*vel+np.sqrt(1-.85**2)*rng.normal(0,v/np.sqrt(2),p.shape)
        else:
            if i%20==0:
                angle=rng.uniform(0,2*np.pi,n//5)
                group=np.repeat(np.stack([np.cos(angle),np.sin(angle)],axis=1),5,axis=0)
            vel=v*(group+rng.normal(0,.12,p.shape))
        p+=vel
        vel[(p<0)|(p>1000)]*=-1
        p=1000-abs(p%2000-1000)
        if i%5==4:out.append(p.copy())
    return np.array(out),mode,v
if __name__=='__main__':
    for s in range(1,31):
        a,_,_=generate(s,0)
        with open(f'trace/{s}','w') as f:
            for row in a[1:]:
                np.savetxt(f,row,fmt='%.9f')
                print('0 0 0 0 0',file=f)
