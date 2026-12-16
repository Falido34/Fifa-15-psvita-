/* Portable runtime for ARM code recompiled by vitarecomp. */
#include <stdio.h>
#include <stdlib.h>
#include <dlfcn.h>
#include "arc.h"
#include "arc_host.h"

uint8_t *arc_mem;
static arc_ctx main_ctx;

// Diagnóstico temporário: localizar a instrução ARM que grava NaNs nos buffers de skinning.
static uint32_t arc_watch_begin, arc_watch_end;
static uint32_t arc_watch_count;
static int arc_watch_diagnostic(void) {
  static int enabled=-1;
  int e=__atomic_load_n(&enabled,__ATOMIC_RELAXED);
  if(e<0){e=getenv("VITART_MATRIX_WATCH")||getenv("VITART_POSE_WRITES")||getenv("VITART_KEYFRAME_WRITES");__atomic_store_n(&enabled,e,__ATOMIC_RELAXED);}
  return e;
}

void arc_trace_watch_region(uint32_t base, uint32_t bytes) {
  if(!arc_watch_diagnostic())return;
  arc_watch_begin = base;
  arc_watch_end = base + bytes;
  arc_watch_count = 0;
  char line[128];
  int n = snprintf(line, sizeof(line), "arc: MATRIX_WATCH base=%08x bytes=%u\n", base, bytes);
  if (n > 0) arc_platform_log(line);
}

__attribute__((noinline)) void arc_trace_guest_store(uint32_t addr, uint32_t value) {
  if(!arc_watch_diagnostic())return;
  if((addr>=0x9a5909d0u && addr<0x9a590c40u)||(addr>=0x9a59ec30u && addr<0x9a59eeb0u)){
    static int on=-1;if(on<0)on=getenv("VITART_HEADLESS")&&getenv("VITART_KEYFRAME_WRITES");
    if(on){static unsigned emitted;unsigned k=__atomic_fetch_add(&emitted,1,__ATOMIC_RELAXED);if(k<3000){
      uintptr_t pc=(uintptr_t)__builtin_return_address(0);Dl_info di={0};dladdr((void*)pc,&di);
      char line[192];snprintf(line,sizeof(line),"KEYFRAME_WRITE seq=%u addr=%08x value=%08x hostoff=%zx",k,addr,value,(size_t)(pc-(uintptr_t)di.dli_fbase));arc_platform_log(line);
    }}
  }
  if(value==0x7fc00000u) {
    static int enabled=-1;
    if(enabled<0)enabled=getenv("VITART_HEADLESS")&&getenv("VITART_POSE_WRITES");
    if(enabled && addr>=0x824bd760u && addr<0x824c5620u){
      static unsigned emitted;
      unsigned k=__atomic_fetch_add(&emitted,1,__ATOMIC_RELAXED);
      if(k<1600){
        uintptr_t pc=(uintptr_t)__builtin_return_address(0);Dl_info di={0};
        dladdr((void*)pc,&di);
        char buf[192];snprintf(buf,sizeof(buf),"POSE_NAN_STORE seq=%u addr=%08x hostoff=%zx old=%08x",k,addr,(size_t)(pc-(uintptr_t)di.dli_fbase),ARC_LW(addr));arc_platform_log(buf);
      }
    }
  }
  int gpu_heap = addr >= 0x9c800000u && addr < 0x9d000000u;
  int stack_table = addr >= 0xb01c0000u && addr < 0xb01d0000u;
  int watched = addr >= arc_watch_begin && addr < arc_watch_end && arc_watch_end > arc_watch_begin;
  int is_nan = (value & 0x7f800000u) == 0x7f800000u && (value & 0x007fffffu);
  if ((watched && !is_nan) || (!watched && ((!gpu_heap && !stack_table) || !is_nan))) return;
  static uint32_t count;
  uint32_t n = __atomic_fetch_add(&count, 1, __ATOMIC_RELAXED);
  if (n >= 1600) return;
  char buf[192];
  uintptr_t pc = (uintptr_t)__builtin_return_address(0);
  const char *kind = watched ? "MATRIX_WATCH_STORE" : (stack_table ? "STACK_NAN_STORE" : "GPU_HEAP_NAN_STORE");
  int len = snprintf(buf, sizeof(buf), "arc: %s n=%u addr=%08x value=%08x hostpc=%p\n",
                    kind, n, addr, value, (void *)pc);
  if (len > 0) arc_platform_log(buf);
}

void arc_trace_quat(arc_ctx* ctx,uint32_t stage,uint32_t a,uint32_t b,uint32_t c,uint32_t i){
 static int on=-1;if(on<0)on=getenv("VITART_HEADLESS")&&getenv("VITART_QUAT_TRACE");if(!on||i>=55)return;
 static unsigned calls;if(stage==0&&i==0)++calls;if(calls>2)return;
 char line[512];snprintf(line,sizeof(line),"QUAT_TRACE call=%u stage=%x i=%u a=%08x b=%08x c=%08x fpscr=%08x s0=%08x q8=%08x,%08x,%08x,%08x q10=%08x,%08x,%08x,%08x q11=%08x,%08x,%08x,%08x q12=%08x,%08x,%08x,%08x",calls,stage,i,a,b,c,ctx->fpscr,ARC_GSB(ctx,0),(uint32_t)ctx->d[16],(uint32_t)(ctx->d[16]>>32),(uint32_t)ctx->d[17],(uint32_t)(ctx->d[17]>>32),(uint32_t)ctx->d[20],(uint32_t)(ctx->d[20]>>32),(uint32_t)ctx->d[21],(uint32_t)(ctx->d[21]>>32),(uint32_t)ctx->d[22],(uint32_t)(ctx->d[22]>>32),(uint32_t)ctx->d[23],(uint32_t)(ctx->d[23]>>32),(uint32_t)ctx->d[24],(uint32_t)(ctx->d[24]>>32),(uint32_t)ctx->d[25],(uint32_t)(ctx->d[25]>>32));arc_platform_log(line);
}
/* FIFA15 zero quaternion recovery: only invalid decoded tracks use the
 * clip's own unanimated/default transform. No global changes to NEON semantics. */
