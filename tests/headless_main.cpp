#include <dlfcn.h>
#include <cstdio>
#include <signal.h>
#include <ucontext.h>
#include <unistd.h>
#include <cstdlib>
#include <cstdint>
static void crash(int sig,siginfo_t* info,void* ctx){
 auto* u=(ucontext_t*)ctx; void* pc=(void*)u->uc_mcontext.pc; void* lr=(void*)u->uc_mcontext.regs[30]; Dl_info d{}, l{}; dladdr(pc,&d); dladdr(lr,&l);
 dprintf(2,"HEADLESS_CRASH sig=%d addr=%p pc=%p module=%s offset=%zx lr=%p lrmodule=%s lroffset=%zx\n",sig,info->si_addr,pc,d.dli_fname?d.dli_fname:"?",(size_t)((uintptr_t)pc-(uintptr_t)d.dli_fbase),lr,l.dli_fname?l.dli_fname:"?",(size_t)((uintptr_t)lr-(uintptr_t)l.dli_fbase)); _exit(128+sig);
}

int main(int argc,char**argv) {
 struct sigaction sa{}; sa.sa_sigaction=crash;sa.sa_flags=SA_SIGINFO;sigaction(SIGSEGV,&sa,nullptr);sigaction(SIGABRT,&sa,nullptr);
 if(getenv("VITART_HEADLESS_SYSTEM_VK")){void* vk=dlopen("/system/lib64/libvulkan.so",RTLD_NOW|RTLD_GLOBAL);if(!vk){fprintf(stderr,"system Vulkan: %s\n",dlerror());return 4;}}
 void* h=dlopen("libvitart.so",RTLD_NOW|RTLD_GLOBAL);
 if(!h){fprintf(stderr,"dlopen: %s\n",dlerror());return 2;}
 auto fn=reinterpret_cast<int(*)(int,char**)>(dlsym(h,"_Z11vitart_mainiPPc"));
 if(!fn){fprintf(stderr,"dlsym: %s\n",dlerror());return 3;}
 return fn(argc,argv);
}