"""Rebuild manuscript result cells from raw records. Fail on any printed difference."""
import csv
from report import *
from mobility import sizes
from pathlib import Path
def read(i):
    with open(f'manuscript/table{i}.csv',encoding='utf8') as stream:
        return list(csv.reader(stream))

def fmt(x):
    return f'{x:.3f}'

def prob(x):
    return '<0.001' if x<.001 else fmt(x)

target=Path('generated')
target.mkdir(exist_ok=True)
errors=[]
def check(i,rows):
    reference=read(i)
    result=[reference[0]]+rows
    with (target/f'table{i}.csv').open('w',encoding='utf8',newline='') as f:
        csv.writer(f).writerows(result)
    assert len(result)==len(reference)
    for actual,expected in zip(result,reference):
        if actual!=expected:
            errors.append((i,actual,expected))
    print('Table',i,'compared',len(rows),'rows')

# Experimental factors, paired seed sets and the actual speed grid
assert set(e.n)=={8,10,15,20,30} and set(e.S)=={10,25,50,100}
assert len(w)==1140 and len(z)==660 and g.method.nunique()==21
for data in (w,z,g,e,menu):
    assert set(data.seed)==set(range(1,31))
for row,mode in zip(read(1)[4:7],['RWP','GM','RPGM']):
    speeds=g[g['mode']==mode].groupby('n').speed.unique()
    assert all(len(speeds[n])==1 for n in sizes)
    assert row[1].endswith(', '.join(str(int(speeds[n][0])) for n in sizes))
print('Table 1 design and mobility grid checked')
check(2,[[str(n)]+list(map(fmt,row)) for n,row in ee.groupby(level='n').mean().iterrows()])
plan={'Planner':'AMR planner','AgeOnly':'Age only','ZeroVelocity':'No projection',
      'NoExpiry':'No lifetime penalty','FixedMenu':'Eight attempts',
      'BaseBudget':'No reserve floor','PlannerNoProbe':'No probe'}
rows=[]
for name,label in plan.items():
    line=[label,ms(a[name]),ms(b[name])]
    for key in ['Graph loss','Graph success']:
        if name=='Planner':
            line+=['—','—']
        else:
            test=tests.loc[(key,name)]
            line+=[fmt(test.Delta),prob(test.Holm)]
    rows.append(line)
check(3,rows)
rows=[]
for mode,label in [('GM','Gauss–Markov'),('RPGM','Group mobility'),('RWP','Random waypoint')]:
    grouped=k[k['mode']==mode].groupby(['seed','method']).mean(numeric_only=True)
    x=grouped.loss.unstack()
    rows.append([label,ms(x.AgeOnly),ms(x.Planner),ms(x.Planner-x.AgeOnly),
                 ms(100*grouped.success.unstack().Planner)])
check(4,rows)
radio={'AMR':'AMR','GuidedVector':'Guided path vector','FloodOnly':'Unguided flooding',
       'Pilot':'Guide validation','Ack':'Confirmed reports','ForecastReplay':'Forecast replay',
       'Nominal':'Stale routing',**{m:m for m in ['DSR','AODV','OLSR','DSDV']}}
check(5,[[label]+[ms(x[name]) if name in x else '—' for x in (u,h,r,j)]
         for name,label in radio.items()])
rows=[]
for name in list(radio)[:5]:
    sub=long[long.method==name]
    rows.append([radio[name],ms(sub.tx),ms(sub.payload/1000),ms(sub.first_ms),ms(sub.excess)])
check(6,rows)
rows=[]
for protocol in ['TCP','UDP']:
    for key,title in [('Broadcasts','broadcasts'),('Excess cost','excess cost'),
                      ('First ms','first path (ms)'),('Payload B','payload (B)')]:
        test=contrasts.loc[f'500 {protocol} {key}']
        rows.append([protocol+' '+title,fmt(test.Delta),fmt(test.Low)+' to '+fmt(test.High),
                     fmt(test.dz),prob(test.Holm)])
check(7,rows)
if errors:
    raise ValueError(errors)
for data in (u,r):
    assert data.AMR.equals(data.GuidedVector)
ratio=100*(1-a.Planner.mean()/a.AgeOnly.mean())
assert round(ratio,2)==33.11
assert round(reduction(long,'tx'),2)==55.05 and round(reduction(long,'payload'),2)==70.09
print('PASS all six result tables and principal paired claims')
