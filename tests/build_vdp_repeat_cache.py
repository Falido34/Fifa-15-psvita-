from pathlib import Path
import subprocess,shutil
from vitarecomp.usse.decode import Program
from vitarecomp.usse.translate import translate
src=Path('build/headless-run/shaders-joint256');dst=Path('build/headless-run/shaders-joint256-vdp');dst.mkdir(exist_ok=True)
for p in src.glob('*.spv'):shutil.copy2(p,dst/p.name)
roots=[Path('/sdcard/Download/PCSE00481/shaders/miss'),*Path('out').glob('*input')]
seen={}; changed=[]
for root in roots:
 for f in root.glob('*.gxp'):
  if (src/(f.stem+'.spv')).exists():seen.setdefault(f.stem,f)
for k,f in seen.items():
 q=Program.parse(f.read_bytes())
 if not any(i.op=='vdp' and i.f.get('repeat_count') and i.f.get('repeat_mode') in (1,2,3) for i in q.primary+q.secondary):continue
 for p in q.params:
  if p['name']=='Joint':p['array']=max(p['array'],256)
 target=dst/(k+'.spv');target.write_bytes(translate(q))
 subprocess.run(['spirv-val','--target-env','vulkan1.1',str(target)],check=True)
 changed.append(k)
 print('VDP_REPEAT_VALIDATED',k,'FS' if q.fragment else 'VS',flush=True)
assert '11d0f2972e567360' in changed
print('PASS',len(changed),'affected shaders, total',len(list(dst.glob('*.spv'))))