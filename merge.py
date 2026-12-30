import pandas as pd
from pathlib import Path
def collect(where,pattern,header,name,total):
    data=pd.concat([pd.read_csv(p,header=None,names=header.split()) for p in sorted(Path(where).glob(pattern))],ignore_index=True)
    assert len(data)==total and not data.isna().any().any()
    data.sort_values(header.split()[:min(7,len(data.columns))]).to_csv(name+'.csv',index=False)
collect('raw','g*','seed config n speed mode epoch method objective loss success probe budget repair available hops','graph',135000)
collect('raw','e*','seed n S limit paths objective loss ms','exact',1200)
for d,num in [('runs',300),('short',780)]:
    collect(d,'*.csv','seed method transport bytes',d,num)
collect('raw','v*','seed config n speed mode epoch method objective loss success probe budget repair available hops','forecast',54000)
collect('raw','m*','seed n S paths prior expanded loss ms','menus',600)
for d in ['vl','vs']:
    collect(d,'*.csv','seed method transport bytes tx payload receptions discovered preferred totalTime',d,180)
for d in ['ll3','ls3','wl3','ws3','finalL','finalS']:
    collect(d,'*.csv','seed method transport bytes tx payload receptions discovered preferred totalTime reports acks retries',d,60)
