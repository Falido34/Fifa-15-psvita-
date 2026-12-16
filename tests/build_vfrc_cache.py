from pathlib import Path
import subprocess,shutil
from vitarecomp.usse.decode import Program
from vitarecomp.usse.translate import translate
src=Path('build/headless-run/shaders-joint256-vdp');dst=Path('build/headless-run/shaders-joint256-vdp-vfrc');dst.mkdir(exist_ok=True)
for p in src.glob('*.spv'):shutil.copy2(p,dst/p.name)
roots=[Path('/sdcard/Download/PCSE00481/shaders/miss'),*Path('out').glob('*input')]
seen={}; changed=[]
for root in roots:
 for f in root.glob('*.gxp'):
  if (src/(f.stem+'.spv')).exists():seen.setdefault(f.stem,f)
for k,f in seen.items():
 q=Program.parse(f.read_bytes())
 if not any(i.op in ('v32nmad','v16nmad') and i.f.get('op2')==2 for i in q.primary+q.secondary):continue
 for p in q.params:
  if p['name']=='Joint':p['array']=max(p['array'],256)
 target=dst/(k+'.spv');target.write_bytes(translate(q))
 subprocess.run(['spirv-val','--target-env','vulkan1.1',str(target)],check=True)
 changed.append(k)
 print('VFRC_VALIDATED',k,'FS' if q.fragment else 'VS',flush=True)
assert '5e02e615d0338f8b' in changed
print('PASS',len(changed),'affected shaders, total',len(list(dst.glob('*.spv'))))