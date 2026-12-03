#ifdef __ANDROID__
#include "port/android_pad.h"
#endif
#include "port/disc.h"
#include "port/exe.h"
#include "port/game_vars.h"
#include "port/hw/gpu.h"
#include "port/hw/hw.h"
#include "port/hw/spu.h"
#include "port/input.h"
#include "port/memcard.h"
#include "port/platform.h"
#include "port/replay.h"
#include "port/runtime.h"
#include "port/savestate.h"
#include "port/settings.h"
#include "port/shadow.h"
#include "port/ui/menu.h"
#ifdef NC_NATIVE_RESUME
#include "decomp/resume.h"
#endif

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Native PS1 resolution; the window starts at 3x. */
#define PSX_WIDTH 320
#define PSX_HEIGHT 240

#ifndef NC_VERSION
#define NC_VERSION "dev"
#endif

#define DEFAULT_DISC "roms/Nightmare Creatures.chd"
#define BOOT_EXE "cdrom:\\SLUS_005.82;1"
#define BOOT_STACK 0x801FFF00u /* SYSTEM.CNF STACK */

static SDL_Window *window;
static SDL_Renderer *renderer;
static SDL_Texture *screen;
static u32 screen_w, screen_h;
static u32 *screen_pixels;
static Uint64 last_frame_ns;
static SDL_AudioStream *audio;
static bool menu_requested;
static bool headless; /* NC_HEADLESS=1: no window, no audio device, unpaced (automated runs) */

/* --- input -------------------------------------------------------------------------------- */

/* Testing aid: NC_PRESS_START=N taps Start for a few frames every N frames (skips movies,
 * advances menus) so later parts of the game can be reached unattended. */
static u16 scripted_input(void) {
    static int every = -1;
    static unsigned frame;
    if (every < 0) {
        const char *env = SDL_getenv("NC_PRESS_START");
        every = env ? SDL_atoi(env) : 0;
    }
    if (every <= 0) {
        return 0;
    }
    return (++frame % (unsigned)every) < 4 ? PAD_START : 0;
}

/* Debugging aid: NC_RAMDUMP=N writes main RAM to build/ram/frame_XXXXX.bin every N frames
 * (for locating game variables by comparing snapshots). */
static void dump_ram(void) {
    static int every = -1;
    static unsigned frame;
    if (every < 0) {
        const char *env = SDL_getenv("NC_RAMDUMP");
        every = env ? SDL_atoi(env) : 0;
        if (every > 0) {
            SDL_CreateDirectory("build/ram");
        }
    }
    static int from = -1;
    if (from < 0) {
        const char *env = SDL_getenv("NC_RAMDUMP_FROM");
        from = env ? SDL_atoi(env) : 0;
    }
    if (every <= 0 || ++frame % (unsigned)every != 0 || frame < (unsigned)from) {
        return;
    }
    char path[64];
    SDL_snprintf(path, sizeof path, "build/ram/frame_%05u.bin", frame);
    SDL_SaveFile(path, nc_ram, RAM_SIZE);
}

/* Debugging aid: NC_KILL_PLAYER_AT=N sets the player's health to 0 at frame N (to look at the
 * death sequence). */
static void kill_player(void) {
    static long at = -1;
    static unsigned frame;
    if (at < 0) {
        const char *env = SDL_getenv("NC_KILL_PLAYER_AT");
        at = env ? SDL_atoi(env) : 0;
    }
    const u32 player = MEM_R32(ADDR_PLAYER_ACTOR);
    if (at > 0 && ++frame == (unsigned)at && player != 0) {
        MEM_W16(player + ACTOR_HEALTH_OFFSET, 0);
    }
}

/* --- video -------------------------------------------------------------------------------- */

