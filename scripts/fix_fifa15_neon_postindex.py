from pathlib import Path
import re
p=Path('toolchain/vitarecomp/arm/neon.py')
s=p.read_text()
a='self.cs.reg_name(ops[-1].reg)[0] == "r"'
b='is_core(self.cs.reg_name(ops[-1].reg))'
assert s.count(a)==1 or b in s
p.write_text(s.replace(a,b))
# Preserve earlier hand-patched functions; regenerate only the post-index semantics
# for the seven packer cases, plus their inter-function register synchronization.
p=Path('generated/eboot_linked_noreturn/arc_funcs_010.c')
s=p.read_text()
start=s.index('void arc_810b0c40a_sub_810b0c40_a(')
end=s.index('/* sub_810b0e00',start) if '/* sub_810b0e00' in s[start:] else s.index('void arc_810b1080',start)
chunk=s[start:end]
n=0
def patch(m):
 global n
 n+=1
 return m[1]+f'      r3 = ea + ctx->r[{11 if m[2]=="fp" else 12}];\n'+m[3]
chunk=re.sub(r'(L_810b0[cd][0-9a-f]+:; /\* vst1\.16 \{d\d+\}, \[r3\], (fp|ip) \*/\n    \{\n      uint32_t ea = r3;\n      ARC_SW[^\n]+\n)(    \})',patch,chunk)
assert n==12,n
# Only the seven affected functions, not the jump-table exit.
for addr in ('810b0c40','810b0c80','810b0cc0','810b0d00','810b0d40','810b0d80','810b0dc0'):
 pat=r'(void arc_'+addr+r'a_[^(]+\(arc_ctx \*ctx\) \{.*?\n\})'
 def sync(m):
  t=m[0];assert 'ctx->r[3] = r3;' not in t
  t,k=re.subn(r'ctx->r\[0\] = r0;', 'ctx->r[3] = r3; ctx->r[0] = r0;',t)
  assert k==2,(addr,k)
  return t
 chunk,k=re.subn(pat,sync,chunk,flags=re.S);assert k==1,(addr,k)
p.write_text(s[:start]+chunk+s[end:])
print('patched 12 register post-index stores and 7 jump-table register sync paths')