import re,statistics as s,sys
rows=[];prev=0
for l in open(sys.argv[1]):
 m=re.search(r'PERF_RENDER frame=(\d+) elapsed_ms=([\d.]+) rendered=(\d+) callbacks=(\d+) draws=(\d+) fast=(\d+)',l)
 if m:
  f,ms,r,c,d,fast=map(float,m.groups());dp=(d-prev)/c;prev=d;rows.append(dict(f=int(f),ms=ms,r=r,dp=dp,fast=1-int(fast)))
 m=re.search(r'tempo por quadro .*vk_draw ([\d.]+) ms \(gvk::draw ([\d.]+) ms\), apresentar ([\d.]+)',l)
 if m and rows:rows[-1]['cpu']=float(m[1])
 m=re.search(r'hle por quadro: índices ([\d.]+) ms',l)
 if m and rows:rows[-1]['idx']=float(m[1])
 m=re.search(r'anel ([\d.]+) MB copiados',l)
 if m and rows:rows[-1]['ring']=float(m[1])
pairs=[(a,b) for a,b in zip(rows,rows[1:]) if a['f']>=2880 and a['fast']==0 and b['fast']==1 and abs(a['dp']-b['dp'])<.01 and a['dp']>=80 and a['r']==b['r']==120]
assert pairs
print('pairs',len(pairs),'frames per mode',len(pairs)*120)
fps=[]
for i in [0,1]:
 g=[x[i] for x in pairs];f=sum(x['r'] for x in g)*1000/sum(x['ms'] for x in g);fps.append(f)
 print('optimized' if i else 'legacy','rendered FPS',round(f,3),'median block ms',round(s.median(x['ms'] for x in g),3),'mean CPU draw ms',round(s.mean(x['cpu'] for x in g if 'cpu'in x),3),'mean index ms (logged precision)',round(s.mean(x['idx'] for x in g if 'idx'in x),3),'mean ring MB/frame',round(s.mean(x['ring'] for x in g if 'ring'in x),3),'draws/frame',round(s.mean(x['dp'] for x in g),4))
print('relative throughput gain %',round((fps[1]/fps[0]-1)*100,2))
print('faster pairs',sum(b['ms']<a['ms'] for a,b in pairs),'/',len(pairs))
for a,b in pairs: print(a['f'],round(a['ms'],3),round(b['ms'],3),round(a['dp'],3),round(b['dp'],3))