#include "arc.h"
#include "arc_host.h"
#include <stdint.h>

uint8_t *arc_mem;
const arc_func_entry arc_func_table[1] = {{0}};
const unsigned arc_func_count = 0;
const arc_segment arc_segments[1] = {{0}};
const unsigned arc_segment_count = 0;
const uint32_t arc_entry = 0;
const arc_module_info arc_module = {0};
void arc_hook_registra(uint32_t target, arc_hook_fn fn) { (void)target; (void)fn; }

static void guest_nonlocal_callee(arc_ctx *ctx) {
    ctx->r[15] = 0x8107a583u;
    arc_ret_mismatch(ctx, 0x81004751u);
}

__attribute__((visibility("default")))
int nonlocal_dispatch_test_run(arc_ctx *ctx) {
    ctx->r[14] = 0x8107a583u;
    arc_dispatch_call(ctx, 0x8107a573u, guest_nonlocal_callee);
    if (ctx->r[15] != ctx->r[14])
        arc_ret_mismatch(ctx, ctx->r[14]);
    ctx->r[0] = 0x51u;
    return 0;
}