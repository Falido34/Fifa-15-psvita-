from pathlib import Path
import struct,math,sys
def load(p):
 b=Path(p).read_bytes();n=struct.unpack_from('<I',b)[0];assert len(b)==4+n*132
 return n,[struct.unpack_from('<16f',b,4+64*i) for i in range(n)],[struct.unpack_from('<16f',b,4+64*(n+i)) for i in range(n)],struct.unpack_from('<'+str(n)+'h',b,4+n*128),struct.unpack_from('<'+str(n)+'h',b,4+n*130)
I=[float(i%5==0) for i in range(16)]
def finite(m):return all(map(math.isfinite,m))
def ident(m):return finite(m) and max(abs(x-y) for x,y in zip(m,I))<1e-4
def zero(m):return finite(m) and max(abs(x) for x in m[12:15])<1e-4
for path in sys.argv[1:]:
 n,a,b,bones,parents=load(path)
 mapped=[i for i in range(n) if bones[i]>=0]
 print(path,'matrices',n,'mapped',len(mapped),'local_invalid',sum(not finite(m) for m in a),'local_identity',sum(map(ident,a)),'mapped_invalid',sum(not finite(a[i]) for i in mapped),'mapped_identity',sum(ident(a[i]) for i in mapped),'mapped_zero_translation',sum(zero(a[i]) for i in mapped),'bind_invalid',sum(not finite(m) for m in b))
 print('mapped invalid ids:',[i for i in mapped if not finite(a[i])])
 print('mapped identity ids:',[i for i in mapped if ident(a[i])])