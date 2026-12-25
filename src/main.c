#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "raylib.h"
#define RAYGUI_IMPLEMENTATION
#include "raygui.h"
#undef RAYGUI_IMPLEMENTATION
#define GUI_WINDOW_FILE_DIALOG_IMPLEMENTATION
#include "gui_window_file_dialog.h"
#undef GUI_WINDOW_FILE_DIALOG_IMPLEMENTATION
#include "types.h"
#include "renderer.h"
#include "instructions.h"
#include "audio.h"
#include "io.h"
#include "style_amber.h"
#include "platform_mapper.h"

typedef struct {
    char platform[512];
    char file_path[512];
    int address_to_overwrite;
    int value_to_overwrite;
    bool is_used;
} CLIconfigs;

bool main_cycle(IO *io, Regs *regs, Audio_data *audio_data);
void init_emu(IO *io, Regs *regs, AudioStream *stream, Audio_data *audio_data,
              CLIconfigs configs);
void close_services(
    AudioStream stream,
    Image screen_image,
    Texture screen_texture);

CLIconfigs parse_cli(int argc, char *argv[]);

CLIconfigs parse_cli(int argc, char *argv[])
{
    CLIconfigs configs = { 0 };
    if (argc == 1) {
        configs.is_used = false;
        return configs;
    }
    configs.is_used = true;

    for (int i = 1; i < argc; i++) {
        printf("argv[%d]: %s\n", i, argv[i]);
        if (strcmp(argv[i], "-p") == 0) {
            strcpy(configs.platform, argv[i + 1]);
            i += 1;
        }
        else if (strcmp(argv[i], "--memory") == 0
                 || strcmp(argv[i], "-m") == 0) {
            // hexadecimal (lowercase) notation
            if (strncmp(argv[i + 1], "0x", 2)) {
                sscanf(argv[i + 1], "0x%x:%d",
                       &configs.address_to_overwrite,
                       &configs.value_to_overwrite);
                i += 1;
            }
            // hexadecimal (uppercase) notation
            else if (strncmp(argv[i + 1], "0X", 2)) {
                sscanf(argv[i + 1], "0X%X:%d",
                       &configs.address_to_overwrite,
                       &configs.value_to_overwrite);
                i += 1;
            }
            // decimal
            else {
                sscanf(argv[i + 1], "%d:%d",
                       &configs.address_to_overwrite,
                       &configs.value_to_overwrite);
                i += 1;
            }
        }
        else {
            strcpy(configs.file_path, argv[i]);
        }
    }
    return configs;
}

int main(int argc, char *argv[])
{
    CLIconfigs configs = parse_cli(argc, argv);
    char *title = "CHIParsee";
    #ifdef DEBUG
    InitWindow(
        DISPLAY_WIDTH * SCALE + 510,
        DISPLAY_HEIGHT * SCALE + 200,
        title);
    #else
    InitWindow(
        DISPLAY_WIDTH * SCALE,
        DISPLAY_HEIGHT * SCALE + 200,
        title);
    #endif
    SetTargetFPS(60);
    GuiLoadStyleAmber();

    Regs regs = init_regs(false);
    IO io = init_io();
    init_gui();
    AudioStream stream = init_audio();
    Audio_data audio_data = init_audio_vars(stream);

    if (configs.is_used) {
        is_extension_allowed(configs.file_path);
        load_file_path(configs.file_path);
    }

    // Insert ROM gui pre-loop
    while (true) {
        if (gui_is_file_dropped()) {
            break;
        }

        load_debugger_inst_array(regs.ram);
        draw(&io, &regs);

        if (WindowShouldClose()) {
            close_services(stream, io.screen_image, io.screen_texture);
            return 0;
        }
    }

    while (!WindowShouldClose()) {
        if (gui_is_file_dropped()) {
            init_emu(&io, &regs, &stream, &audio_data, configs);
        }

        if (!main_cycle(&io, &regs, &audio_data)) break;

        draw(&io, &regs);
        // update audio and quirks config
        audio_data.frequency = (int) gui_get_freq();
        audio_data.volume = gui_get_volume();

        // usleep(frame_time * 1000);
    }

    gui_unload();
    close_services(stream, io.screen_image, io.screen_texture);

    return 0;
}

