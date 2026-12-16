from pathlib import Path
import re,subprocess,sys,struct
src=Path(sys.argv[1]);dst=Path(sys.argv[2]);dst.mkdir(parents=True,exist_ok=True)
for p in sorted(src.glob('*.bin')):
 b=p.read_bytes();h=struct.unpack_from('<15I',b);assert h[0]==0x43524431 and h[10]%4==0
 original=dst/(p.stem+'.original.spv');original.write_bytes(b[-h[10]:])
 asm=subprocess.check_output(['spirv-dis',str(original)],text=True)
 lines=asm.splitlines()
 ep=next(i for i,l in enumerate(lines) if 'OpEntryPoint Vertex' in l);lines[ep]+=' %probe_vertex_id %probe_instance_id'
 decor=next(i for i,l in enumerate(lines) if 'OpDecorate' in l)
 lines[decor:decor]=['OpDecorate %probe_vertex_id BuiltIn VertexIndex','OpDecorate %probe_instance_id BuiltIn InstanceIndex','OpDecorate %probe_array ArrayStride 16','OpDecorate %probe_block Block','OpMemberDecorate %probe_block 0 Offset 0','OpDecorate %probe_buffer DescriptorSet 0','OpDecorate %probe_buffer Binding 2']
 fn=next(i for i,l in enumerate(lines) if ' = OpFunction ' in l)
 # Reuse existing int pointer if present to avoid duplicate non-aggregate types.
 ptr=next((l.split('=')[0].strip() for l in lines if re.search(r'= OpTypePointer Input %int\s*$',l)),None)
 decl=[] if ptr else ['%probe_input_ptr = OpTypePointer Input %int']
 ptr=ptr or '%probe_input_ptr'
 decl+=['%probe_vertex_id = OpVariable '+ptr+' Input','%probe_instance_id = OpVariable '+ptr+' Input',f'%probe_stride = OpConstant %int {h[1]}','%probe_array = OpTypeRuntimeArray %v4float','%probe_block = OpTypeStruct %probe_array','%probe_block_ptr = OpTypePointer StorageBuffer %probe_block','%probe_pos_ptr = OpTypePointer StorageBuffer %v4float','%probe_buffer = OpVariable %probe_block_ptr StorageBuffer']
 lines[fn:fn]=decl
 posptr=next(l.split('=')[0].strip() for l in lines if re.search(r'OpAccessChain .* %gl_PerVertex %int_0\s*$',l))
 ix=next(i for i,l in enumerate(lines) if re.search(r'OpStore '+re.escape(posptr)+r' ',l))
 val=lines[ix].split()[-1]
 lines[ix+1:ix+1]=['%probe_v = OpLoad %int %probe_vertex_id','%probe_inst = OpLoad %int %probe_instance_id','%probe_base = OpIMul %int %probe_inst %probe_stride','%probe_idx = OpIAdd %int %probe_base %probe_v','%probe_dst = OpAccessChain %probe_pos_ptr %probe_buffer %int_0 %probe_idx','OpStore %probe_dst '+val]
 a=dst/(p.stem+'.spvasm');a.write_text('\n'.join(lines)+'\n')
 o=dst/(p.stem+'.spv')
 subprocess.run(['spirv-as','--target-env','vulkan1.1',str(a),'-o',str(o)],check=True)
 subprocess.run(['spirv-val','--target-env','vulkan1.1',str(o)],check=True)
 print(p.stem,'instrumentation validated')