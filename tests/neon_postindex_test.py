from pathlib import Path
from capstone import Cs,CS_ARCH_ARM,CS_MODE_ARM
from vitarecomp.arm.analysis import Insn,Function
from vitarecomp.arm.emit import FnEmitter
from vitarecomp.arm.neon import Neon
cs=Cs(CS_ARCH_ARM,CS_MODE_ARM);cs.detail=True
expected=['r3 = ea + r12;', 'r3 = ea + r11;', 'r2 = ea + r8;', 'r3 = ea + 8u;', None]
ins=list(cs.disasm(Path('build/neon_postindex.bin').read_bytes(),0x1000))
assert len(ins)==len(expected)
for x,e in zip(ins,expected):
 i=Insn(x.address,x.size,False,x,x.insn_name(),bytes(x.bytes))
 em=FnEmitter(None,Function(x.address,False,'test'))
 code='\n'.join(Neon(em,i).translate())
 assert (e in code if e else ' = ea + ' not in code),code
 if e: assert e.split()[0] in em.written
 print(x.mnemonic,x.op_str,'PASS')