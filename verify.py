"""Artifact checks. Pass --causal after compiling planner for the mutation test."""
import pandas as pd
import numpy as np
from pathlib import Path
import subprocess,tempfile,sys,io
from mobility import generate

def causal():
    exe=Path('planner').resolve()
    a,_,_=generate(1,0)
    def run(arr):
        with tempfile.TemporaryDirectory() as tmp:
            out=Path(tmp)/'vtrace'
            out.mkdir()
            buf=io.StringIO()
            print('0 50 10 RWP',file=buf)
            np.savetxt(buf,arr.reshape(-1,2),fmt='%.9f')
            subprocess.run([exe,'1'],cwd=tmp,input=buf.getvalue(),text=True,stdout=subprocess.DEVNULL,check=True)
            return (out/'1').read_text().splitlines()[51::52]
    base=run(a)
    for t in [0,7,38,99]:
        b=a.copy()
        b[t+1:]=1000-b[t+1:]
        assert run(b)[:t+1]==base[:t+1]
    print('PASS guide unchanged through each of four perturbed forecast epochs')
if '--causal' in sys.argv:causal()
if '--only' in sys.argv:sys.exit(0)
g=pd.read_csv('graph.csv')
f=pd.read_csv('forecast.csv')
x=pd.read_csv('exact.csv')
c=pd.read_csv('checks.csv')
m=pd.read_csv('menus.csv')
idx=['seed','config','epoch']
for df,methods in [(g,15),(f,6)]:
    assert len(df)==methods*9000 and not df.duplicated(idx+['method']).any()
    assert (df.groupby(idx).size()==methods).all()
    assert df.loss.min()>=-1e-5 and df.loss.max()<=25.751
    assert df.budget.between(0,4).all()
    assert df['seed'].nunique()==30
joined=g[g.method=='AgeOnly'].merge(f[f.method=='Planner'],on=idx,validate='one_to_one')
assert len(joined)==9000 and (joined.available_x==joined.available_y).all()
keys=['seed','n','S']
ex=x.pivot(index=keys,columns='limit',values='objective')
mm=m.set_index(keys).loc[ex.index]
assert len(mm)==600 and np.allclose(mm.prior,ex[8])
assert (mm.expanded>=ex[0]-1e-5).all() and (mm.expanded<=mm.prior+1e-5).all()
assert len(c)==30 and c.abs_error.max()<1e-5
for file,num,steps in [('short',13,10),('runs',5,100),('vl',3,100),('vs',3,10)]:
    df=pd.read_csv(file+'.csv')
    assert len(df)==60*num and (df.groupby(['method','transport']).seed.nunique()==30).all()
    udp=df[df.transport=='UDP']
    assert udp.bytes.between(0,512*(70 if steps==10 else 960)).all()
    if file in ['vl','vs']:
        act=df[df.method!='ForecastReplay']
        assert act.tx.between(steps,steps*49).all()
        assert (act.payload>=3*act.tx).all()
        assert act.discovered.between(0,steps).all() and (act.preferred<=act.discovered).all()
audit=pd.read_csv('route_audit.csv')
assert len(audit)==26400 and not audit.duplicated(['seed','seconds','transport','method','epoch']).any()
assert (audit.excess>=0).all()
for window,suffix in [(500,'L'),(50,'S')]:
    for label,file in [('AMR','final'+suffix),('Pilot','l'+suffix.lower()+'3'),('Ack','w'+suffix.lower()+'3')]:
        data=pd.read_csv(file+'.csv')
        assert len(data)==60 and not data.duplicated(['seed','transport']).any()
        if label=="Pilot":assert (data.reports+data.acks<=data.tx).all()
        else:assert (data.reports+data.acks==data.tx).all()
        assert data.retries.between(0,window//5).all()
        if label=='AMR':
            assert (data.payload==6*data.tx).all() and not data.acks.any()
        assert data[data.transport=='UDP'].bytes.between(0,512*(960 if window==500 else 70)).all()
        subset=audit[(audit.seconds==window)&(audit.method==label)]
        hits=subset.groupby(['seed','transport']).found.sum()
        assert (data.set_index(['seed','transport']).discovered.sort_index()==hits).all()
print('PASS both windows, path audit, control payload and all exploratory arms')
