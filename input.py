from mobility import *
import sys
for c in range(21):
    a,mode,v=generate(int(sys.argv[1]),c)
    print(c,a.shape[1],v,mode)
    np.savetxt(sys.stdout,a.reshape(-1,2),fmt='%.9f')