/* Debugging aid: NC_SHOT_EVERY=N saves the display area to build/shots/ every N frames. */
static void save_debug_shot(const GpuDisplay *d) {
    static int every = -1;
    static unsigned frame;
    if (every < 0) {
        const char *env = SDL_getenv("NC_SHOT_EVERY");
        every = env ? SDL_atoi(env) : 0;
        if (every > 0) {
            SDL_CreateDirectory("build/shots");
        }
    }
    if (every <= 0 || ++frame % (unsigned)every != 0) {
        return;
    }
    int w = (int)(d->width * d->scale), h = (int)(d->height * d->scale);
    SDL_Surface *surf = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_ABGR8888, screen_pixels, w * 4);
    if (surf != NULL) {
        char path[64];
        SDL_snprintf(path, sizeof path, "build/shots/frame_%05u.bmp", frame);
        SDL_SaveBMP(surf, path);
        SDL_DestroySurface(surf);
    }
}

/* Converts the PS1 display area into the screen texture. */
static void update_screen(void) {
    GpuDisplay d;
    gpu_display_info(&d);
    if (!d.enabled || d.width == 0 || d.height == 0) {
        screen_w = screen_h = 0;
        return;
    }
    u32 w = d.width * d.scale, h = d.height * d.scale;
    if (screen == NULL || w != screen_w || h != screen_h) {
        SDL_DestroyTexture(screen);
        free(screen_pixels);
        screen = SDL_CreateTexture(renderer, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_STREAMING,
                                   (int)w, (int)h);
        screen_pixels = malloc((size_t)w * h * 4);
        screen_w = w;
        screen_h = h;
    }
    gpu_display_rgba(screen_pixels, &d);
    SDL_UpdateTexture(screen, NULL, screen_pixels, (int)(w * 4));
    save_debug_shot(&d);
}

/* Small overlay text in the top-left corner, on line `line`. SDL's debug font is 8x8 pixels:
 * scale it with the output so it stays readable (about 1/40 of the screen height), with a dark
 * backing for contrast. */
static void draw_overlay_text(const char *text, int line) {
    int ww, wh;
    SDL_GetRenderOutputSize(renderer, &ww, &wh);
    float scale = (float)wh / 320.0f;
    scale = scale < 1.0f ? 1.0f : scale;
    float y = 4.0f + (float)line * 20.0f;
    SDL_SetRenderScale(renderer, scale, scale);
    SDL_FRect bg = {4, y, 8.0f * (float)SDL_strlen(text) + 8, 16};
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 160);
    SDL_RenderFillRect(renderer, &bg);
    SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);
    SDL_RenderDebugText(renderer, 8, y + 4, text);
    SDL_SetRenderScale(renderer, 1.0f, 1.0f);
}

static unsigned fps_shown;

/* Draws the last game frame letterboxed to 4:3, or 16:9 in widescreen mode when the frame
 * contains 3D (still pictures such as level intro cards, and movies, stay 4:3). Also used
 * behind the pause menu. */
static void draw_game(void) {
    SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);
    SDL_RenderClear(renderer);
    if (screen != NULL && screen_w > 0) {
        SDL_SetTextureScaleMode(screen, settings.filter == FILTER_BILINEAR ? SDL_SCALEMODE_LINEAR
                                                                           : SDL_SCALEMODE_NEAREST);
        int ww, wh;
        SDL_GetRenderOutputSize(renderer, &ww, &wh);
        GpuDisplay d;
        gpu_display_info(&d);
        bool wide = settings.widescreen && !d.rgb24 && gpu_frame_has_3d();
        static int last_wide = -1;
        if (wide != last_wide) {
            NC_LOG("display: %s (vblank %u)", wide ? "16:9" : "4:3", nc_frame_count);
            last_wide = wide;
        }
        float aw = wide ? 16.0f : 4.0f;
        float ah = wide ? 9.0f : 3.0f;
        float scale = (float)wh / ah < (float)ww / aw ? (float)wh / ah : (float)ww / aw;
        SDL_FRect dst = {((float)ww - scale * aw) / 2.0f, ((float)wh - scale * ah) / 2.0f,
                         scale * aw, scale * ah};
        SDL_RenderTexture(renderer, screen, NULL, &dst);
    }
    if (settings.show_fps) {
        char text[32];
        SDL_snprintf(text, sizeof text, "%u fps", fps_shown);
        draw_overlay_text(text, 0);
    }
    const char *state_msg = savestate_message();
    if (state_msg != NULL) {
        draw_overlay_text(state_msg, settings.show_fps ? 1 : 0);
    }
}

