from pathlib import Path
import sys,re,subprocess,shutil,concurrent.futures
src,dst=map(Path,sys.argv[1:3]);dst.mkdir(parents=True,exist_ok=True)
def patch(p):
 out=dst/p.name
 if out.exists():return "cached"
 asm=subprocess.check_output(['spirv-dis',str(p)],text=True)
 if 'OpEntryPoint Vertex' not in asm:
  shutil.copy2(p,out);return 'fragment'
 lines=asm.splitlines()
 assert 'OpTypePointer PushConstant' not in asm
 # Generated shaders expose the position as member zero in gl_PerVertex.
 pos=next(l.split('=')[0].strip() for l in lines if re.search(r'OpAccessChain .* %gl_PerVertex %int_0\s*$',l))
 i=next(i for i,l in enumerate(lines) if re.search(r'OpStore '+re.escape(pos)+r' ',l))
 val=lines[i].split()[-1]
 ext=next(l.split('=')[0].strip() for l in lines if 'OpExtInstImport "GLSL.std.450"' in l)
 lines[i:i+1]=[
  '%gxm_z = OpCompositeExtract %float '+val+' 2',
  '%gxm_w = OpCompositeExtract %float '+val+' 3',
  '%gxm_offp = OpAccessChain %gxm_pc_float %gxm_pc %int_0',
  '%gxm_scalep = OpAccessChain %gxm_pc_float %gxm_pc %int_1',
  '%gxm_off = OpLoad %float %gxm_offp',
  '%gxm_scale = OpLoad %float %gxm_scalep',
  '%gxm_ndc = OpFDiv %float %gxm_z %gxm_w',
  '%gxm_scaled = OpFMul %float %gxm_ndc %gxm_scale',
  '%gxm_shifted = OpFAdd %float %gxm_scaled %gxm_off',
  '%gxm_clamped = OpExtInst %float '+ext+' FMax %gxm_shifted %gxm_zero',
  '%gxm_depth = OpFMul %float %gxm_clamped %gxm_w',
  '%gxm_position = OpCompositeInsert %v4float %gxm_depth '+val+' 2',
  'OpStore '+pos+' %gxm_position']
 fn=next(i for i,l in enumerate(lines) if ' = OpFunction ' in l)
 assert '%int_1 = OpConstant' in asm
 lines[fn:fn]=['%gxm_zero = OpConstant %float 0','%gxm_pc_struct = OpTypeStruct %float %float','%gxm_pc_ptr = OpTypePointer PushConstant %gxm_pc_struct','%gxm_pc_float = OpTypePointer PushConstant %float','%gxm_pc = OpVariable %gxm_pc_ptr PushConstant']
 dec=next(i for i,l in enumerate(lines) if 'OpDecorate' in l or 'OpMemberDecorate' in l)
 lines[dec:dec]=['OpDecorate %gxm_pc_struct Block','OpMemberDecorate %gxm_pc_struct 0 Offset 0','OpMemberDecorate %gxm_pc_struct 1 Offset 4']
 a=dst/(p.stem+'.tmp.spvasm');a.write_text('\n'.join(lines)+'\n')
 subprocess.run(['spirv-as','--target-env','vulkan1.1',str(a),'-o',str(out)],check=True,capture_output=True)
 subprocess.run(['spirv-val','--target-env','vulkan1.1',str(out)],check=True,capture_output=True)
 a.unlink()
 return 'vertex'
files=list(src.glob('*.spv'))
from collections import Counter
counts=Counter()
for p in files:
 try:counts[patch(p)]+=1
 except Exception as e:
  print('FAIL',p.name,str(e),getattr(e,'stderr',b''),flush=True);counts['failed']+=1
print(dict(counts));sys.exit(bool(counts['failed']))