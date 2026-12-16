import re,glob,os
base='generated/eboot_linked_noreturn'; oldbase='generated/eboot_linked'
missing=[x.strip() for x in open('reports/fifa15-all-missing-symbols.txt') if x.strip()]
want=set(missing); found={}
for path in glob.glob(oldbase+'/arc_funcs_*.c'):
    with open(path,errors='ignore') as f:
        lines=iter(f)
        for line in lines:
            m=re.match(r'\s*void\s+(arc_[A-Za-z0-9_]+)\s*\(arc_ctx \*ctx\)\s*\{',line)
            if not m or m.group(1) not in want or m.group(1) in found: continue
            name=m.group(1); body=[line]; depth=line.count('{')-line.count('}')
            while depth>0:
                x=next(lines,'')
                if not x: break
                body.append(x); depth += x.count('{')-x.count('}')
            if depth==0: found[name]=''.join(body)
old=[n for n in missing if n in found]; new=[n for n in missing if n not in found]
print('RECUPERADAS_DE_GERACAO_ANTERIOR',len(old),'NOVAS_PARA_DECODIFICAR',len(new))
open('reports/fifa15-new-only-symbols.txt','w').write('\n'.join(new)+'\n')
p=base+'/arc_funcs_323.c'
with open(p,'w') as f:
 f.write('/* Recovered missing functions from previous full EBOOT generation. */\n#include "arc_funcs.h"\n\n')
 for n in old: f.write('/* recovered: '+n+' */\n'+found[n]+'\n')
print('ARQUIVO',p,'BYTES',os.path.getsize(p))