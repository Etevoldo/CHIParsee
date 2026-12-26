#include <stdio.h>
#include <inttypes.h>

#include "raylib.h"
#include "string.h"
#include "types.h"
#include "io.h"

static int map_key(int key);
// copies values of display into copy, also clearing it
static void buffer_clear_swap(bool display[], bool copy[]);

IO init_io(void)
{
    IO io = (IO) {
        .display01 = { false },
        .display10 = { false },
        .keys_down = { false },
        .last_key_pressed = NO_KEY,
        .display_wait = false,
        .screen_image = GenImageColor(DISPLAY_WIDTH, DISPLAY_HEIGHT, GREEN),
        .screen_texture = LoadTextureFromImage(io.screen_image),
    };
    return io;
}

CLIconfigs parse_cli(int argc, char *argv[])
{
    CLIconfigs configs = { 0 };
    if (argc == 1) {
        configs.has_address_setter = false;
        configs.has_platform_selected = false;
        return configs;
    }

    for (int i = 1; i < argc; i++) {
        printf("argv[%d]: %s\n", i, argv[i]);
        if (strcmp(argv[i], "-p") == 0) {
            strcpy(configs.platform, argv[i + 1]);
            configs.has_platform_selected = true;

            i += 1;
        }
        else if (strcmp(argv[i], "--memory") == 0
                 || strcmp(argv[i], "-m") == 0) {
            char address_value_pair[64] = { 0 };
            // sscanf(argv[i + 1], "%s:%s", address_str, value_str);
            strncpy(address_value_pair, argv[i + 1], 64);

            char address_str[64] = { 0 };
            char *token = strtok(address_value_pair, ":");
            if (token) {
                strncpy(address_str, token, 64);
            }
            token = strtok(NULL, ":");
            char value_str[64] = { 0 };
            if (token) {
                strncpy(value_str, token, 64);
            }

            char *endptr = NULL;
            configs.address_to_overwrite
                = (u16) strtoumax(address_str, &endptr, 0);
            configs.value_to_overwrite
                = (u8) strtoumax(value_str, &endptr, 0);

            configs.has_address_setter = true;

            i += 1;
        }
        else {
            strcpy(configs.file_path, argv[i]);
            configs.has_file_path = true;
        }
    }
    return configs;
}

void handle_input(bool *keys_down, int *last_key_pressed)
{
    static int key_codes[N_OF_KEYS] = {
        KEY_ONE, KEY_TWO, KEY_THREE, KEY_FOUR, KEY_Q, KEY_W, KEY_E,
        KEY_R, KEY_A, KEY_S, KEY_D, KEY_F, KEY_Z, KEY_X, KEY_C, KEY_V,
    };

    int key_index;
    for (int i = 0; i < N_OF_KEYS; i++) {
        key_index = map_key(key_codes[i]);
        if (IsKeyDown(key_codes[i]) && !keys_down[key_index]) {
            keys_down[key_index] = true;
        }
        if (IsKeyUp(key_codes[i]) && keys_down[key_index]) {
            keys_down[key_index] = false;
            *last_key_pressed = key_index;
        }
    }

}

static int map_key(int key)
{
    switch (key){
        case KEY_ONE:   return 0x1;
        case KEY_TWO:   return 0x2;
        case KEY_THREE: return 0x3;
        case KEY_FOUR:  return 0xC;
        case KEY_Q:     return 0x4;
        case KEY_W:     return 0x5;
        case KEY_E:     return 0x6;
        case KEY_R:     return 0xD;
        case KEY_A:     return 0x7;
        case KEY_S:     return 0x8;
        case KEY_D:     return 0x9;
        case KEY_F:     return 0xE;
        case KEY_Z:     return 0xA;
        case KEY_X:     return 0x0;
        case KEY_C:     return 0xB;
        case KEY_V:     return 0xF;
        default:        return NO_KEY;
    }
}

int load_rom(u8 *ram, int ram_size, char *file_name)
{
    FILE *rom;
    if ((rom = fopen(file_name, "rb")) == NULL) {
        perror("Could not open file");
        return 1;
    }

    fread(ram + PC_START, 1, ram_size - PC_START, rom);

    fclose(rom);
    return 0;
}