/* Counts the game's own frames (display buffer flips) per second. NC_FPS=1 also logs them. */
static void update_fps(void) {
    static int log_enabled = -1;
    static unsigned vblanks;
    static u32 last_flips;
    static Uint64 last_ns;
    if (log_enabled < 0) {
        log_enabled = SDL_getenv("NC_FPS") != NULL;
        last_ns = SDL_GetTicksNS();
    }
    if (++vblanks % 60 != 0) {
        return;
    }
    Uint64 now = SDL_GetTicksNS();
    u32 flips = gpu_flip_count();
    fps_shown = flips - last_flips;
    if (log_enabled) {
        NC_LOG("fps: game %u, vblank %.1f", fps_shown, 60.0e9 / (double)(now - last_ns));
    }
    last_flips = flips;
    last_ns = now;
}

/* --- audio -------------------------------------------------------------------------------- */

/* Debugging aid: NC_WAV=path records the audio output to a 16-bit stereo WAV file. */
static void record_wav(const s16 *samples, int bytes) {
    static SDL_IOStream *wav;
    static int state = -1;
    static Uint32 data_bytes;
    if (state < 0) {
        const char *path = SDL_getenv("NC_WAV");
        wav = path ? SDL_IOFromFile(path, "wb") : NULL;
        state = wav != NULL;
        if (wav != NULL) {
            Uint8 header[44] = {0};
            SDL_WriteIO(wav, header, sizeof header); /* filled in as data arrives */
        }
    }
    if (!state) {
        return;
    }
    SDL_WriteIO(wav, samples, (size_t)bytes);
    data_bytes += (Uint32)bytes;
    /* Rewrite the header each time so the file is valid even if the game is killed. */
    Sint64 end = SDL_TellIO(wav);
    SDL_SeekIO(wav, 0, SDL_IO_SEEK_SET);
    SDL_WriteIO(wav, "RIFF", 4);
    SDL_WriteU32LE(wav, 36 + data_bytes);
    SDL_WriteIO(wav, "WAVEfmt ", 8);
    SDL_WriteU32LE(wav, 16);
    SDL_WriteU16LE(wav, 1);
    SDL_WriteU16LE(wav, 2);
    SDL_WriteU32LE(wav, SPU_RATE);
    SDL_WriteU32LE(wav, SPU_RATE * 4);
    SDL_WriteU16LE(wav, 4);
    SDL_WriteU16LE(wav, 16);
    SDL_WriteIO(wav, "data", 4);
    SDL_WriteU32LE(wav, data_bytes);
    SDL_SeekIO(wav, end, SDL_IO_SEEK_SET);
}

/* Fast forward (hold the hotkey, Tab by default): the game runs this many times faster. */
enum { FAST_FORWARD_SPEED = 4 };
static bool fast_forward;

/* Renders one frame of audio (44100 / 60 samples) and queues it for the device; while fast
 * forwarding the sound is rendered (the SPU keeps its state) but not played. */
static void output_audio(void) {
    enum { FRAME_SAMPLES = SPU_RATE / 60 };
    static s16 buf[FRAME_SAMPLES * 2];
    spu_render(buf, FRAME_SAMPLES);
    record_wav(buf, (int)sizeof buf);
    if (audio != NULL && !fast_forward) {
        SDL_PutAudioStreamData(audio, buf, (int)sizeof buf);
    }
}

/* Paces emulation to real time. With audio, the sound card's clock is the master: we wait
 * while more than a few frames of audio are queued, so the queue never overflows (no dropped
 * audio) and never drifts against video. Without audio, absolute 60 Hz deadlines are used. */
