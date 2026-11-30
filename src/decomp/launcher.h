#ifndef NC_DECOMP_LAUNCHER_H
#define NC_DECOMP_LAUNCHER_H

#include "port/recomp.h"

bool nc_launcher_format_output(CPUState *c);
bool nc_launcher_convert_case(CPUState *c, bool upper);
bool nc_launcher_switch_stack(CPUState *c);
bool nc_launcher_initialize_cd_driver(CPUState *c);
bool nc_launcher_get_cd_interrupt(CPUState *c);
bool nc_launcher_write_cd_command(CPUState *c);
bool nc_launcher_sync_cd_command(CPUState *c);
bool nc_launcher_wait_cd_ready(CPUState *c);
bool nc_launcher_sync_cd_dma(CPUState *c);
bool nc_launcher_startup(CPUState *c);
bool nc_launcher_run_modules(CPUState *c);
bool nc_launcher_init_shared_record(CPUState *c);
bool nc_launcher_global_callbacks(CPUState *c, bool constructors);

bool nc_launcher_dispatch_interrupts(CPUState *c);
bool nc_launcher_set_interrupt_handler(CPUState *c);
bool nc_launcher_start_interrupts(CPUState *c);
bool nc_launcher_resume_interrupt_start(CPUState *c);
bool nc_launcher_stop_interrupts(CPUState *c);
bool nc_launcher_restart_interrupts(CPUState *c);
bool nc_launcher_dispatch_dma_interrupt(CPUState *c);
bool nc_launcher_start_dma(CPUState *c);
bool nc_launcher_start_vsync(CPUState *c);
bool nc_launcher_dispatch_vblank(CPUState *c);
bool nc_launcher_clear_irq_words(CPUState *c);

bool nc_launcher_cd_control(CPUState *c);
bool nc_launcher_cd_control_f(CPUState *c);
bool nc_launcher_cd_control_b(CPUState *c);
bool nc_launcher_cd_init(CPUState *c);
bool nc_launcher_handle_cd_read(CPUState *c);
bool nc_launcher_cd_read_retry(CPUState *c);
bool nc_launcher_cd_read(CPUState *c);
bool nc_launcher_cd_read_sync(CPUState *c);
bool nc_launcher_cd_interrupt_callback(CPUState *c);
bool nc_launcher_cd_init_interrupt(CPUState *c);

bool nc_launcher_vsync(CPUState *c);
bool nc_launcher_wait_vblank(CPUState *c);

bool nc_launcher_bios_service(CPUState *c, u32 table, u32 service);
bool nc_launcher_critical_section(CPUState *c, u32 selector);
bool nc_launcher_driver_callback(CPUState *c, u32 offset, u32 resume, bool vsync_slot_zero);
bool nc_launcher_cd_callback(CPUState *c, u32 address);

#endif