void arc_fifa15_pose_default(arc_ctx* ctx,uint32_t base,uint32_t i) {
 static int enabled=-1;
 if(enabled<0)enabled=getenv("VITART_HEADLESS")&&getenv("VITART_POSE_DEFAULT_FIX");
 if(!enabled)return;
 float q[4];__builtin_memcpy(q,&ctx->d[20],16);
 float norm=0;for(int k=0;k<4;k++)norm+=q[k]*q[k];
 if(norm>1e-12f && __builtin_isfinite(norm))return;
 float def[4];for(int k=0;k<4;k++)def[k]=arc_bitsf(arc_f16_to_f32(ARC_LHU(base+6+2*k),ctx->fpscr));
 float dn=0;for(int k=0;k<4;k++)dn+=def[k]*def[k];
 static unsigned count;
 if(!(dn>1e-12f)||!__builtin_isfinite(dn)){
   if(count++<16){char line[160];snprintf(line,sizeof(line),"POSE_DEFAULT_INVALID i=%u base=%08x q=%08x,%08x,%08x,%08x",i,base,arc_fbits(def[0]),arc_fbits(def[1]),arc_fbits(def[2]),arc_fbits(def[3]));arc_platform_log(line);}
   return;
 }
 float inv=1.0f/__builtin_sqrtf(dn);for(int k=0;k<4;k++)def[k]*=inv;
 __builtin_memcpy(&ctx->d[20],def,16);
 float scale[4],trans[4];for(int k=0;k<3;k++){scale[k]=arc_bitsf(arc_f16_to_f32(ARC_LHU(base+2*k),ctx->fpscr));trans[k]=arc_bitsf(arc_f16_to_f32(ARC_LHU(base+14+2*k),ctx->fpscr));}scale[3]=trans[3]=0;
 if(__builtin_isfinite(scale[0])&&__builtin_isfinite(scale[1])&&__builtin_isfinite(scale[2])&&__builtin_isfinite(trans[0])&&__builtin_isfinite(trans[1])&&__builtin_isfinite(trans[2])){
  __builtin_memcpy(&ctx->d[18],scale,16);__builtin_memcpy(&ctx->d[22],trans,16);
 }
 if(count++<48){char line[192];snprintf(line,sizeof(line),"POSE_DEFAULT_RECOVERED i=%u base=%08x qnorm=%g scale=%g,%g,%g trans=%g,%g,%g",i,base,dn,scale[0],scale[1],scale[2],trans[0],trans[1],trans[2]);arc_platform_log(line);}
}
void arc_trace_anim_source(arc_ctx* ctx,uint32_t tag,uint32_t a,uint32_t b,uint32_t c,uint32_t d,uint32_t caller){
 static int on=-1;if(on<0)on=getenv("VITART_HEADLESS")&&getenv("VITART_ANIM_SOURCE");if(!on)return;
 static unsigned counts[3];if(tag>=3||counts[tag]++>=8)return;
 char line[512];snprintf(line,sizeof(line),"ANIM_SOURCE tag=%u caller=%08x a=%08x b=%08x c=%08x d=%08x s0=%08x s1=%08x",tag,caller,a,b,c,d,ARC_GSB(ctx,0),ARC_GSB(ctx,1));arc_platform_log(line);
 if(tag==1){
  // Packed frame starts 12 bytes after the caller's frame header.
  uint32_t addr[2]={a,b};
  for(int j=0;j<2;j++){if(addr[j]<0x81000000u||addr[j]>0xbffff000u)continue;
    char name[80];snprintf(name,sizeof(name),"anim-source-%u-%d.bin",counts[tag],j);FILE*f=fopen(name,"wb");if(f){fwrite(ARC_P(addr[j]-12),1,512,f);fclose(f);}
    snprintf(line,sizeof(line),"ANIM_SOURCE_DATA sample=%d header=%08x,%08x,%08x words=%08x,%08x,%08x,%08x",j,ARC_LW(addr[j]-12),ARC_LW(addr[j]-8),ARC_LW(addr[j]-4),ARC_LW(addr[j]),ARC_LW(addr[j]+4),ARC_LW(addr[j]+8),ARC_LW(addr[j]+12));arc_platform_log(line);
  }
 }
}
/* Capture sparse skeleton output together with its original input and flags. */
typedef struct {
 uint32_t n,src,bind,remap,parent,flags,output;
 uint32_t prior[512*12];
} sparse_probe;
static _Thread_local sparse_probe sparse;
static int sparse_enabled(void){static int v=-1;if(v<0)v=getenv("VITART_HEADLESS")&&getenv("VITART_SPARSE_CAPTURE");return v;}
void arc_sparse_begin(uint32_t n,uint32_t src,uint32_t bind,uint32_t remap,uint32_t parent,uint32_t flags,uint32_t output){
 if(!sparse_enabled())return;
 sparse.n=0;if(!n||n>512)return;
 sparse.n=n;sparse.src=src;sparse.bind=bind;sparse.remap=remap;sparse.parent=parent;sparse.flags=flags;sparse.output=output;
 __builtin_memcpy(sparse.prior,ARC_P(output),n*48u);
}
void arc_sparse_end(uint32_t output){
 if(!sparse_enabled()||!sparse.n||sparse.output!=output)return;
 unsigned n=sparse.n, skipped=0,bad=0,skipped_bad=0,huge=0;
 for(unsigned i=0;i<n&&i<180;i++){
  unsigned f=ARC_LBU(sparse.flags+i);skipped+=!f;
  float m[12];__builtin_memcpy(m,ARC_P(output+48*i),48);
  int invalid=0,big=0;for(unsigned j=0;j<12;j++){invalid|=!__builtin_isfinite(m[j]);big|=__builtin_isfinite(m[j])&&__builtin_fabsf(m[j])>1000.f;}
  bad+=invalid;huge+=big;skipped_bad+=!f&&(invalid||big);
 }
 static unsigned good_count,bad_count;
 unsigned id;
 if(bad||huge){if(bad_count>=12)return;id=100+bad_count++;}
 else {if(good_count>=2)return;id=good_count++;}
 char path[64];snprintf(path,sizeof(path),"sparse-palette-%03u.bin",id);
 FILE* f=fopen(path,"wb");
 if(f){uint32_t h[]={0x53505231,n,output,sparse.src,sparse.bind,sparse.remap,sparse.parent,sparse.flags};
 fwrite(h,sizeof h,1,f);fwrite(ARC_P(sparse.flags),1,n,f);fwrite(ARC_P(sparse.remap),2,n,f);fwrite(ARC_P(sparse.parent),2,n,f);
 fwrite(ARC_P(sparse.src),64,n,f);fwrite(ARC_P(sparse.bind),64,n,f);fwrite(sparse.prior,48,n,f);fwrite(ARC_P(output),48,n,f);fclose(f);}
 char line[192];snprintf(line,sizeof(line),"SPARSE_CAPTURE id=%u output=%08x n=%u skipped=%u bad=%u huge=%u skipped_bad=%u",id,output,n,skipped,bad,huge,skipped_bad);arc_platform_log(line);
 sparse.n=0;
}
void arc_trace_pose_before_seed(uint32_t count,uint32_t src,uint32_t bind,uint32_t bone,uint32_t parent){
  static unsigned done;
  if(done||!count||count>512||!getenv("VITART_HEADLESS")||!getenv("VITART_POSE_CAPTURE"))return;
  done=1;
  FILE* f=fopen("pose-before-seed.bin","wb");
  if(f){fwrite(&count,4,1,f);fwrite(ARC_P(src),64,count,f);fwrite(ARC_P(bind),64,count,f);
    fwrite(ARC_P(bone),2,count,f);fwrite(ARC_P(parent),2,count,f);fclose(f);}
}
static uint32_t pose_capture_count, pose_capture_source;
__attribute__((noinline)) void arc_trace_bone_step(uint32_t flag, uint32_t bone_ptr, uint32_t parent_ptr, uint32_t cache_out, uint32_t source, uint32_t bind_source, uint32_t cache_base) {
  static uint32_t count;
  uint32_t n = __atomic_fetch_add(&count, 1, __ATOMIC_RELAXED);
  if(n==0 && pose_capture_source==source && pose_capture_count && pose_capture_count<=512 && getenv("VITART_HEADLESS") && getenv("VITART_POSE_CAPTURE")){
    const uint32_t count=pose_capture_count;
    FILE* f=fopen("pose-inputs.bin","wb");
    if(f){fwrite(&count,4,1,f);fwrite(ARC_P(source),64,count,f);fwrite(ARC_P(bind_source),64,count,f);
      fwrite(ARC_P(bone_ptr),2,count,f);fwrite(ARC_P(parent_ptr),2,count,f);fclose(f);}
  }
  if (n >= 96) return;
  int32_t bone = 0x7fffffff, parent = 0x7fffffff;
  __builtin_memcpy(&bone, ARC_P(bone_ptr), 2);
  __builtin_memcpy(&parent, ARC_P(parent_ptr), 2);
  bone = (int16_t)bone; parent = (int16_t)parent;
  if (n < 32u) {
    const uint32_t *a = (const uint32_t *)ARC_P(source);
    const uint32_t *b = (const uint32_t *)ARC_P(bind_source);
    const uint32_t *c = (const uint32_t *)ARC_P(cache_out);
    uint32_t bad_a = 0, bad_b = 0, bad_c = 0;
    for (uint32_t i = 0; i < 16u; ++i) {
      bad_a += ((a[i] & 0x7f800000u) == 0x7f800000u);
      bad_b += ((b[i] & 0x7f800000u) == 0x7f800000u);
      bad_c += ((c[i] & 0x7f800000u) == 0x7f800000u);
    }
    char line[384];
    int len = snprintf(line, sizeof(line), "arc: BONE_INPUT n=%u flag=%u bone=%d parent=%d src=%08x bad=%u [%08x,%08x,%08x,%08x] bind=%08x bad=%u [%08x,%08x,%08x,%08x] out=%08x bad=%u [%08x,%08x,%08x,%08x]\n",
      n, flag, bone, parent, source, bad_a, a[0],a[1],a[2],a[3], bind_source,bad_b,b[0],b[1],b[2],b[3], cache_out,bad_c,c[0],c[1],c[2],c[3]);
    if (len > 0) arc_platform_log(line);
  }
}