static void pace(void) {
    const Uint64 frame_ns = 1000000000ull / 60;
    if (headless) {
        return;
    }
    if (fast_forward) {
        last_frame_ns += frame_ns / FAST_FORWARD_SPEED;
        Uint64 now = SDL_GetTicksNS();
        if (now < last_frame_ns) {
            SDL_DelayPrecise(last_frame_ns - now);
        } else if (now - last_frame_ns > 4 * frame_ns) {
            last_frame_ns = now;
        }
        return;
    }
    if (audio != NULL) {
        enum { TARGET_BYTES = (SPU_RATE / 60) * 4 * 3 }; /* ~50 ms */
        /* Bounded wait: if the device stops consuming (output switched, Bluetooth asleep),
         * fall back to wall-clock pacing instead of freezing. */
        Uint64 start = SDL_GetTicksNS();
        while (SDL_GetAudioStreamQueued(audio) > TARGET_BYTES &&
               SDL_GetTicksNS() - start < 3 * frame_ns) {
            SDL_DelayPrecise(1000000);
        }
        if (SDL_GetAudioStreamQueued(audio) > TARGET_BYTES * 4) {
            SDL_ClearAudioStream(audio); /* device stalled: drop the backlog */
        }
        last_frame_ns = SDL_GetTicksNS();
        return;
    }
    last_frame_ns += frame_ns;
    Uint64 now = SDL_GetTicksNS();
    if (now < last_frame_ns) {
        SDL_DelayPrecise(last_frame_ns - now);
    } else if (now - last_frame_ns > 4 * frame_ns) {
        last_frame_ns = now;
    }
}

/* --- frame loop --------------------------------------------------------------------------- */

/* After a save state is loaded: re-apply the user's resolution (the state carries its own) and
 * drop audio queued from before the load. */
static void after_state_load(void) {
    gpu_set_scale(settings.render_scale);
    if (audio != NULL) {
        SDL_ClearAudioStream(audio);
    }
}

static void quit_game(void) {
    settings_save();
    exit(0);
}

/* Shows the pause menu over the frozen game until the player resumes. */
static void pause_menu(void) {
    if (audio != NULL) {
        SDL_PauseAudioStreamDevice(audio);
    }
    MenuResult choice = menu_run_pause(draw_game);
    if (choice == MENU_SAVE_QUIT) {
        savestate_request_save_quit();
    }
    if (choice == MENU_QUIT) {
        quit_game();
    }
    if (audio != NULL) {
        SDL_ClearAudioStream(audio);
        SDL_ResumeAudioStreamDevice(audio);
    }
    last_frame_ns = SDL_GetTicksNS();
}

/* Called once per emulated VBlank: input, window events, video, audio and pacing. */
static void on_frame(void) {
    if (replay_level_enabled()) {
        /* Advance guest audio even without a host device. Only the replay supplies input. */
        bios_set_pad(replay_pad(replay_input()));
        output_audio();
        return;
    }
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
        case SDL_EVENT_QUIT:
            quit_game();
            break;
        case SDL_EVENT_KEY_DOWN:
            if ((event.key.scancode == SDL_SCANCODE_ESCAPE ||
                 event.key.scancode == SDL_SCANCODE_AC_BACK) &&
                !event.key.repeat) {
                menu_requested = true;
            } else if (!event.key.repeat &&
                       (event.key.scancode == SDL_SCANCODE_F5 ||
                        input_hotkey_for_key(event.key.scancode, event.key.mod) ==
                            HOTKEY_QUICK_SAVE)) {
                savestate_request_save(0);
            } else if (!event.key.repeat &&
                       (event.key.scancode == SDL_SCANCODE_F9 ||
                        input_hotkey_for_key(event.key.scancode, event.key.mod) ==
                            HOTKEY_QUICK_LOAD)) {
                savestate_request_load(0);
            } else if (event.key.scancode == SDL_SCANCODE_F11 && !event.key.repeat) {
                settings.fullscreen = !settings.fullscreen;
                menu_apply_settings();
            }
            break;
        case SDL_EVENT_GAMEPAD_ADDED:
            SDL_OpenGamepad(event.gdevice.which);
            break;
        case SDL_EVENT_GAMEPAD_BUTTON_DOWN:
            if (event.gbutton.button == SDL_GAMEPAD_BUTTON_GUIDE) {
                menu_requested = true;
            } else if (input_hotkey_for_pad(event.gbutton.button) == HOTKEY_QUICK_SAVE) {
                savestate_request_save(0);
            } else if (input_hotkey_for_pad(event.gbutton.button) == HOTKEY_QUICK_LOAD) {
                savestate_request_load(0);
            }
            break;
        default:
            break;
        }
    }
    u16 buttons = input_read_keyboard() | input_read_gamepads() | scripted_input() | replay_input();
