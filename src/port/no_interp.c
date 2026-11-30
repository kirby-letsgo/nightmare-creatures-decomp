/* Release builds without the MIPS interpreter (NC_NO_INTERPRETER): every guest routine the game
 * reaches runs as handwritten C from src/decomp. The interpreter's entry points remain for the
 * code that calls them, but each one only follows native code and stops the game with an error
 * when there is none. */
#include "port/interp.h"
#include "port/runtime.h"
#include "port/shadow.h"

static _Noreturn void no_native(u32 pc) {
    if (nc_shadow_reference)
        NC_FATAL("shadow mode needs a build with the interpreter");
    NC_FATAL("no native code for 0x%08X (module %d); this build has no interpreter", pc,
             (int)nc_active_module());
}

/* Reached when no native routine exists for addr or the routine declined. */
void interp_call(CPUState *c, u32 addr) {
    (void)c;
    no_native(addr);
}

/* A restored jump context resumes at a native entry (the interrupt hooks' setjmp sites). Follow
 * native returns until the calling frame's return boundary. */
void interp_continue_call(CPUState *c, u32 pc, u32 return_pc, u32 return_sp) {
    for (;;) {
        if (pc == return_pc && c->r[29] == return_sp)
            return;
        NcFunc fn = nc_lookup(pc);
        if (fn == NULL)
            no_native(pc);
        fn(c);
        pc = c->r[31];
    }
}

/* exe_resume has already followed every frame with a native resume point. */
void interp_resume_exe(CPUState *c, u32 pc) {
    (void)c;
    no_native(pc);
}