__attribute__((noinline)) void arc_trace_matrix_blend(uint32_t src_a, uint32_t src_b, uint32_t dst, uint32_t base, uint32_t index) {
  static uint32_t count;
  uint32_t n = __atomic_fetch_add(&count, 1, __ATOMIC_RELAXED);
  if (n >= 12) return;
  const uint32_t addrs[3] = {src_a, src_b, dst};
  const char *names[3] = {"A", "B", "OUT"};
  for (int j = 0; j < 3; ++j) {
    const uint32_t *p = (const uint32_t *)ARC_P(addrs[j]);
    uint32_t bad = 0, first = 0xffffffffu;
    char vals[192]; size_t used = 0;
    for (int i = 0; i < 16; ++i) {
      uint32_t v = p[i];
      if ((v & 0x7f800000u) == 0x7f800000u) { ++bad; if (first == 0xffffffffu) first = (uint32_t)i; }
      if (i < 8) {
        int z = snprintf(vals + used, sizeof(vals) - used, "%s%08x", i ? "," : "", v);
        if (z > 0 && (size_t)z < sizeof(vals) - used) used += (size_t)z;
      }
    }
    char line[320];
    int len = snprintf(line, sizeof(line), "arc: MATRIX_BLEND n=%u base=%08x idx=%u %s=%08x bad=%u first=%u vals0_7=%s\n", n, base, index, names[j], addrs[j], bad, first, vals);
    if (len > 0) arc_platform_log(line);
  }
}

