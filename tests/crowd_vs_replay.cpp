#include <vulkan/vulkan.h>
#include <vector>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <array>
#include <algorithm>
#include <limits>
#include <cstdint>
#define OK(x) do{VkResult r=(x);if(r!=VK_SUCCESS){fprintf(stderr,"%s: %d\n",#x,r);return 1;}}while(0)
int main(int argc,char**argv){
 if(argc!=4)return 2;
 std::ifstream cap(argv[1],std::ios::binary);
 uint32_t h[15];float viewport[6];if(!cap.read((char*)h,sizeof h)||h[0]!=0x43524431||!h[6]||h[6]>16||!h[14]||h[14]>256||!h[1]||h[1]>65536||h[7]>16||h[8]>1048576||h[9]>1048576)return 2;
 if(!cap.read((char*)viewport,sizeof viewport))return 2;
 std::vector<std::array<uint32_t,3>> st(h[6]);std::vector<std::vector<uint8_t>> vertex(h[6]);
 for(unsigned i=0;i<h[6];i++){if(!cap.read((char*)st[i].data(),12)||st[i][1]>8388608)return 2;vertex[i].resize(st[i][1]);if(!cap.read((char*)vertex[i].data(),vertex[i].size()))return 2;}
 std::vector<std::array<uint32_t,5>> attrs(h[7]);if(!cap.read((char*)attrs.data(),attrs.size()*20))return 2;
 cap.seekg(size_t(h[2])*h[3],std::ios::cur);
 std::vector<uint8_t> uniform(h[8]),memory(h[9]);if(!cap.read((char*)uniform.data(),uniform.size())||!cap.read((char*)memory.data(),memory.size()))return 2;
 
 VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};ai.apiVersion=VK_API_VERSION_1_1;
 VkInstanceCreateInfo ii{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ii.pApplicationInfo=&ai;VkInstance in;OK(vkCreateInstance(&ii,0,&in));
 uint32_t n=0;OK(vkEnumeratePhysicalDevices(in,&n,0));std::vector<VkPhysicalDevice> pp(n);OK(vkEnumeratePhysicalDevices(in,&n,pp.data()));if(!n)return 2;
 VkPhysicalDevice p=pp[0];VkPhysicalDeviceFeatures features{};vkGetPhysicalDeviceFeatures(p,&features);if(!features.vertexPipelineStoresAndAtomics){puts("vertex stores unsupported");return 2;}
 VkPhysicalDeviceProperties props{};vkGetPhysicalDeviceProperties(p,&props);printf("GPU %s\n",props.deviceName);
 vkGetPhysicalDeviceQueueFamilyProperties(p,&n,0);std::vector<VkQueueFamilyProperties> qp(n);vkGetPhysicalDeviceQueueFamilyProperties(p,&n,qp.data());unsigned qf=0;while(qf<n&&!(qp[qf].queueFlags&VK_QUEUE_GRAPHICS_BIT))++qf;if(qf==n)return 2;
 float priority=1;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueFamilyIndex=qf;qi.queueCount=1;qi.pQueuePriorities=&priority;
 VkPhysicalDeviceFeatures enabled{};enabled.vertexPipelineStoresAndAtomics=1;enabled.robustBufferAccess=features.robustBufferAccess;
 VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};di.queueCreateInfoCount=1;di.pQueueCreateInfos=&qi;di.pEnabledFeatures=&enabled;VkDevice d;OK(vkCreateDevice(p,&di,0,&d));VkQueue q;vkGetDeviceQueue(d,qf,0,&q);
 VkPhysicalDeviceMemoryProperties mp{};vkGetPhysicalDeviceMemoryProperties(p,&mp);
 auto buffer=[&](VkDeviceSize size,VkBufferUsageFlags usage,VkBuffer& b,VkDeviceMemory& m,void*& mapped)->bool{
  VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};bi.size=size;bi.usage=usage;bi.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
  if(vkCreateBuffer(d,&bi,0,&b))return false;VkMemoryRequirements req{};vkGetBufferMemoryRequirements(d,b,&req);
  unsigned t=0;for(;t<mp.memoryTypeCount;++t)if((req.memoryTypeBits&(1u<<t))&&(mp.memoryTypes[t].propertyFlags&(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))==(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))break;if(t==mp.memoryTypeCount)return false;
  VkMemoryAllocateInfo mi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};mi.allocationSize=req.size;mi.memoryTypeIndex=t;return !vkAllocateMemory(d,&mi,0,&m)&&!vkBindBufferMemory(d,b,m,0)&&!vkMapMemory(d,m,0,size,0,&mapped);
 };
 std::vector<VkBuffer> vb(h[6]);std::vector<VkDeviceMemory> vm(h[6]);std::vector<VkDeviceSize> offsets(h[6]);VkBuffer ub,mbuf,ob;VkDeviceMemory um,mm,om;void *unif,*mem,*output;
 size_t outsize=size_t(h[1])*h[14]*16;if(outsize>64*1024*1024)return 3; if(memory.empty())memory=uniform;
 for(unsigned i=0;i<h[6];i++){void* dst;if(!buffer(vertex[i].size(),VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,vb[i],vm[i],dst))return 3;memcpy(dst,vertex[i].data(),vertex[i].size());}
 if(!buffer(uniform.size(),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,ub,um,unif)||!buffer(memory.size(),VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,mbuf,mm,mem)||!buffer(outsize,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,ob,om,output))return 3;
 memcpy(unif,uniform.data(),uniform.size());memcpy(mem,memory.data(),memory.size());memset(output,0xff,outsize);
 VkDescriptorSetLayoutBinding bind[]={{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT,0},{1,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT,0},{2,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT,0}};
 VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};li.bindingCount=3;li.pBindings=bind;VkDescriptorSetLayout sl;OK(vkCreateDescriptorSetLayout(d,&li,0,&sl));
 VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pli.setLayoutCount=1;pli.pSetLayouts=&sl;VkPipelineLayout pl;OK(vkCreatePipelineLayout(d,&pli,0,&pl));
 VkDescriptorPoolSize poolsize{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,3};VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dpi.maxSets=1;dpi.poolSizeCount=1;dpi.pPoolSizes=&poolsize;VkDescriptorPool dp;OK(vkCreateDescriptorPool(d,&dpi,0,&dp));
 VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};dai.descriptorPool=dp;dai.descriptorSetCount=1;dai.pSetLayouts=&sl;VkDescriptorSet ds;OK(vkAllocateDescriptorSets(d,&dai,&ds));
 VkDescriptorBufferInfo dbi[]={{ub,0,uniform.size()},{mbuf,0,memory.size()},{ob,0,outsize}};VkWriteDescriptorSet wr[3]{};
 for(unsigned j=0;j<3;j++){wr[j].sType=VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;wr[j].dstSet=ds;wr[j].dstBinding=j;wr[j].descriptorCount=1;wr[j].descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;wr[j].pBufferInfo=&dbi[j];}vkUpdateDescriptorSets(d,3,wr,0,0);
 VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;VkRenderPassCreateInfo ri{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};ri.subpassCount=1;ri.pSubpasses=&sub;VkRenderPass rp;OK(vkCreateRenderPass(d,&ri,0,&rp));VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};fi.renderPass=rp;fi.width=1;fi.height=1;fi.layers=1;VkFramebuffer fb;OK(vkCreateFramebuffer(d,&fi,0,&fb));
 std::ifstream f(argv[2],std::ios::binary|std::ios::ate);auto len=f.tellg();if(len<20||len%4)return 4;std::vector<uint32_t> code(size_t(len)/4);f.seekg(0);if(!f.read((char*)code.data(),len))return 4;VkShaderModuleCreateInfo si{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};si.codeSize=size_t(len);si.pCode=code.data();VkShaderModule sh;OK(vkCreateShaderModule(d,&si,0,&sh));
 VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stage.stage=VK_SHADER_STAGE_VERTEX_BIT;stage.module=sh;stage.pName="main";
 VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_POINT_LIST;VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.rasterizerDiscardEnable=1;rs.polygonMode=VK_POLYGON_MODE_FILL;rs.lineWidth=1;
 VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cpi.queueFamilyIndex=qf;cpi.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;VkCommandPool cp;OK(vkCreateCommandPool(d,&cpi,0,&cp));VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};cai.commandPool=cp;cai.commandBufferCount=1;cai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;VkCommandBuffer cb;OK(vkAllocateCommandBuffers(d,&cai,&cb));
 const VkFormat formats[16][4]={
 {VK_FORMAT_R8_USCALED,VK_FORMAT_R8G8_USCALED,VK_FORMAT_R8G8B8_USCALED,VK_FORMAT_R8G8B8A8_USCALED},
 {VK_FORMAT_R8_SSCALED,VK_FORMAT_R8G8_SSCALED,VK_FORMAT_R8G8B8_SSCALED,VK_FORMAT_R8G8B8A8_SSCALED},
 {VK_FORMAT_R16_USCALED,VK_FORMAT_R16G16_USCALED,VK_FORMAT_R16G16B16_USCALED,VK_FORMAT_R16G16B16A16_USCALED},
 {VK_FORMAT_R16_SSCALED,VK_FORMAT_R16G16_SSCALED,VK_FORMAT_R16G16B16_SSCALED,VK_FORMAT_R16G16B16A16_SSCALED},
 {VK_FORMAT_R8_UNORM,VK_FORMAT_R8G8_UNORM,VK_FORMAT_R8G8B8_UNORM,VK_FORMAT_R8G8B8A8_UNORM},
 {VK_FORMAT_R8_SNORM,VK_FORMAT_R8G8_SNORM,VK_FORMAT_R8G8B8_SNORM,VK_FORMAT_R8G8B8A8_SNORM},
 {VK_FORMAT_R16_UNORM,VK_FORMAT_R16G16_UNORM,VK_FORMAT_R16G16B16_UNORM,VK_FORMAT_R16G16B16A16_UNORM},
 {VK_FORMAT_R16_SNORM,VK_FORMAT_R16G16_SNORM,VK_FORMAT_R16G16B16_SNORM,VK_FORMAT_R16G16B16A16_SNORM},
 {VK_FORMAT_R16_SFLOAT,VK_FORMAT_R16G16_SFLOAT,VK_FORMAT_R16G16B16_SFLOAT,VK_FORMAT_R16G16B16A16_SFLOAT},
 {VK_FORMAT_R32_SFLOAT,VK_FORMAT_R32G32_SFLOAT,VK_FORMAT_R32G32B32_SFLOAT,VK_FORMAT_R32G32B32A32_SFLOAT},
 {VK_FORMAT_R8_UINT,VK_FORMAT_R8G8_UINT,VK_FORMAT_R8G8B8_UINT,VK_FORMAT_R8G8B8A8_UINT},
 {VK_FORMAT_R8_SINT,VK_FORMAT_R8G8_SINT,VK_FORMAT_R8G8B8_SINT,VK_FORMAT_R8G8B8A8_SINT},
 {VK_FORMAT_R16_UINT,VK_FORMAT_R16G16_UINT,VK_FORMAT_R16G16B16_UINT,VK_FORMAT_R16G16B16A16_UINT},
 {VK_FORMAT_R16_SINT,VK_FORMAT_R16G16_SINT,VK_FORMAT_R16G16B16_SINT,VK_FORMAT_R16G16B16A16_SINT},
 {VK_FORMAT_R32_UINT,VK_FORMAT_R32G32_UINT,VK_FORMAT_R32G32B32_UINT,VK_FORMAT_R32G32B32A32_UINT},
 {VK_FORMAT_R32_SINT,VK_FORMAT_R32G32_SINT,VK_FORMAT_R32G32B32_SINT,VK_FORMAT_R32G32B32A32_SINT}};
 std::vector<VkVertexInputBindingDescription> bd;for(unsigned i=0;i<h[6];i++)bd.push_back({i,st[i][0],st[i][2]?VK_VERTEX_INPUT_RATE_INSTANCE:VK_VERTEX_INPUT_RATE_VERTEX});
 std::vector<VkVertexInputAttributeDescription> ad;
 for(auto a:attrs){if(a[1]>=h[6]||a[3]>=16||a[4]<1||a[4]>4)return 3;ad.push_back({a[0],a[1],formats[a[3]][a[4]-1],a[2]});}
  VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};vi.vertexBindingDescriptionCount=bd.size();vi.pVertexBindingDescriptions=bd.data();vi.vertexAttributeDescriptionCount=ad.size();vi.pVertexAttributeDescriptions=ad.data();
  VkGraphicsPipelineCreateInfo pi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};pi.stageCount=1;pi.pStages=&stage;pi.pVertexInputState=&vi;pi.pInputAssemblyState=&ia;pi.pRasterizationState=&rs;pi.layout=pl;pi.renderPass=rp;VkPipeline pipe;OK(vkCreateGraphicsPipelines(d,VK_NULL_HANDLE,1,&pi,0,&pipe));
  OK(vkResetCommandBuffer(cb,0));VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};OK(vkBeginCommandBuffer(cb,&bi));VkRenderPassBeginInfo rbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};rbi.renderPass=rp;rbi.framebuffer=fb;rbi.renderArea.extent={1,1};vkCmdBeginRenderPass(cb,&rbi,VK_SUBPASS_CONTENTS_INLINE);vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pipe);vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pl,0,1,&ds,0,0);vkCmdBindVertexBuffers(cb,0,vb.size(),vb.data(),offsets.data());vkCmdDraw(cb,h[1],h[14],0,0);vkCmdEndRenderPass(cb);
  VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};mb.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;mb.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,0,0,0);OK(vkEndCommandBuffer(cb));VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cb;OK(vkQueueSubmit(q,1,&submit,VK_NULL_HANDLE));OK(vkQueueWaitIdle(q));auto* out=(float*)output;
 unsigned finite=0,zero=0,inside=0,positive=0;float lo[4],hi[4];for(int j=0;j<4;j++)lo[j]=INFINITY,hi[j]=-INFINITY;
 for(unsigned j=0;j<h[1]*h[14];j++){float* v=out+j*4;if(!std::all_of(v,v+4,[](float f){return std::isfinite(f);}))continue;finite++;if(v[0]==0&&v[1]==0&&v[2]==0&&v[3]==0)zero++;if(v[3]>0){positive++;if(std::abs(v[0])<=v[3]&&std::abs(v[1])<=v[3]&&v[2]>=0&&v[2]<=v[3])inside++;}for(int k=0;k<4;k++){lo[k]=std::min(lo[k],v[k]);hi[k]=std::max(hi[k],v[k]);}}
 std::ofstream res(argv[3],std::ios::binary);res.write((char*)output,outsize);
 printf("CROWD_VS_RESULT vertices=%u finite=%u zero=%u positive_w=%u inside_vk_clip=%u min=(%g,%g,%g,%g) max=(%g,%g,%g,%g) first=(%g,%g,%g,%g)\n",h[1]*h[14],finite,zero,positive,inside,lo[0],lo[1],lo[2],lo[3],hi[0],hi[1],hi[2],hi[3],out[0],out[1],out[2],out[3]);
 vkDestroyPipeline(d,pipe,0);vkDestroyDevice(d,0);vkDestroyInstance(in,0);return res?0:6;
}