#ifdef __ANDROID__
    u16 touch = android_pad_read();
    buttons |= touch;
#endif
    bios_set_pad(replay_pad(buttons));
    dump_ram();
    kill_player();
    const bool was_fast = fast_forward;
    fast_forward = input_fast_forward_held();
    if (was_fast && !fast_forward) {
        last_frame_ns = SDL_GetTicksNS();
    }
    /* Fast forward still shows at most 60 frames a second. */
    static Uint64 last_present_ns;
    const Uint64 now_ns = SDL_GetTicksNS();
    if (!fast_forward || now_ns - last_present_ns >= 1000000000ull / 60) {
        last_present_ns = now_ns;
        update_screen();
        draw_game();
#ifdef __ANDROID__
        android_pad_draw(renderer, touch);
#endif
        SDL_RenderPresent(renderer);
    }
    output_audio();
    update_fps();
    pace();

    if (menu_requested) {
        menu_requested = false;
        pause_menu();
    }
}

/* --- startup ------------------------------------------------------------------------------ */

int main(int argc, char **argv) {
    bool resume = false;
    const char *disc_arg = NULL, *record = NULL, *play = NULL;
    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--disc") == 0 && i + 1 < argc) {
            disc_arg = argv[++i];
        } else if (strcmp(argv[i], "--record-input") == 0 || strcmp(argv[i], "--play-input") == 0) {
            const char **dest = strcmp(argv[i], "--record-input") == 0 ? &record : &play;
            if (++i == argc) {
                fprintf(stderr, "Missing input movie filename\n");
                return 1;
            }
            *dest = argv[i];
        } else if (strcmp(argv[i], "--continue") == 0) {
            resume = true;
        } else if (strcmp(argv[i], "--version") == 0) {
            printf("Nightmare Creatures PC port %s (SDL %d.%d.%d)\n", NC_VERSION,
                   SDL_VERSIONNUM_MAJOR(SDL_GetVersion()), SDL_VERSIONNUM_MINOR(SDL_GetVersion()),
                   SDL_VERSIONNUM_MICRO(SDL_GetVersion()));
            return 0;
        }
    }

    /* The log goes to the user data folder; development checkouts (with a roms/ folder) keep
     * it in the current directory for convenience. */
    char *pref_dir = SDL_GetPrefPath("NightmareCreatures", "nightmare-port");
    const char *env_dir = SDL_getenv("NC_DATA_DIR");
    const char *dir = env_dir != NULL ? env_dir : (pref_dir != NULL ? pref_dir : "./");
    SDL_PathInfo roms_info;
    char log_path[1200];
    if (SDL_GetPathInfo("roms", &roms_info) && roms_info.type == SDL_PATHTYPE_DIRECTORY) {
        SDL_snprintf(log_path, sizeof log_path, "nightmare.log");
    } else {
        SDL_snprintf(log_path, sizeof log_path, "%snightmare.log", dir);
    }
    nc_log_init(log_path);
    nc_shadow_init();
    headless = SDL_getenv("NC_HEADLESS") != NULL;
    if (headless) {
        /* Hidden window and no sound card: nothing to steal focus or to pace against. */
        SDL_SetHint(SDL_HINT_AUDIO_DRIVER, "dummy");
    }
#ifdef __ANDROID__
    SDL_SetHint(SDL_HINT_ANDROID_TRAP_BACK_BUTTON, "1");