__attribute__((noinline)) void arc_trace_hierarchy_seed(uint32_t count, uint32_t source, uint32_t cache) {
  static uint32_t calls;
  uint32_t call = __atomic_fetch_add(&calls, 1, __ATOMIC_RELAXED);
  if (call >= 8) return;
  if(call==0){pose_capture_count=count;pose_capture_source=source;}
  const uint32_t ids[] = {0u, 3u, 4u, 11u, 31u, 179u};
  for (unsigned k = 0; k < sizeof(ids) / sizeof(ids[0]); ++k) {
    uint32_t i = ids[k];
    if (i >= count) {
      char line[160];
      int n = snprintf(line, sizeof(line), "arc: HIER_SEED call=%u count=%u src=%08x cache=%08x idx=%u OUT_OF_COUNT\n", call, count, source, cache, i);
      if (n > 0) arc_platform_log(line);
      continue;
    }
    const uint32_t *a = (const uint32_t *)ARC_P(source + i * 64u);
    const uint32_t *b = (const uint32_t *)ARC_P(cache + i * 64u);
    uint32_t bad_a = 0, bad_b = 0;
    for (unsigned j = 0; j < 16; ++j) {
      bad_a += ((a[j] & 0x7f800000u) == 0x7f800000u);
      bad_b += ((b[j] & 0x7f800000u) == 0x7f800000u);
    }
    char line[224];
    int n = snprintf(line, sizeof(line), "arc: HIER_SEED call=%u count=%u idx=%u A=%08x badA=%u A0_3=%08x,%08x,%08x,%08x B=%08x badB=%u B0_3=%08x,%08x,%08x,%08x\n", call, count, i, source + i * 64u, bad_a, a[0], a[1], a[2], a[3], cache + i * 64u, bad_b, b[0], b[1], b[2], b[3]);
    if (n > 0) arc_platform_log(line);
  }
}

static void log_hex(const char *prefix, uint32_t v, const char *suffix) {
  char buf[128];
  unsigned n = 0;
  while (*prefix && n < 80) buf[n++] = *prefix++;
  buf[n++] = '0';
  buf[n++] = 'x';
  for (int s = 28; s >= 0; s -= 4) buf[n++] = "0123456789abcdef"[(v >> s) & 15];
  while (*suffix && n < sizeof(buf) - 1) buf[n++] = *suffix++;
  buf[n] = 0;
  arc_platform_log(buf);
}

void arc_trap(arc_ctx *ctx, uint32_t pc) {
  (void)ctx;
  log_hex("arc: trap (udf/bkpt/bad table index) at ", pc, "\n");
  arc_platform_exit(134);
}

void arc_unimpl(arc_ctx *ctx, uint32_t pc) {
  (void)ctx;
  log_hex("arc: instruction not translated at ", pc, "\n");
  arc_platform_exit(134);
}

/* Tabela direta endereço -> função (índice+1 na arc_func_table, 0 = não traduzido), uma entrada a cada 2 bytes
 * do módulo: montada na primeira chamada indireta. A busca binária abaixo custava ~13 passos com falta de cache
 * em toda chamada por ponteiro (no celular, ~10% da thread do jogo do GoW2). A chave é conferida inteira. */
