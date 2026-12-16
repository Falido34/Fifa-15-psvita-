from types import SimpleNamespace
from pathlib import Path
import math
from vitarecomp.usse import operands as O, spirv as S
from vitarecomp.usse.decode import Program
from vitarecomp.usse.translate import Translator,GLSL_FLOOR
from vitarecomp.usse.disasm import lower
# Record the instruction emitter's actual operand destinations and masks.
t=Translator(None)
calls=[]
t._vdp_once=lambda mn,d,mask,srcs,rd:calls.append((d.bank,d.num,mask,srcs[0].num,srcs[1].num))
for mode in (1,2,3):
 calls.clear()
 t.rep=O.RepeatState()
 t.rep.inc[3]=[i*7 for i in range(17)]
 d=O.Operand(O.PA,8);src=[O.Operand(O.PA,0),O.gpi(0,(0,1,2,3))]
 t._instr('vdp3_rm%d_2'%mode,d,1,src)
 assert [(c[1],c[2]) for c in calls]==[(8,1),(8,2),(8,4)],calls
 print('VDP fixed destination, rotating mask, mode',mode,'PASS')
# Use concrete numeric operands to exercise the exact VFRC lowering.
t=Translator(None)
class B:
 def emit(self,op,ty,p,q):
  assert op==S.OpFSub
  return p-q
t.b=B();t.ext=lambda op,v: math.floor(v) if op==GLSL_FLOOR else None
a=O.Operand(O.PA,0);b=O.Operand(O.PA,4);d=O.Operand(O.OUT,0)
t.read=lambda op,mask,half:[v for i,v in enumerate([0.,1.25,-2.5,3.75] if op.num==0 else [5.9,-0.25,3.5,3.75]) if mask>>i&1]
out=[];t.write=lambda d,m,v,half=False:out.extend(v)
t._instr('vfrc',d,15,[a,b])
assert out==[-5.,2.25,-5.5,0.75],out
print('VFRC two-source signed floor PASS',out)