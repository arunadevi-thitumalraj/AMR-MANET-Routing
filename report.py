import pandas as pd,numpy as np
from scipy.stats import wilcoxon,t,friedmanchisquare
from pathlib import Path
g,e,v,w,z=[pd.read_csv(i+'.csv') for i in ['graph','exact','checks','short','runs']]
g=pd.concat([g,pd.read_csv('forecast.csv')])
menu=pd.read_csv('menus.csv')
ws=pd.read_csv('vs.csv')
zl=pd.read_csv('vl.csv')
def additions(window):
    records=[]
    for label,stem in [('Pilot','l'),('Ack','w'),('AMR','final')]:
        file=(stem+('s3' if window==50 else 'l3') if stem!='final' else stem+('S' if window==50 else 'L'))
        data=pd.read_csv(file+".csv")
        assert set(data.method)=={label}
        records.append(data)
    return pd.concat(records)
ws=pd.concat([ws,additions(50)])
zl=pd.concat([zl,additions(500)])
w=pd.concat([w,ws])
z=pd.concat([z,zl])
assert len(g)==189000 and not g.duplicated(['config','seed','epoch','method']).any()
assert all(g.groupby(['config','method']).seed.nunique()==30)
for df in [w,z]:
    assert (df.groupby(['method','transport']).seed.nunique()==30).all()
    assert not df.duplicated(['seed','method','transport']).any()
    assert (df[df.transport=='UDP'].bytes%512==0).all()
k=g.groupby(['seed','config','mode','n','speed','method'],as_index=False).mean(numeric_only=True)
av=k.groupby(['seed','method'],as_index=False).mean(numeric_only=True)
def matrix(x,y):return x.pivot(index='seed',columns='method',values=y)
a=matrix(av,'loss');b=100*matrix(av,'success')
def wifi(x):
    u=matrix(x[x.transport=='UDP'],'bytes')*100/(35840 if x is w else 491520)
    tcp=matrix(x[x.transport=='TCP'],'bytes')*8/(1000*(35.05 if x is w else 480.05))
    assert u.max().max()<=100
    return u,tcp
u,h=wifi(w);r,j=wifi(z)
def stats(x,ref='Planner'):
    rows=[]
    for name in x:
        if name==ref:continue
        d=x[ref]-x[name];delta=d.mean();half=t.ppf(.975,29)*d.sem()
        p=wilcoxon(d.round(10),method='approx',zero_method='wilcox').pvalue if (abs(d)>1e-10).any() else 1.
        rows.append([name,delta,delta-half,delta+half,delta/d.std() if d.std() else np.nan,p,(d>0).sum(),(d<0).sum()])
    out=pd.DataFrame(rows,columns=['Comparator','Delta','Low','High','dz','p','Higher','Lower']).sort_values('p')
    out['Holm']=np.minimum(1,np.maximum.accumulate(out.p.to_numpy()*np.arange(len(out),0,-1)))
    return out.set_index('Comparator')
peak=g.groupby(['seed','config','method']).loss.max().groupby(['seed','method']).mean().unstack()
frames={'Peak loss':peak,'Graph loss':a,'Graph success':b,'Short UDP':u,'Short TCP':h,'Long UDP':r,'Long TCP':j}
tests=pd.concat({n:stats(x,'AMR' if 'AMR' in x else 'Planner') for n,x in frames.items()})
tests.to_csv('paired.csv')
def ms(x):return '—' if x.isna().all() else f'{x.mean():.3f} ± {x.std():.3f}'
def summary(x):return x.apply(ms)
aud=pd.read_csv("route_audit.csv")
assert len(aud)==26400
def detail(ctrl,secs,transport):
    ct=ctrl[(ctrl.transport==transport)&(ctrl.method!='ForecastReplay')].copy()
    ct['ip_bytes']=ct.payload+28*ct.tx
    ct['first_ms']=1000*ct.totalTime/ct.discovered
    ct['hit_pct']=ct.discovered*500/secs
    ct['normalized']=ct.payload/ct.bytes.replace(0,np.nan)
    routes=aud[(aud.seconds==secs)&(aud.transport==transport)].groupby(['seed','method'],as_index=False).agg(excess=('excess','mean'),hops=('hops','mean'),seen=('found','sum'),same=('matched','sum'))
    ct=ct.merge(routes,how='left',on=['seed','method'],validate='1:1')
    assert (ct[ct.method!='FloodOnly'].seen==ct[ct.method!='FloodOnly'].discovered).all()
    return ct
def reduction(ct,col):
    means=ct.groupby('method')[col].mean()
    return 100*(1-means.AMR/means.GuidedVector)
long=detail(zl,500,'UDP')
avg=long.groupby('method').mean(numeric_only=True)
p=e.pivot(index=['seed','n','S'],columns='limit',values=['objective','ms','loss','paths'])
qmenu=menu.set_index(['seed','n','S']).sort_index()
assert np.allclose(qmenu.prior,p.objective[8])
gap=p.objective[8]-p.objective[0]
gap2=qmenu.expanded-p.objective[0]
assert gap2.min()>=-1e-5 and (gap2-gap).max()<=1e-5
ee=pd.DataFrame({'All paths':p.paths[0],'Expanded paths':qmenu.paths,'Optimum':p.objective[0],'Gap 8':gap,'Gap expanded':gap2,'Match %':100*(gap2.abs()<1e-6)})
measures=['tx','payload','ip_bytes','receptions','first_ms','excess','hit_pct']
labels=['Broadcasts','Payload B','Est. IP B','Receptions','First ms','Excess cost','Found %']
contrasts={}
details=[]
for seconds,data in [(50,ws),(500,zl)]:
    for transport in ['UDP','TCP']:
        ct=detail(data,seconds,transport)
        ct['seconds']=seconds
        details.append(ct)
        for field,label in zip(measures,labels):
            vmat=matrix(ct,field)
            contrasts[f'{seconds} {transport} {label}']=stats(vmat[['GuidedVector','AMR']],'AMR').loc['GuidedVector']
ctl=pd.concat(details,ignore_index=True)
ctl.to_csv('control_by_seed.csv',index=False)
contrasts=pd.DataFrame(contrasts).T.sort_values('p')
contrasts['Holm']=np.minimum(1,np.maximum.accumulate(contrasts.p.to_numpy()*np.arange(len(contrasts),0,-1)))
contrasts.to_csv('control_tests.csv')