#ifdef __ANDROID__
#include <stdlib.h>
static uint32_t *disp_tab;
static uint32_t disp_lo, disp_n;

static uint32_t *disp_build(void) {
  uint32_t *t = __atomic_load_n(&disp_tab, __ATOMIC_ACQUIRE);
  if (t || !arc_func_count) return t;
  const uint32_t lo = arc_func_table[0].key & ~1u, hi = arc_func_table[arc_func_count - 1].key;
  const uint32_t n = ((hi - lo) >> 1) + 1;
  t = (uint32_t *)calloc(n, sizeof *t);
  if (!t) return 0;
  for (unsigned i = 0; i < arc_func_count; i++) t[(arc_func_table[i].key - lo) >> 1] = i + 1;
  __atomic_store_n(&disp_lo, lo, __ATOMIC_RELAXED); /* quem perder a corrida grava os mesmos valores */
  __atomic_store_n(&disp_n, n, __ATOMIC_RELAXED);
  uint32_t *nada = 0;
  if (!__atomic_compare_exchange_n(&disp_tab, &nada, t, 0, __ATOMIC_ACQ_REL, __ATOMIC_ACQUIRE)) {
    free(t); /* outra thread montou primeiro (com os mesmos lo e n) */
    return nada;
  }
  return t;
}
#endif

static int hook_n;
static uint32_t hook_alvo[8];
static arc_hook_fn hook_fn[8];
void arc_hook_registra(uint32_t target, arc_hook_fn fn) {
  if (hook_n < 8) hook_alvo[hook_n] = target, hook_fn[hook_n] = fn, hook_n++;
}
static inline void chama(arc_ctx *ctx, uint32_t target, arc_func f) {
  if (hook_n)
    for (int i = 0; i < hook_n; i++)
      if (hook_alvo[i] == target) {
        hook_fn[i](ctx, f);
        return;
      }
  arc_dispatch_call(ctx, target, f);
}

void arc_dispatch(arc_ctx *ctx, uint32_t target, uint32_t from) {
#ifdef __ANDROID__
  const uint32_t *t = disp_build();
  if (t) {
    const uint32_t i = (target - disp_lo) >> 1;
    if (target >= disp_lo && i < disp_n && t[i] && arc_func_table[t[i] - 1].key == target) {
      chama(ctx, target, arc_func_table[t[i] - 1].fn);
      return;
    }
    arc_dispatch_miss(ctx, target, from);
    return;
  }
#endif
  unsigned lo = 0, hi = arc_func_count;
  while (lo < hi) {
    unsigned mid = (lo + hi) / 2;
    uint32_t k = arc_func_table[mid].key;
    if (k == target) {
      chama(ctx, target, arc_func_table[mid].fn);
      return;
    }
    if (k < target) lo = mid + 1;
    else hi = mid;
  }
  arc_dispatch_miss(ctx, target, from);
}

/* Usado pelas plataformas de teste: código sem tradução é erro. */
void arc_dispatch_miss_fatal(arc_ctx *ctx, uint32_t target, uint32_t from) {
  (void)ctx;
  log_hex("arc: indirect branch to unknown code ", target, "");
  log_hex(" from ", from, "\n");
  arc_platform_exit(134);
}

/* ---- VFP helpers ---- */
static int snan_s(uint32_t b) { return (b & 0x7fc00000u) == 0x7f800000u && (b & 0x003fffffu); }
static int nan_s(uint32_t b) { return (b & 0x7fffffffu) > 0x7f800000u; }
static int snan_d(uint64_t b) { return (b & 0x7ff8000000000000ull) == 0x7ff0000000000000ull && (b & 0x0007ffffffffffffull); }
static int nan_d(uint64_t b) { return (b & ~(1ull << 63)) > 0x7ff0000000000000ull; }

float arc_nan_s(float a, float b, int nargs) {
  uint32_t x = arc_fbits(a), y = arc_fbits(b);
  if (snan_s(x)) return arc_bitsf(x | 0x00400000u);
  if (nargs > 1 && snan_s(y)) return arc_bitsf(y | 0x00400000u);
  if (nan_s(x)) return a;
  if (nargs > 1 && nan_s(y)) return b;
  return arc_bitsf(0x7fc00000u);
}

double arc_nan_d(double a, double b, int nargs) {
  uint64_t x = arc_dbits(a), y = arc_dbits(b);
  if (snan_d(x)) return arc_bitsd(x | 0x0008000000000000ull);
  if (nargs > 1 && snan_d(y)) return arc_bitsd(y | 0x0008000000000000ull);
  if (nan_d(x)) return a;
  if (nargs > 1 && nan_d(y)) return b;
  return arc_bitsd(0x7ff8000000000000ull);
}

double arc_cvt_d_s(float a) {
  uint32_t x = arc_fbits(a);
  if (!nan_s(x)) return (double)a;
  return arc_bitsd(((uint64_t)(x >> 31) << 63) | 0x7ff8000000000000ull | ((uint64_t)(x & 0x003fffffu) << 29));
}

float arc_cvt_s_d(double a) {
  uint64_t x = arc_dbits(a);
  if (!nan_d(x)) return (float)a;
  return arc_bitsf((uint32_t)(x >> 63) << 31 | 0x7fc00000u | (uint32_t)((x & 0x0007ffffffffffffull) >> 29));
}

