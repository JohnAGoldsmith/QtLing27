# independent: rebuild signatures and lines from the drawn coordinates alone
import re,sys
from bisect import bisect
tsv,cut,tex=sys.argv[1],int(sys.argv[2]),sys.argv[3]
L=[l.rstrip('\n').split('\t') for l in open(tsv)]; L=[(frozenset(a.split('=')),int(b),int(c)) for a,b,c in L]
seed=max(L,key=lambda x:x[2])[0]
want={a for a,b,c in L if seed<=a and (b>=cut or a==seed)}
cov=set()
for b in want:
    sub=[a for a in want if a<b]
    cov|={(a,b) for a in sub if not any(a<c for c in sub)}
t=open(tex).read(); P=r'\((-?[\d.]+),(-?[\d.]+)\)'
fr=[tuple(map(float,m)) for m in re.findall(r'\\psframe'+P+P,t)]
tx=[(float(x),float(y),s) for x,y,s in re.findall(r'\\rput'+P+r'\{\\strut (.*)\}',t)]
boxes={}
for x0,y0,x1,y1 in fr:
    w=' '.join(s for x,y,s in sorted(tx,key=lambda q:-q[1]) if x0<x<x1 and y0<y<y1).split()
    boxes[(x0,y0,x1,y1)]=(frozenset(w[:-1]),int(w[-1].replace(',','')))
got={a for a,_ in boxes.values()}
count={a:b for a,b,c in L}
print(tex,'signatures match',got==want,'counts match',all(count[a]==n for a,n in boxes.values()),end='; ')
overlap=sum(1 for a in fr for b in fr if a<b and a[1]==b[1] and a[0]<b[2] and b[0]<a[2])
lines=[[tuple(map(float,q)) for q in re.findall(P,l)] for l in t.splitlines() if l.startswith('\\psline')]
def at(x,y,k): return next(v[0] for b,v in boxes.items() if abs(b[k]-y)<.002 and b[0]<x<b[2])
E=[(at(*l[0],3),at(*l[-1],1)) for l in lines]
print('lines match',set(E)==cov and len(E)==len(cov),'overlapping boxes',overlap,end='; ')
from collections import defaultdict
g=defaultdict(list)
for l in lines:
    for p,q in zip(l[::2],l[1::2]): g[p[1],q[1]].append((p[0],q[0]))
print('crossings in drawing',sum((a[0]-b[0])*(a[1]-b[1])<0 for v in g.values() for i,a in enumerate(v) for b in v[:i]))
