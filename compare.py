"""Compare rebuilt observations with another extracted copy, ignoring CPU timings."""
from pathlib import Path
import sys
import pandas as pd
source=Path(sys.argv[1])
for stem in 'graph forecast exact menus checks short runs vs vl finalS finalL ls3 ll3 ws3 wl3 route_audit'.split():
    def load(file):
        df=pd.read_csv(file).drop(columns=['ms'],errors='ignore')
        keys=[c for c in ('seconds','seed','config','n','S','limit','epoch','method','transport') if c in df]
        assert not df.duplicated(keys).any()
        return df.sort_values(keys).reset_index(drop=True)
    name=stem+'.csv'
    a,b=load(source/name),load(name)
    pd.testing.assert_frame_equal(a,b,check_exact=False,rtol=1e-10,atol=1e-10)
    print('PASS',name,len(a))