/* rmode: 0 nearest-even, 1 +inf, 2 -inf, 3 zero. NaN -> 0, saturating. */
static double arc_round(double v, unsigned rmode) {
  double t = (double)(int64_t)v; /* |v| < 2^63 guaranteed by callers */
  double frac = v - t;
  switch (rmode & 3) {
    case 0:
      if (frac > 0.5 || (frac == 0.5 && ((int64_t)t & 1))) t += 1;
      else if (frac < -0.5 || (frac == -0.5 && ((int64_t)t & 1))) t -= 1;
      break;
    case 1: if (frac > 0) t += 1; break;
    case 2: if (frac < 0) t -= 1; break;
    default: break;
  }
  return t;
}

uint32_t arc_f2s32(double v, unsigned rmode) {
  if (v != v) return 0;
  if (v >= 2147483648.0) return 0x7fffffffu;
  if (v <= -2147483649.0) return 0x80000000u;
  double r = arc_round(v, rmode);
  if (r > 2147483647.0) return 0x7fffffffu;
  if (r < -2147483648.0) return 0x80000000u;
  return (uint32_t)(int32_t)r;
}

uint32_t arc_f2u32(double v, unsigned rmode) {
  if (v != v || v <= -1.0) return 0;
  if (v >= 4294967296.0) return 0xffffffffu;
  double r = arc_round(v, rmode);
  if (r < 0) return 0;
  if (r > 4294967295.0) return 0xffffffffu;
  return (uint32_t)r;
}

uint32_t arc_f2s16(double v, unsigned rmode) {
  if (v != v) return 0;
  double r = v >= 32768.0 ? 32767.0 : v <= -32769.0 ? -32768.0 : arc_round(v, rmode);
  if (r > 32767.0) r = 32767.0;
  if (r < -32768.0) r = -32768.0;
  return (uint32_t)(int32_t)r;
}

uint32_t arc_f2u16(double v, unsigned rmode) {
  if (v != v || v <= -1.0) return 0;
  double r = v >= 65536.0 ? 65535.0 : arc_round(v, rmode);
  if (r < 0) r = 0;
  if (r > 65535.0) r = 65535.0;
  return (uint32_t)r;
}

uint32_t arc_vcmp_flags(double a, double b) {
  if (a != a || b != b) return 0x30000000u; /* C V */
  if (a == b) return 0x60000000u;           /* Z C */
  if (a < b) return 0x80000000u;            /* N */
  return 0x20000000u;                       /* C */
}

/* One line per instruction: pc r0..r14 nzcv fpscr d0..d31 (hex). */
void arc_trace_insn(arc_ctx *ctx, uint32_t pc) {
  static const char hx[] = "0123456789abcdef";
  char buf[2 + 9 * 18 + 17 * 32 + 2];
  unsigned n = 0;
  uint32_t v[18];
  v[0] = pc;
  for (int i = 0; i < 15; i++) v[1 + i] = ctx->r[i];
  v[16] = ctx->n << 31 | ctx->z << 30 | ctx->c << 29 | ctx->v << 28;
  v[17] = ctx->fpscr;
  buf[n++] = 'T';
  for (int i = 0; i < 18; i++) {
    buf[n++] = ' ';
    for (int s = 28; s >= 0; s -= 4) buf[n++] = hx[(v[i] >> s) & 15];
  }
  for (int i = 0; i < 32; i++) {
    buf[n++] = ' ';
    for (int s = 60; s >= 0; s -= 4) buf[n++] = hx[(ctx->d[i] >> s) & 15];
  }
  buf[n++] = '\n';
  buf[n] = 0;
  arc_platform_log(buf);
}

/* ---- NEON reciprocal estimates (ARMv7 ARM pseudocode, 8-bit tables) ---- */
static int recip_est(int q) { /* q in 256..511 */
  double r = 1.0 / (((double)q + 0.5) / 512.0);
  return (int)(256.0 * r + 0.5);
}
static int rsqrt_est(int q, int lowrange) {
  double r = lowrange ? 1.0 / __builtin_sqrt(((double)q + 0.5) / 512.0) : 1.0 / __builtin_sqrt(((double)q + 0.5) / 256.0);
  return (int)(256.0 * r + 0.5);
}

float arc_recpe(float xf) {
  uint32_t op = arc_fbits(arc_nftz(xf)), sign = op & 0x80000000u, exp = (op >> 23) & 0xff;
  if ((op & 0x7fffffffu) > 0x7f800000u) return arc_bitsf(0x7fc00000u);
  if (exp == 0xff) return arc_bitsf(sign);
  if (exp == 0) return arc_bitsf(sign | 0x7f800000u);
  if (exp >= 253) return arc_bitsf(sign);
  int s = recip_est(256 + ((op & 0x7fffff) >> 15));
  return arc_bitsf(sign | ((253 - exp) << 23) | ((uint32_t)(s - 256) << 15));
}

