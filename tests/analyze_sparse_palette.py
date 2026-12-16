from pathlib import Path
import struct,math,collections,sys
def matmul(a,b):
 return tuple(sum(a[k*4+r]*b[c*4+k] for k in range(4)) for c in range(4) for r in range(4))
def rows(m):return tuple(m[c*4+r] for r in range(3) for c in range(4))
def bad(m):return not all(map(math.isfinite,m)) or max(map(abs,m))>1000
def shape(m):
 if not all(map(math.isfinite,m)):return 'nonfinite'
 if max(map(abs,m))>1000:return 'huge'
 return 'finite'
def decode(p):
 b=p.read_bytes();h=struct.unpack_from('<8I',b);assert h[0]==0x53505231
 n=h[1];assert len(b)==32+n*229,(len(b),n)
 flags=b[32:32+n];remap=struct.unpack_from('<'+str(n)+'h',b,32+n);parents=struct.unpack_from('<'+str(n)+'h',b,32+3*n)
 o=32+5*n
 local=list(struct.iter_unpack('<16f',b[o:o+64*n]));o+=64*n
 bind=list(struct.iter_unpack('<16f',b[o:o+64*n]));o+=64*n
 old=list(struct.iter_unpack('<12f',b[o:o+48*n]));o+=48*n
 out=list(struct.iter_unpack('<12f',b[o:o+48*n]))
 return h,flags,remap,parents,local,bind,old,out
for p in sorted(Path(sys.argv[1]).glob('sparse-palette-*.bin')):
 h,flags,remap,parents,local,bind,old,out=decode(p);n=h[1]
 badids=[i for i in range(min(n,180)) if bad(out[i])]
 stats=collections.Counter((flags[i]!=0,shape(out[i])) for i in range(min(n,180)))
 print(p.name,hex(h[2]),'stats',stats,'bad unchanged',sum(struct.pack('<12f',*old[i])==struct.pack('<12f',*out[i]) for i in badids),'of',len(badids))
 print('bad local/bind',collections.Counter((shape(local[i]),shape(bind[i]),remap[i]>=0) for i in badids))
 for i in badids[:4]:print('bone',i,'flag',flags[i],'remap',remap[i],'parent',parents[i],'local',tuple(round(x,3) for x in local[i]),'bind',tuple(round(x,3) for x in bind[i]),'output',tuple(round(x,3) for x in out[i]))