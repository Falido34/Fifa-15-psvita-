#include "arc_host.h"
#include <dlfcn.h>
#include <cstdio>
#include <cstdlib>

struct GuestNonlocalTransfer {};
using BindFn = int (*)(const arc_host_api *, uint8_t *);
using RunFn = int (*)(arc_ctx *);

static void ret_mismatch(arc_ctx *ctx, uint32_t expected) {
    if (ctx->r[15] != 0x8107a583u || expected != 0x81004751u) std::abort();
    throw GuestNonlocalTransfer{};
}
static void dispatch_call(arc_ctx *ctx, uint32_t target, arc_func fn) {
    if (target != 0x8107a573u) std::abort();
    try { fn(ctx); }
    catch (const GuestNonlocalTransfer &) { return; }
}

int main(int argc, char **argv) {
    if (argc != 2) return 2;
    void *module = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
    if (!module) { std::fprintf(stderr, "%s\n", dlerror()); return 3; }
    auto bind = reinterpret_cast<BindFn>(dlsym(module, "arc_bind"));
    auto run = reinterpret_cast<RunFn>(dlsym(module, "nonlocal_dispatch_test_run"));
    if (!bind || !run) return 4;
    arc_host_api api{};
    api.abi = ARC_HOST_ABI;
    api.ret_mismatch = ret_mismatch;
    api.dispatch_call = dispatch_call;
    if (bind(&api, nullptr) != 0) return 5;
    arc_ctx ctx{};
    if (run(&ctx) != 0 || ctx.r[0] != 0x51u || ctx.r[15] != 0x8107a583u) return 6;
    std::puts("nonlocal dispatch continuation: PASS");
    dlclose(module);
    return 0;
}