void close_services(
    AudioStream stream,
    Image screen_image,
    Texture screen_texture)
{
    CloseAudioDevice();
    UnloadTexture(screen_texture);
    UnloadImage(screen_image);
    UnloadAudioStream(stream);
    CloseWindow();
}

void init_emu(IO *io, Regs *regs, AudioStream *stream, Audio_data *audio_data,
              CLIconfigs configs)
{
    char title[512] = "CHIParsee";
    // freeing resources
    free(regs->ram);
    UnloadTexture(io->screen_texture);
    UnloadImage(io->screen_image);

    char hash[SHA1_STR_SIZE];
    file_checksum(gui_get_file_name(), hash);
    Program_data p_data;
    // Get data from the database
    if (!check_rom(hash, &p_data)) {
        if (configs.is_used) {
            // if platform was specified, copy it
            if (configs.platform[0] != '\0') {
                strcpy(p_data.platform, configs.platform);
            }
            p_data.quirks.platform = map_platform_enum(configs.platform);
            p_data.quirks = map_platform_quirks(configs.platform);
        }
        sprintf(
            title,
            "CHIParsee: Running \"%s\" with \"%s\" configuration",
            p_data.filename,
            p_data.platform
        );
        SetWindowTitle(title);
        gui_set_quirks(p_data.quirks);
    }
    // Use Default Values
    else {
        const char *defaultName = "xochip";
        p_data.platform = malloc(strlen(defaultName) + 1);
        strcpy(p_data.platform, defaultName);
        p_data.quirks = map_platform_quirks(defaultName);
        sprintf(title,
                "CHIParsee: Running \"%s\" with \"%s\" configuration",
                gui_get_file_name(),
                defaultName);
        SetWindowTitle(title);
        gui_set_quirks(p_data.quirks);
    }

    *regs = init_regs(p_data.quirks.platform);
    *io = init_io();
    int ram_length = (p_data.quirks.platform == XO_CHIP)
        ? XO_RAM_SIZE : RAM_SIZE;

    if (load_rom(regs->ram, ram_length, gui_get_file_name())) {
        gui_set_file_dropped(false);
    }
    gui_set_file_dropped(false);

    // memory overwrite
    if (configs.is_used) {
        regs->ram[(u16) configs.address_to_overwrite - 1]
            = (u8) configs.value_to_overwrite;
    }

    #ifdef DEBUG
    load_debugger_inst_array(regs->ram);
    #endif
    free_program_data(&p_data);
}

bool main_cycle(IO *io, Regs *regs, Audio_data *audio_data)
{
    if (IsAudioStreamProcessed(audio_data->stream)) {
        // TODO XO_CHIP audio shenanigans
        sample_audio_buffer(audio_data);
        UpdateAudioStream(
            audio_data->stream,
            audio_data->buffer,
            BUFFER_SIZE);
    }

    if (regs->delay > 0) regs->delay -= 1;
    if (regs->sound > 0) regs->sound -= 1;

    // audio
    if (regs->sound == 0) PauseAudioStream(audio_data->stream);
    if (regs->sound) ResumeAudioStream(audio_data->stream);

    handle_input(io->keys_down, &io->last_key_pressed);

    Quirks quirks = gui_get_quirks();
    const int IPF = gui_get_ipf();        // instructions per frame
    for (int i = 0; i < IPF; i++) {
        if (io->display_wait && quirks.is_vblank) break;

        while (gui_is_paused()) {
            // step 1 instruction
            if (gui_is_step()) {
                gui_set_step(false);
                break;
            }
            if (WindowShouldClose()) return false;

            draw(io, regs);
            // update audio and quirks config
            quirks = gui_get_quirks();
            audio_data->frequency = (int) gui_get_freq();
            audio_data->volume = gui_get_volume();
        }

        FDE(regs, io, quirks);
        // pause on breakpoint
        if (gui_bp_contains(regs->pc)) {
            gui_set_pause(true);
        }
        update_scroll(regs->pc);
    }
    return true;
}