#endif
    if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_GAMEPAD)) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    /* NC_DATA_DIR=<dir/> overrides the user data folder (settings, memory cards): lets test
     * runs use their own settings without touching the player's. */
    settings_load(dir);
    memcard_init(dir);
    savestate_init(dir);
    savestate_after_load = after_state_load;

    /* A disc given on the command line wins; otherwise use the remembered one, falling back
     * to the repo's roms/ folder for development builds. */
    if (disc_arg != NULL) {
        SDL_snprintf(settings.disc_path, sizeof settings.disc_path, "%s", disc_arg);
    } else if (settings.disc_path[0] == '\0' && disc_check(DEFAULT_DISC) == DISC_OK) {
        SDL_snprintf(settings.disc_path, sizeof settings.disc_path, "%s", DEFAULT_DISC);
    }

    window = SDL_CreateWindow("Nightmare Creatures", PSX_WIDTH * 3, PSX_HEIGHT * 3,
                              SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY |
                                  (headless ? SDL_WINDOW_HIDDEN : 0));
    platform_keep_awake();
    renderer = window != NULL ? SDL_CreateRenderer(window, NULL) : NULL;
    if (renderer == NULL) {
        SDL_Log("Could not create the window: %s", SDL_GetError());
        SDL_Quit();
        return 1;
    }
    SDL_SetRenderVSync(renderer, 0); /* pacing is done by on_frame */

    SDL_AudioSpec spec = {SDL_AUDIO_S16, 2, SPU_RATE};
    audio = headless
                ? NULL
                : SDL_OpenAudioDeviceStream(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec, NULL, NULL);
    if (audio == NULL) {
        SDL_Log("No audio output: %s", SDL_GetError());
    }

    menu_init(window, renderer);
    menu_apply_settings();

    if (!replay_init(record, play))
        return 1;
    /* NC_SKIP_MENU=1 boots straight into the game (for scripted test runs). */
    bool skip_menu = (SDL_getenv("NC_SKIP_MENU") != NULL || headless) &&
                     disc_check(settings.disc_path) == DISC_OK;
    if (replay_level_enabled() && (!headless || !skip_menu)) {
        NC_LOG("Level replay requires NC_HEADLESS and a valid USA disc image");
        return 1;
    }
    if (!skip_menu && !resume) {
        MenuResult choice = menu_run_start();
        if (choice == MENU_QUIT) {
            quit_game();
        }
        resume = choice == MENU_CONTINUE;
    }
    settings_save();

    if (!disc_open(settings.disc_path)) {
        SDL_Log("Could not open the disc image at '%s'.", settings.disc_path);
        SDL_Quit();
        return 1;
    }
    if (audio != NULL) {
        SDL_ResumeAudioStreamDevice(audio);
    }

    bios_init();
    nc_frame_hook = on_frame;
    last_frame_ns = SDL_GetTicksNS();

    if (resume) {
        u32 pc;
        ExecStack stack;
        if (!savestate_load_resume(&pc, &stack)) {
            NC_LOG("Cannot Continue: %s", savestate_message());
            if (!headless) {
                SDL_ShowSimpleMessageBox(
                    SDL_MESSAGEBOX_ERROR, "Continue",
                    "The saved session could not be opened. Choose Start Game to play.", window);
            }
            return 1;
        }
#ifdef NC_NATIVE_RESUME
        exe_set_native_resume(nc_native_resume);
#endif
        exe_resume(&nc_cpu, pc, &stack);
    } else {
        /* Boot like the BIOS does: load the executable named in SYSTEM.CNF and run it with
         * interrupts enabled. */
        ExecInfo boot;
        if (!exe_load(BOOT_EXE, &boot)) {
            SDL_Log("Could not load %s from the disc", BOOT_EXE);
            return 1;
        }
        boot.s_addr = BOOT_STACK;
        boot.s_size = 0;
        nc_cpu.cop0[12] = 0x40000401u; /* COP2 usable, interrupts enabled */
        exe_exec(&nc_cpu, &boot, 0, 0);
    }
    NC_LOG("boot executable returned");
    disc_close();
    menu_shutdown();
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
