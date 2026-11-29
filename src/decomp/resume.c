#include "decomp/resume.h"
#include "port/runtime.h"

bool nc_native_resume(CPUState *c, u32 pc) {
    if (nc_active_module() != NC_MOD_PSX2)
        return false;
    return nc_psx2_resume_8006E38C(c, pc) || nc_psx2_resume_8001A304(c, pc);
}
