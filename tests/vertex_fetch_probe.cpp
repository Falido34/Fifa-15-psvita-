#include <vulkan/vulkan.h>
#include <vector>
#include <fstream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#define OK(x) do{VkResult r=(x);if(r!=VK_SUCCESS){fprintf(stderr,"%s: %d\n",#x,r);return 1;}}while(0)
int main(int argc,char**argv){
 if(argc!=2)return 2;
 VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};ai.apiVersion=VK_API_VERSION_1_1;
 VkInstanceCreateInfo ii{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ii.pApplicationInfo=&ai;VkInstance in;OK(vkCreateInstance(&ii,0,&in));
 uint32_t n=0;OK(vkEnumeratePhysicalDevices(in,&n,0));std::vector<VkPhysicalDevice> pp(n);OK(vkEnumeratePhysicalDevices(in,&n,pp.data()));if(!n)return 2;
 VkPhysicalDevice p=pp[0];VkPhysicalDeviceFeatures features{};vkGetPhysicalDeviceFeatures(p,&features);if(!features.vertexPipelineStoresAndAtomics){puts("vertex stores unsupported");return 2;}
 VkPhysicalDeviceProperties props{};vkGetPhysicalDeviceProperties(p,&props);printf("GPU %s\n",props.deviceName);
 vkGetPhysicalDeviceQueueFamilyProperties(p,&n,0);std::vector<VkQueueFamilyProperties> qp(n);vkGetPhysicalDeviceQueueFamilyProperties(p,&n,qp.data());unsigned qf=0;while(qf<n&&!(qp[qf].queueFlags&VK_QUEUE_GRAPHICS_BIT))++qf;if(qf==n)return 2;
 float priority=1;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueFamilyIndex=qf;qi.queueCount=1;qi.pQueuePriorities=&priority;
 VkPhysicalDeviceFeatures enabled{};enabled.vertexPipelineStoresAndAtomics=1;
 VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};di.queueCreateInfoCount=1;di.pQueueCreateInfos=&qi;di.pEnabledFeatures=&enabled;VkDevice d;OK(vkCreateDevice(p,&di,0,&d));VkQueue q;vkGetDeviceQueue(d,qf,0,&q);
 VkPhysicalDeviceMemoryProperties mp{};vkGetPhysicalDeviceMemoryProperties(p,&mp);
 auto buffer=[&](VkDeviceSize size,VkBufferUsageFlags usage,VkBuffer& b,VkDeviceMemory& m,void*& mapped)->bool{
  VkBufferCreateInfo bi{VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO};bi.size=size;bi.usage=usage;bi.sharingMode=VK_SHARING_MODE_EXCLUSIVE;
  if(vkCreateBuffer(d,&bi,0,&b))return false;VkMemoryRequirements req{};vkGetBufferMemoryRequirements(d,b,&req);
  unsigned t=0;for(;t<mp.memoryTypeCount;++t)if((req.memoryTypeBits&(1u<<t))&&(mp.memoryTypes[t].propertyFlags&(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))==(VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT|VK_MEMORY_PROPERTY_HOST_COHERENT_BIT))break;if(t==mp.memoryTypeCount)return false;
  VkMemoryAllocateInfo mi{VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO};mi.allocationSize=req.size;mi.memoryTypeIndex=t;return !vkAllocateMemory(d,&mi,0,&m)&&!vkBindBufferMemory(d,b,m,0)&&!vkMapMemory(d,m,0,size,0,&mapped);
 };
 VkBuffer vb,ob;VkDeviceMemory vm,om;void *vertices,*output;
 if(!buffer(88,VK_BUFFER_USAGE_VERTEX_BUFFER_BIT,vb,vm,vertices)||!buffer(64,VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,ob,om,output))return 3;
 VkDescriptorSetLayoutBinding bind{0,VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1,VK_SHADER_STAGE_VERTEX_BIT,0};VkDescriptorSetLayoutCreateInfo li{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO};li.bindingCount=1;li.pBindings=&bind;VkDescriptorSetLayout sl;OK(vkCreateDescriptorSetLayout(d,&li,0,&sl));
 VkPipelineLayoutCreateInfo pli{VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO};pli.setLayoutCount=1;pli.pSetLayouts=&sl;VkPipelineLayout pl;OK(vkCreatePipelineLayout(d,&pli,0,&pl));
 VkDescriptorPoolSize poolsize{VK_DESCRIPTOR_TYPE_STORAGE_BUFFER,1};VkDescriptorPoolCreateInfo dpi{VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO};dpi.maxSets=1;dpi.poolSizeCount=1;dpi.pPoolSizes=&poolsize;VkDescriptorPool dp;OK(vkCreateDescriptorPool(d,&dpi,0,&dp));
 VkDescriptorSetAllocateInfo dai{VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO};dai.descriptorPool=dp;dai.descriptorSetCount=1;dai.pSetLayouts=&sl;VkDescriptorSet ds;OK(vkAllocateDescriptorSets(d,&dai,&ds));VkDescriptorBufferInfo dbi{ob,0,64};VkWriteDescriptorSet wr{VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET};wr.dstSet=ds;wr.dstBinding=0;wr.descriptorCount=1;wr.descriptorType=VK_DESCRIPTOR_TYPE_STORAGE_BUFFER;wr.pBufferInfo=&dbi;vkUpdateDescriptorSets(d,1,&wr,0,0);
 VkSubpassDescription sub{};sub.pipelineBindPoint=VK_PIPELINE_BIND_POINT_GRAPHICS;VkRenderPassCreateInfo ri{VK_STRUCTURE_TYPE_RENDER_PASS_CREATE_INFO};ri.subpassCount=1;ri.pSubpasses=&sub;VkRenderPass rp;OK(vkCreateRenderPass(d,&ri,0,&rp));VkFramebufferCreateInfo fi{VK_STRUCTURE_TYPE_FRAMEBUFFER_CREATE_INFO};fi.renderPass=rp;fi.width=1;fi.height=1;fi.layers=1;VkFramebuffer fb;OK(vkCreateFramebuffer(d,&fi,0,&fb));
 std::ifstream f(argv[1],std::ios::binary|std::ios::ate);auto len=f.tellg();if(len<20||len%4)return 4;std::vector<uint32_t> code(size_t(len)/4);f.seekg(0);if(!f.read((char*)code.data(),len))return 4;VkShaderModuleCreateInfo si{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};si.codeSize=size_t(len);si.pCode=code.data();VkShaderModule sh;OK(vkCreateShaderModule(d,&si,0,&sh));
 VkPipelineShaderStageCreateInfo stage{VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO};stage.stage=VK_SHADER_STAGE_VERTEX_BIT;stage.module=sh;stage.pName="main";
 VkPipelineInputAssemblyStateCreateInfo ia{VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO};ia.topology=VK_PRIMITIVE_TOPOLOGY_POINT_LIST;VkPipelineRasterizationStateCreateInfo rs{VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO};rs.rasterizerDiscardEnable=1;rs.polygonMode=VK_POLYGON_MODE_FILL;rs.lineWidth=1;
 VkCommandPoolCreateInfo cpi{VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO};cpi.queueFamilyIndex=qf;cpi.flags=VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;VkCommandPool cp;OK(vkCreateCommandPool(d,&cpi,0,&cp));VkCommandBufferAllocateInfo cai{VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO};cai.commandPool=cp;cai.commandBufferCount=1;cai.level=VK_COMMAND_BUFFER_LEVEL_PRIMARY;VkCommandBuffer cb;OK(vkAllocateCommandBuffers(d,&cai,&cb));
 struct Sample {unsigned stride,off;unsigned char bones[8],weights[8];};
 Sample cases[]={{44,36,{147,0,0,0,147,0,0,0},{255,0,0,0,255,0,0,0}},{40,32,{2,11,57,3,2,3,11,57},{211,24,13,7,102,96,53,4}}};
 for(auto& s:cases){
  memset(vertices,0,88);memset(output,0,64);
  for(unsigned j=0;j<2;++j){memcpy((char*)vertices+j*s.stride+s.off,s.bones+j*4,4);memcpy((char*)vertices+j*s.stride+s.off+4,s.weights+j*4,4);}
  VkVertexInputBindingDescription bd{0,s.stride,VK_VERTEX_INPUT_RATE_VERTEX};
  VkVertexInputAttributeDescription ad[]={{0,0,VK_FORMAT_R8G8B8A8_USCALED,s.off},{1,0,VK_FORMAT_R8G8B8A8_UNORM,s.off+4}};
  VkPipelineVertexInputStateCreateInfo vi{VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO};vi.vertexBindingDescriptionCount=1;vi.pVertexBindingDescriptions=&bd;vi.vertexAttributeDescriptionCount=2;vi.pVertexAttributeDescriptions=ad;
  VkGraphicsPipelineCreateInfo pi{VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO};pi.stageCount=1;pi.pStages=&stage;pi.pVertexInputState=&vi;pi.pInputAssemblyState=&ia;pi.pRasterizationState=&rs;pi.layout=pl;pi.renderPass=rp;VkPipeline pipe;OK(vkCreateGraphicsPipelines(d,VK_NULL_HANDLE,1,&pi,0,&pipe));
  OK(vkResetCommandBuffer(cb,0));VkCommandBufferBeginInfo bi{VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO};OK(vkBeginCommandBuffer(cb,&bi));VkRenderPassBeginInfo rbi{VK_STRUCTURE_TYPE_RENDER_PASS_BEGIN_INFO};rbi.renderPass=rp;rbi.framebuffer=fb;rbi.renderArea.extent={1,1};vkCmdBeginRenderPass(cb,&rbi,VK_SUBPASS_CONTENTS_INLINE);vkCmdBindPipeline(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pipe);vkCmdBindDescriptorSets(cb,VK_PIPELINE_BIND_POINT_GRAPHICS,pl,0,1,&ds,0,0);VkDeviceSize zero=0;vkCmdBindVertexBuffers(cb,0,1,&vb,&zero);vkCmdDraw(cb,2,1,0,0);vkCmdEndRenderPass(cb);
  VkMemoryBarrier mb{VK_STRUCTURE_TYPE_MEMORY_BARRIER};mb.srcAccessMask=VK_ACCESS_SHADER_WRITE_BIT;mb.dstAccessMask=VK_ACCESS_HOST_READ_BIT;vkCmdPipelineBarrier(cb,VK_PIPELINE_STAGE_VERTEX_SHADER_BIT,VK_PIPELINE_STAGE_HOST_BIT,0,1,&mb,0,0,0,0);OK(vkEndCommandBuffer(cb));VkSubmitInfo submit{VK_STRUCTURE_TYPE_SUBMIT_INFO};submit.commandBufferCount=1;submit.pCommandBuffers=&cb;OK(vkQueueSubmit(q,1,&submit,VK_NULL_HANDLE));OK(vkQueueWaitIdle(q));auto* out=(float*)output;
  for(unsigned j=0;j<2;++j)for(unsigned k=0;k<4;++k)if(out[j*8+k]!=s.bones[j*4+k]||fabs(out[j*8+4+k]-s.weights[j*4+k]/255.f)>1e-6){printf("FAIL stride=%u vertex=%u channel=%u bone=%f weight=%f\n",s.stride,j,k,out[j*8+k],out[j*8+4+k]);return 5;}
  printf("PASS stride=%u two vertices, 16 exact/tolerance components\n",s.stride);vkDestroyPipeline(d,pipe,0);
 }
 vkDestroyDevice(d,0);vkDestroyInstance(in,0);puts("GPU_FETCH_PASS 32 components");return 0;
}