void load_font(u8 *ram)
{
    static u8 font[] = {
        0xF0, 0x90, 0x90, 0x90, 0xF0,  // 0
        0x20, 0x60, 0x20, 0x20, 0x70,  // 1
        0xF0, 0x10, 0xF0, 0x80, 0xF0,  // 2
        0xF0, 0x10, 0xF0, 0x10, 0xF0,  // 3
        0x90, 0x90, 0xF0, 0x10, 0x10,  // 4
        0xF0, 0x80, 0xF0, 0x10, 0xF0,  // 5
        0xF0, 0x80, 0xF0, 0x90, 0xF0,  // 6
        0xF0, 0x10, 0x20, 0x40, 0x40,  // 7
        0xF0, 0x90, 0xF0, 0x90, 0xF0,  // 8
        0xF0, 0x90, 0xF0, 0x10, 0xF0,  // 9
        0xF0, 0x90, 0xF0, 0x90, 0x90,  // A
        0xE0, 0x90, 0xE0, 0x90, 0xE0,  // B
        0xF0, 0x80, 0x80, 0x80, 0xF0,  // C
        0xE0, 0x90, 0x90, 0x90, 0xE0,  // D
        0xF0, 0x80, 0xF0, 0x80, 0xF0,  // E
        0xF0, 0x80, 0xF0, 0x80, 0x80}; // F

    const int font_length = sizeof(font) / sizeof(font[0]);

    for (int i = 0; i < font_length; i++) {
        ram[FONT_START + i] = font[i];
    }

    static u8 big_font[] = {
        0xFF, 0xFF, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xFF, 0xFF, // 0
        0x18, 0x78, 0x78, 0x18, 0x18, 0x18, 0x18, 0x18, 0xFF, 0xFF, // 1
        0xFF, 0xFF, 0x03, 0x03, 0xFF, 0xFF, 0xC0, 0xC0, 0xFF, 0xFF, // 2
        0xFF, 0xFF, 0x03, 0x03, 0xFF, 0xFF, 0x03, 0x03, 0xFF, 0xFF, // 3
        0xC3, 0xC3, 0xC3, 0xC3, 0xFF, 0xFF, 0x03, 0x03, 0x03, 0x03, // 4
        0xFF, 0xFF, 0xC0, 0xC0, 0xFF, 0xFF, 0x03, 0x03, 0xFF, 0xFF, // 5
        0xFF, 0xFF, 0xC0, 0xC0, 0xFF, 0xFF, 0xC3, 0xC3, 0xFF, 0xFF, // 6
        0xFF, 0xFF, 0x03, 0x03, 0x06, 0x0C, 0x18, 0x18, 0x18, 0x18, // 7
        0xFF, 0xFF, 0xC3, 0xC3, 0xFF, 0xFF, 0xC3, 0xC3, 0xFF, 0xFF, // 8
        0xFF, 0xFF, 0xC3, 0xC3, 0xFF, 0xFF, 0x03, 0x03, 0xFF, 0xFF, // 9
        0x7E, 0xFF, 0xC3, 0xC3, 0xC3, 0xFF, 0xFF, 0xC3, 0xC3, 0xC3, // A
        0xFC, 0xFC, 0xC3, 0xC3, 0xFC, 0xFC, 0xC3, 0xC3, 0xFC, 0xFC, // B
        0x3C, 0xFF, 0xC3, 0xC0, 0xC0, 0xC0, 0xC0, 0xC3, 0xFF, 0x3C, // C
        0xFC, 0xFE, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xC3, 0xFE, 0xFC, // D
        0xFF, 0xFF, 0xC0, 0xC0, 0xFF, 0xFF, 0xC0, 0xC0, 0xFF, 0xFF, // E
        0xFF, 0xFF, 0xC0, 0xC0, 0xFF, 0xFF, 0xC0, 0xC0, 0xC0, 0xC0  // F
    };

    for (size_t i = 0; i < (sizeof(big_font) / sizeof(big_font[0])); i++) {
        ram[BIG_FONT_START + i] = big_font[i];
    }
}

void clear_display(IO *io, u8 selected_planes)
{
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            int index = x + y * DISPLAY_WIDTH;
            if ((selected_planes & 1) == 1) {
                io->display01[index] = false;
            } // 3 = 0b11
            if ((selected_planes & 2) == 2) {
                io->display10[index] = false;
            }
        }
    }
}

void scroll(IO *io, u8 selected_planes, int amount,
            void (*scroll_plane)(bool *, int))
{
    if ((selected_planes & 1) == 1) {
        scroll_plane(io->display01, amount);
    } // 3 = 0b11
    if ((selected_planes & 2) == 2) {
        scroll_plane(io->display10, amount);
    }
}

void scroll_left(bool display[], int amount)
{
    bool copy[DISPLAY_HEIGHT * DISPLAY_WIDTH];
    buffer_clear_swap(display, copy);
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            if (x + amount >= DISPLAY_WIDTH) continue;
            int index = x + y * DISPLAY_WIDTH;
            display[index] = copy[index + amount];
        }
    }
}

void scroll_right(bool display[], int amount)
{
    bool copy[DISPLAY_HEIGHT * DISPLAY_WIDTH];
    buffer_clear_swap(display, copy);
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            if (x + amount >= DISPLAY_WIDTH) continue;
            int index = x + y * DISPLAY_WIDTH;
            display[index + amount] = copy[index];
        }
    }
}

void scroll_down(bool display[], int amount)
{
    bool copy[DISPLAY_HEIGHT * DISPLAY_WIDTH] = { 0 };
    buffer_clear_swap(display, copy);
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            if (y + amount >= DISPLAY_HEIGHT) continue; // could just end it
            int index = x + y * DISPLAY_WIDTH;
            display[index + amount * DISPLAY_WIDTH] = copy[index];
        }
    }
}

void scroll_up(bool display[], int amount)
{
    bool copy[DISPLAY_HEIGHT * DISPLAY_WIDTH] = { 0 };
    buffer_clear_swap(display, copy);
    for (int y = 0; y < DISPLAY_HEIGHT; y++) {
        for (int x = 0; x < DISPLAY_WIDTH; x++) {
            if (y + amount >= DISPLAY_HEIGHT) continue; // could just end it
            int index = x + y * DISPLAY_WIDTH;
            display[index] = copy[index + amount * DISPLAY_WIDTH];
        }
    }
}

// clears and copy the display
static void buffer_clear_swap(bool display[], bool copy[])
{
    for (int i = 0; i < DISPLAY_HEIGHT * DISPLAY_WIDTH; i++) {
        copy[i] = display[i];
        display[i] = false;
    }
}

bool drawPixel(int x, int y, bool isBitOn, bool display[])
{
    int index = x + y * DISPLAY_WIDTH;
    bool collision = false;

    if (isBitOn) {
        if (display[index]) {
            display[index] = false;
            collision = true;
        }
        else if (!display[index]) {
            display[index] = true;
        }
    }

    return collision;
}
