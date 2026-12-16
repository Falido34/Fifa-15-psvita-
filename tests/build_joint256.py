from pathlib import Path
import os,subprocess,shutil
from vitarecomp.usse.decode import Program
from vitarecomp.usse.translate import translate
src=Path('build/headless-run/shaders');dst=Path('build/headless-run/shaders-joint256');dst.mkdir(exist_ok=True)
for f in src.glob('*.spv'):shutil.copy2(f,dst/f.name)
paths=[Path(x) for x in Path('reports/joint256-source-list.txt').read_text().splitlines()]
for f in paths:
 q=Program.parse(f.read_bytes())
 old=translate(q)
 matched=old==(src/(f.stem+'.spv')).read_bytes()
 # Use the same existing translator and exact same GXP, changing only slot reservation.
 for p in q.params:
  if p['name']=='Joint':p['array']=max(p['array'],256)
 new=translate(q)
 target=dst/(f.stem+'.spv');target.write_bytes(new)
 subprocess.run(['spirv-val','--target-env','vulkan1.1',str(target)],check=True)
 print(f.stem,'baseline exact' if matched else 'legacy cache replaced', 'expanded palette validated',flush=True)
print('PASS',len(paths),'joint shaders,',len(list(dst.glob('*.spv'))),'total shaders')