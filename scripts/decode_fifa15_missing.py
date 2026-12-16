import json,re,sys
from pathlib import Path
sys.path.insert(0,'reference/vitarecomp')
from vitarecomp import module as modmod, nids, link as linkmod
from vitarecomp.arm import image, analysis
from vitarecomp.arm.emit import emit_function, fname
root=Path('.')
link=json.loads(Path('reports/fifa15_link.json').read_text())
entry=linkmod.module_entry(link,'eboot')
mod=modmod.load(Path(entry['elf_path']).read_bytes(),'eboot',load_base=entry['base'])
db=nids.load_db()
for imp in mod.imports: imp.name=nids.name_of(imp.library_nid,imp.nid,db)
for exp in mod.exports: exp.name=nids.name_of(exp.library_nid,exp.nid,db)
modmod.apply_var_imports(mod,linkmod.var_resolver(link))
img=image.from_vita_module(mod)
syms=[x.strip() for x in Path('reports/fifa15-new-only-symbols.txt').read_text().splitlines() if x.strip()]
keys=[]
for name in syms:
 m=re.match(r'arc_([0-9a-f]{8})t_sub_',name)
 if not m: raise ValueError(name)
 key=int(m.group(1),16)|1
 keys.append((key,name))
img.code_ptrs=set(); img.symbols={k: f'sub_{k&~1:08x}_t' for k,_ in keys}; img.entry=keys[0][0]
# Bound computed-jump sweeps at the next known EBOOT function entry.
import re
known=set()
for line in open('generated/eboot_linked/arc_funcs.h',errors='ignore'):
 m=re.search(r'void arc_([0-9a-f]{8})([ta])_',line)
 if m: known.add(int(m.group(1),16) | (1 if m.group(2)=='t' else 0))
allkeys=sorted(known | {k for k,_ in keys})
for k,_ in keys:
 nxt=next((x for x in allkeys if x>k),None)
 if nxt is not None: img.sizes[k]=(nxt & ~1)-(k & ~1)
print('BOUNDS_SET',sum(k in img.sizes for k,_ in keys),'KNOWN_ENTRIES',len(known),flush=True)
print('DECODING_SEEDS',len(keys),flush=True)
prog=analysis.analyze(img,max_funcs=3000)
print('ANALYZED_FUNCTIONS',len(prog.functions),'WARNINGS',len(prog.warnings),flush=True)
from vitarecomp.arm.emit import emit_function
out=Path('generated/eboot_linked_noreturn/arc_funcs_323.c')
with out.open('a') as fp:
 fp.write('\n/* Recovered/decode pass for the 22 newly discovered entries. */\n')
 for key,name in keys:
  f=prog.functions.get(key)
  if not f:
   fp.write(f'void {name}(arc_ctx *ctx) {{ arc_unimpl(ctx, 0x{key:08x}u); }}\n')
   print('MISSING_FALLBACK',name,flush=True); continue
  if len(f.insns)>20000:
   fp.write(f'/* Oversized indirect-dispatch entry: retained as explicit runtime trap. */\nvoid {name}(arc_ctx *ctx) {{ arc_unimpl(ctx, 0x{key:08x}u); }}\n')
   print('OVERSIZED_TRAP',name,'insns',len(f.insns),'swept',f.swept,flush=True); continue
  code,errs=emit_function(prog,f)
  fp.write('/* decoded: '+name+' */\n'+code+'\n')
  print('EMITTED',name,'insns',len(f.insns),'errors',len(errs),flush=True)
print('OUTPUT_BYTES',out.stat().st_size,flush=True)