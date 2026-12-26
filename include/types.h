#pragma once
#include <stdint.h>
#include <stdbool.h>
#include "raylib.h"

typedef uint8_t u8;
typedef uint16_t u16;

typedef struct {
    u8  index;
    u16 arr[16];
} Stack;

#define DISPLAY_WIDTH 128
#define DISPLAY_HEIGHT 64
#define SCALE 7
#define PC_START 0x200
#define FONT_START 0x0000
#define BIG_FONT_START 0x0050
#define RAM_SIZE 4096
#define XO_RAM_SIZE 65536
#define V_QTY 16
#define N_OF_KEYS 16
#define NO_KEY 16
#define SAMPLE_RATE 44100
#define BUFFER_SIZE 4096
#define AUDIO_BUFFER_SIZE 16
#define PLANE_1 1
#define PLANE_2 2
#define BOTH_PLANES 3

typedef struct {
    u8    v[V_QTY];
    u16   index;
    u8    delay;
    u8    sound;
    u8    *ram;
    Stack stack;
    u16   pc;
    bool  is_extended_mode;
    // 2 bit mask: MSB represents the second plane, LSB the first
    // draw operations will affect that plane if its bit is on
    // e.g.: 10 operates on second plane, 11 on both, 01 on the first
    u8 selected_planes;
    u8 audio_pattern[AUDIO_BUFFER_SIZE];
    int pitch;
} Regs;

typedef struct {
    Image screen_image;
    Texture screen_texture;
    bool  display01[DISPLAY_HEIGHT * DISPLAY_WIDTH];
    bool  display10[DISPLAY_HEIGHT * DISPLAY_WIDTH];
    bool  keys_down[N_OF_KEYS];
    int   last_key_pressed;
    bool  display_wait;
} IO;

typedef enum {
    UNKNOWN_PLATFORM,
    ORIGINAL_CHIP8,
    HYBRID_VIP,
    TWO_PAGE_CHIP8,
    MODERN_CHIP8,
    CHIP8X,
    CHIP48,
    SUPERCHIP1,
    SUPERCHIP,
    MODERN_SUPERCHIP, // Octo implementation, not in the database
    MEGACHIP,
    XO_CHIP
} Platform;

typedef struct {
    Platform platform;
    bool is_shift;
    bool is_memory_increment_by_x;
    bool is_memory_leave_i_unchanged;
    bool is_wrap;
    bool is_jump; // jumps to XNN + vX if true or NNN + v0 if false
    bool is_vblank;
    bool is_logic;
    bool is_logical_scroll;
    float ipf;
} Quirks;

typedef struct {
    AudioStream stream;
    float buffer[BUFFER_SIZE];
    int sample_step;
    float volume;
    int frequency;
} Audio_data;

typedef struct {
    char file_path[512];
    bool has_file_path;
    char platform[64];
    bool has_platform_selected;
    u16 address_to_overwrite;
    u8 value_to_overwrite;
    bool has_address_setter;
} CLIconfigs;