float arc_rsqrte(float xf) {
  uint32_t op = arc_fbits(arc_nftz(xf)), exp = (op >> 23) & 0xff;
  if ((op & 0x7fffffffu) > 0x7f800000u) return arc_bitsf(0x7fc00000u);
  if ((op & 0x7fffffffu) == 0) return arc_bitsf((op & 0x80000000u) | 0x7f800000u);
  if (op & 0x80000000u) return arc_bitsf(0x7fc00000u);
  if (exp == 0xff) return arc_bitsf(0);
  /* even exponent: significand scaled to [0.5,1) (q/256); odd: [0.25,0.5) (q/512) */
  int s = rsqrt_est(128 + (int)((op & 0x7fffff) >> 16), (int)(exp & 1));
  return arc_bitsf(((uint32_t)((380 - exp) / 2) << 23) | ((uint32_t)(s - 256) << 15));
}

uint32_t arc_recpe_u32(uint32_t x) {
  if (!(x & 0x80000000u)) return 0xffffffffu;
  return 0x80000000u | ((uint32_t)(recip_est((int)(x >> 23)) - 256) << 23);
}

uint32_t arc_rsqrte_u32(uint32_t x) {
  if (!(x & 0xc0000000u)) return 0xffffffffu;
  int s = (x & 0x80000000u) ? rsqrt_est((int)(x >> 24), 0) : rsqrt_est((int)(x >> 23), 1);
  return 0x80000000u | ((uint32_t)(s - 256) << 23);
}

float arc_recps(float a, float b) {
  a = arc_nftz(a), b = arc_nftz(b);
  if (a != a || b != b) return arc_bitsf(0x7fc00000u);
  if ((__builtin_isinf(a) && b == 0) || (__builtin_isinf(b) && a == 0)) return 2.0f;
  return arc_nfix(2.0f - arc_nfix(a * b));
}

float arc_rsqrts(float a, float b) {
  a = arc_nftz(a), b = arc_nftz(b);
  if (a != a || b != b) return arc_bitsf(0x7fc00000u);
  if ((__builtin_isinf(a) && b == 0) || (__builtin_isinf(b) && a == 0)) return 1.5f;
  return arc_nfix(arc_nfix(3.0f - arc_nfix(a * b)) / 2.0f);
}

uint64_t arc_nshl(uint64_t x, int8_t sh, int n, int is_signed, int rounding, int saturating) {
  __int128 v = is_signed ? (__int128)(int64_t)(x << (64 - n)) >> (64 - n) : (__int128)(x & (n == 64 ? ~0ull : (1ull << n) - 1));
  __int128 r;
  if (sh >= 0) {
    r = sh >= 64 ? (v ? (v < 0 ? -((__int128)1 << 100) : ((__int128)1 << 100)) : 0) : v << sh;
  } else {
    int s = -sh;
    if (rounding) r = s > 64 ? 0 : (v + ((__int128)1 << (s - 1))) >> s;
    else r = s >= 64 ? (v < 0 ? -1 : 0) : v >> s;
  }
  if (saturating) {
    __int128 lo = is_signed ? -((__int128)1 << (n - 1)) : 0;
    __int128 hi = is_signed ? ((__int128)1 << (n - 1)) - 1 : (((__int128)1 << n) - 1);
    if (r < lo) r = lo;
    if (r > hi) r = hi;
  }
  return (uint64_t)r;
}

int arc_run(void) {
  arc_mem = arc_platform_reserve_4g();
  if (!arc_mem) {
    arc_platform_log("arc: cannot reserve guest address space\n");
    return 1;
  }
  for (unsigned s = 0; s < arc_segment_count; s++) {
    const arc_segment *seg = &arc_segments[s];
    for (uint32_t i = 0; i < seg->filesz; i++) arc_mem[seg->vaddr + i] = seg->data[i];
  }
  arc_ctx *ctx = &main_ctx;
  ctx->r[13] = 0xE0000000u - 0x1000u;
  arc_platform_initial_state(ctx);
  arc_dispatch(ctx, arc_entry, 0);
  arc_platform_log("arc: entry returned\n");
  return (int)ctx->r[0];
}

/* ---- meia precisão (VCVTB/VCVTT), pseudocódigo FPConvert do ARMv7 ----
 * FPSCR: AHP = bit 26 (formato alternativo: sem Inf/NaN, expoente 31 é normal), DN = 25,
 * FZ = 24 (zera entradas de precisão simples denormais), RMode = 23:22 (0 RN, 1 RP, 2 RM, 3 RZ). */
uint32_t arc_f16_to_f32(uint32_t h, uint32_t fpscr) {
  uint32_t sign = (h & 0x8000u) << 16, e = (h >> 10) & 0x1f, m = h & 0x3ff;
  int ahp = (fpscr >> 26) & 1, dn = (fpscr >> 25) & 1;
  if (e == 0x1f && !ahp) {
    if (m == 0) return sign | 0x7f800000u;
    if (dn) return 0x7fc00000u;
    return sign | 0x7fc00000u | (m << 13); /* sNaN vira qNaN, carga preservada */
  }
  if (e == 0) {
    if (m == 0) return sign;
    int sh = 0; /* denormal de meia precisão: sempre normal em simples */
    while (!(m & 0x400)) { m <<= 1; sh++; }
    return sign | ((uint32_t)(127 - 15 + 1 - sh) << 23) | ((m & 0x3ff) << 13);
  }
  return sign | ((e + 127 - 15) << 23) | (m << 13);
}

