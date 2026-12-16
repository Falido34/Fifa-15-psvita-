#include <vulkan/vulkan.h>
#include <filesystem>
#include <fstream>
#include <vector>
#include <cstdio>
#include <cstdint>
int main(int argc,char**argv){
 if(argc!=2)return 2;
 VkApplicationInfo ai{VK_STRUCTURE_TYPE_APPLICATION_INFO};ai.pApplicationName="FIFA15 internal probe";ai.apiVersion=VK_API_VERSION_1_1;
 VkInstanceCreateInfo ci{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};ci.pApplicationInfo=&ai;VkInstance inst{};
 if(vkCreateInstance(&ci,nullptr,&inst)!=VK_SUCCESS)return 3;
 uint32_t count=0;vkEnumeratePhysicalDevices(inst,&count,nullptr);std::vector<VkPhysicalDevice> ps(count);vkEnumeratePhysicalDevices(inst,&count,ps.data());
 VkPhysicalDevice p{};uint32_t qf=0;
 for(auto d:ps){uint32_t n=0;vkGetPhysicalDeviceQueueFamilyProperties(d,&n,nullptr);std::vector<VkQueueFamilyProperties> qs(n);vkGetPhysicalDeviceQueueFamilyProperties(d,&n,qs.data());for(unsigned i=0;i<n;i++)if(qs[i].queueCount&&(qs[i].queueFlags&VK_QUEUE_GRAPHICS_BIT)){p=d;qf=i;break;}if(p)break;}
 if(!p)return 4;
 VkPhysicalDeviceProperties prop{};vkGetPhysicalDeviceProperties(p,&prop);printf("GPU %s Vulkan %u.%u\n",prop.deviceName,VK_VERSION_MAJOR(prop.apiVersion),VK_VERSION_MINOR(prop.apiVersion));
 for(VkFormat f:{VK_FORMAT_R8G8B8A8_USCALED,VK_FORMAT_R8G8B8A8_UINT,VK_FORMAT_R8G8B8A8_UNORM,VK_FORMAT_R32G32B32A32_SFLOAT}){VkFormatProperties x{};vkGetPhysicalDeviceFormatProperties(p,f,&x);printf("vertex_format=%u supported=%u\n",unsigned(f),unsigned(bool(x.bufferFeatures&VK_FORMAT_FEATURE_VERTEX_BUFFER_BIT)));}
 float pr=1;VkDeviceQueueCreateInfo qi{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};qi.queueFamilyIndex=qf;qi.queueCount=1;qi.pQueuePriorities=&pr;VkDeviceCreateInfo di{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};di.queueCreateInfoCount=1;di.pQueueCreateInfos=&qi;VkDevice dev{};if(vkCreateDevice(p,&di,nullptr,&dev)!=VK_SUCCESS)return 5;
 unsigned ok=0,bad=0;
 for(auto&e:std::filesystem::directory_iterator(argv[1])){if(e.path().extension()!=".spv")continue;std::ifstream f(e.path(),std::ios::binary|std::ios::ate);auto n=f.tellg();if(n<20||n%4){bad++;continue;}std::vector<uint32_t>w(size_t(n)/4);f.seekg(0);if(!f.read(reinterpret_cast<char*>(w.data()),n)){bad++;continue;}VkShaderModuleCreateInfo sm{VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO};sm.codeSize=size_t(n);sm.pCode=w.data();VkShaderModule s{};auto r=vkCreateShaderModule(dev,&sm,nullptr,&s);if(r==VK_SUCCESS){ok++;vkDestroyShaderModule(dev,s,nullptr);}else{bad++;printf("FAIL %s %d\n",e.path().filename().c_str(),r);}}
 printf("shader_modules_ok=%u failed=%u\n",ok,bad);vkDestroyDevice(dev,nullptr);vkDestroyInstance(inst,nullptr);return bad||!ok?1:0;
}