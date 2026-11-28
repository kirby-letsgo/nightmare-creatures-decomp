#ifndef NC_DECOMP_PSX2_SPU_H
#define NC_DECOMP_PSX2_SPU_H

#include "port/recomp.h"

/* PSX2.EXE (the game): Psy-Q libspu and the libsnd wrappers around it (src/decomp/psx2_spu.c). */

/* The SPU driver core CREDITS.EXE also links (spu_driver.h, spu_common_attr.h). */
bool nc_psx2_spu_init(CPUState *c);            /* _spu_init */
bool nc_psx2_spu_write_by_io(CPUState *c);     /* _spu_writeByIO */
bool nc_psx2_spu_transfer(CPUState *c);        /* _spu_t */
bool nc_psx2_spu_set_common_attr(CPUState *c); /* SpuSetCommonAttr */

bool nc_psx2_spu_set_transfer_mode(CPUState *c);     /* SpuSetTransferMode */
bool nc_psx2_spu_set_transfer_start(CPUState *c);    /* SpuSetTransferStartAddr */
bool nc_psx2_spu_is_transfer_completed(CPUState *c); /* SpuIsTransferCompleted */
bool nc_psx2_spu_read(CPUState *c);                  /* SpuRead */
bool nc_psx2_spu_set_mute(CPUState *c);              /* SpuSetMute */
bool nc_psx2_spu_set_key(CPUState *c);               /* SpuSetKey */
bool nc_psx2_spu_get_key_status(CPUState *c);        /* SpuGetKeyStatus */
bool nc_psx2_spu_note_to_pitch(CPUState *c);         /* _spu_note2pitch */
bool nc_psx2_spu_pitch_to_note(CPUState *c);         /* _spu_pitch2note */
bool nc_psx2_spu_set_voice_attr(CPUState *c);        /* SpuSetVoiceAttr */
bool nc_psx2_spu_init_malloc(CPUState *c);           /* SpuInitMalloc */
bool nc_psx2_spu_malloc(CPUState *c);                /* SpuMalloc */
bool nc_psx2_spu_collect_garbage(CPUState *c);       /* _spu_gcSPU */

bool nc_psx2_snd_set_mute(CPUState *c);                          /* SsSetMute */
bool nc_psx2_snd_mute_wrapper(CPUState *c, u32 entry, u32 mute); /* SsSetMute(mute) */

#endif