uint32_t arc_f32_to_f16(uint32_t f, uint32_t fpscr) {
  uint32_t sign = (f >> 16) & 0x8000u, e = (f >> 23) & 0xff, m = f & 0x7fffff;
  int ahp = (fpscr >> 26) & 1, dn = (fpscr >> 25) & 1, fz = (fpscr >> 24) & 1, rmode = (fpscr >> 22) & 3;
  if (e == 0xff) {
    if (m) { /* NaN */
      if (ahp) return sign; /* FPZero(sign): o oráculo confirma -0 para NaN negativo */
      if (dn) return 0x7e00u;
      return sign | 0x7e00u | (m >> 13);
    }
    return ahp ? (sign | 0x7fffu) : (sign | 0x7c00u);
  }
  if (e == 0 && (m == 0 || fz)) return sign;
  uint32_t mant;
  int exp;
  if (e == 0) { /* denormal de simples: normaliza */
    mant = m; exp = -126;
    while (!(mant & 0x800000u)) { mant <<= 1; exp--; }
  } else {
    mant = m | 0x800000u; exp = (int)e - 127;
  }
  int shift = exp >= -14 ? 13 : 13 + (-14 - exp);
  if (shift > 31) shift = 31;
  uint32_t q = mant >> shift, rem = mant & ((1u << shift) - 1), half = 1u << (shift - 1);
  int inc = 0;
  switch (rmode) {
    case 0: inc = rem > half || (rem == half && (q & 1)); break;
    case 1: inc = rem && !sign; break;
    case 2: inc = rem && sign; break;
    default: break;
  }
  q += inc;
  uint32_t r = exp >= -14 ? ((uint32_t)(exp + 15) << 10) + (q - 0x400u) : q; /* o vai-um sobe no expoente */
  if (ahp) return sign | (r > 0x7fffu ? 0x7fffu : r);
  if (r >= 0x7c00u) { /* estouro: conforme o modo de arredondamento */
    int to_inf = rmode == 0 || (rmode == 1 && !sign) || (rmode == 2 && sign);
    return sign | (to_inf ? 0x7c00u : 0x7bffu);
  }
  return sign | r;
}

__attribute__((noinline)) void arc_trace_skin_matrices(uint32_t tag, uint32_t base, uint32_t count, uint32_t stride, uint32_t words) {
  static int enabled=-1; if(enabled<0)enabled=getenv("VITART_SKIN_VERBOSE")!=0; if(!enabled)return;
  uint32_t bad = 0, first = 0xffffffffu, finite = 0;
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t *p = (const uint32_t *)ARC_P(base + i * stride);
    uint32_t row_bad = 0;
    for (uint32_t j = 0; j < words; ++j) {
      uint32_t v = p[j];
      row_bad += ((v & 0x7f800000u) == 0x7f800000u);
    }
    if (row_bad) { ++bad; if (first == 0xffffffffu) first = i; }
    else ++finite;
    if (row_bad && bad <= 12) {
      char line[192];
      int n = snprintf(line, sizeof(line), "arc: SKIN_MATRIX_BAD tag=%u index=%u addr=%08x bad_words=%u first4=%08x,%08x,%08x,%08x\n", tag, i, base+i*stride, row_bad, p[0], p[1], p[2], p[3]);
      if (n > 0) arc_platform_log(line);
    }
  }
  char line[160];
  int n = snprintf(line, sizeof(line), "arc: SKIN_MATRIX_SCAN tag=%u base=%08x count=%u stride=%u words=%u finite=%u bad=%u first_bad=%u\n", tag, base, count, stride, words, finite, bad, first);
  if (n > 0) arc_platform_log(line);
}

__attribute__((noinline)) void arc_trace_skin_matrix_step(uint32_t index, uint32_t flag, uint32_t addr) {
  static int enabled=-1; if(enabled<0)enabled=getenv("VITART_SKIN_VERBOSE")!=0; if(!enabled)return;
  if (index >= 48u) return;
  const uint32_t *p = (const uint32_t *)ARC_P(addr);
  uint32_t bad = 0;
  for (uint32_t i = 0; i < 12u; ++i) bad += ((p[i] & 0x7f800000u) == 0x7f800000u);
  char line[256];
  int n = snprintf(line, sizeof(line), "arc: SKIN_MATRIX_STEP i=%u flag=%u addr=%08x bad=%u words=%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x,%08x\n",
    index, flag, addr, bad, p[0],p[1],p[2],p[3],p[4],p[5],p[6],p[7],p[8],p[9],p[10],p[11]);
  if (n > 0) arc_platform_log(line);
}

__attribute__((noinline)) void arc_trace_transform_store(uint32_t tag, uint32_t dst, uint32_t bytes) {
  static uint32_t count;
  uint32_t n = __atomic_fetch_add(&count, 1, __ATOMIC_RELAXED);
  if (n >= 48) return;
  const uint32_t *p = (const uint32_t *)ARC_P(dst);
  char vals[192]; size_t used = 0;
  uint32_t words = bytes / 4u; if (words > 12) words = 12;
  for (uint32_t i = 0; i < words; ++i) {
    int z = snprintf(vals + used, sizeof(vals) - used, "%s%08x", i ? "," : "", p[i]);
    if (z > 0 && (size_t)z < sizeof(vals) - used) used += (size_t)z;
  }
  char line[320];
  int len = snprintf(line, sizeof(line), "arc: TRANSFORM_STORE n=%u tag=%u dst=%08x bytes=%u vals=%s\n", n, tag, dst, bytes, vals);
  if (len > 0) arc_platform_log(line);
}