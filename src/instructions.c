#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "instructions.h"
#include "io.h"
#include "stack.h"
#include "types.h"

static char myRand(void);

// op_DXYN helper functions
static void draw_byte(Regs *regs, bool display[], const u8 byte,
                      u8 x, const u8 y, const int width_cap, Quirks quirks);

static void draw_sprite(Regs *regs, u8 x_anchor, u8 y_anchor,
                        int sprite_height, const int bytes_per_row,
                        bool display[], Quirks quirks, const u16 sprite_i);

static void op_0000(Regs *regs, IO *io, Quirks quirks, const int other_types,
                    const int instruc);

static void op_DXYN(Regs *regs, IO *io, Quirks quirks, u8 x, u8 y,u16 n);

static void op_8000(u8 x_index, u8 y_index, int logical_type,
                    Regs *regs, Quirks quirks);

static void op_FX00(u8 x_index, int other_type, Regs *regs, IO *io,
                    Quirks quirks);

// init default values for quirks
Quirks init_quirks(void)
{
    return (Quirks) {
        .is_shift = false,
        .is_memory_increment_by_x = false,
        .is_memory_leave_i_unchanged = false,
        .is_wrap = false,
        .is_jump = false,
        .is_vblank = true,
        .is_logic = true,
        .ipf = 15.0f
    };
}

Regs init_regs(Platform platform)
{
    Regs regs = (Regs) {
        .v = { 0 },
        .index = 0,
        .delay = 0,
        .sound = 0,
        .stack = (Stack) {0, { 0 }},
        .pc = PC_START,
        .is_extended_mode = false,
        .selected_planes = 1,
        .audio_pattern = { 0 },
        .pitch = 400
    };
    regs.pitch = (platform == XO_CHIP) ? 4000 : 400;
    int ram_lenght = (platform == XO_CHIP) ? XO_RAM_SIZE : RAM_SIZE;
    regs.ram = (u8 *) malloc(sizeof(u8) * ram_lenght);
    if (regs.ram == NULL) {
        perror("Couldn't malloc the array");
        exit(EXIT_FAILURE);
    }
    memset(regs.ram, 0, ram_lenght);
    load_font(regs.ram);
    return regs;
}

static char myRand(void)
{
    static uint32_t state = 777;
    state = state * 1664525 + 1013904223;
    return state >> 24;
}

static void op_0000(Regs *regs, IO *io, Quirks quirks, const int other_types,
    const int instruc)
{
    const u8 n = (instruc & 0x000F);      // 4th nibble, 4 bit number
    if (other_types == 0x0E0) {
        clear_display(io, regs->selected_planes);
    }
    else if (other_types == 0x00EE) {
        regs->pc = stackPop(&(regs->stack));
    }
    else if (other_types == 0x00FD) {
        exit(EXIT_SUCCESS);
    }
    else if (other_types == 0x00FE) {
        clear_display(io, BOTH_PLANES);
        regs->is_extended_mode = false;
    }
    else if (other_types == 0x00FF) {
        clear_display(io, BOTH_PLANES);
        regs->is_extended_mode = true;
    } // 00Cn: scroll down
    else if ((instruc & 0x00F0) == 0x00C0) {
        if (n == 0) return;
        // SUPERCHIP (1.1) never does logical scrolling
        if (regs->is_extended_mode || quirks.platform == SUPERCHIP) {
            scroll(io, regs->selected_planes, n, scroll_down);
        }
        else {
            scroll(io, regs->selected_planes, n * 2, scroll_down);
        }
    } // 00Dn: scroll up
    else if ((instruc & 0x00F0) == 0x00D0) {
        if (n == 0) return;

        if (regs->is_extended_mode) {
            scroll(io, regs->selected_planes, n, scroll_up);
        }
        else scroll(io, regs->selected_planes, n * 2, scroll_up);
    }
    else if (other_types == 0x00FB) { //scroll right
        if (regs->is_extended_mode || quirks.platform == SUPERCHIP) {
            scroll(io, regs->selected_planes, 4, scroll_right);
        }
        else scroll(io, regs->selected_planes, 8, scroll_right);
    }
    else if (other_types == 0x00FC) { //scroll left
        if (regs->is_extended_mode || quirks.platform == SUPERCHIP) {
            scroll(io, regs->selected_planes, 4, scroll_left);
        }
        else scroll(io, regs->selected_planes, 8, scroll_left);
    }
    else fprintf(stderr, "Unknown instruction: 0x0%2d", other_types);
}

int instruction_length(u16 instruction, Platform platform)
{
    // F000NNNN is the only 4 byte instruction, others are 2 bytes
    // But non xo-chip roms should still interpret it as 2 bytes
    if ((platform == XO_CHIP) && instruction == 0xF000) {
        return 4;
    }
    else {
        return 2;
    }
}

void FDE(Regs *regs, IO *io, Quirks quirks)
{
    // dirty uneffective OOB checker
    if (quirks.platform != XO_CHIP) {
        regs->pc &= 0xFFF;
        regs->index &= 0xFFF;
    }
    // fetch instruction
    u16 instruc = (regs->ram[regs->pc] << 8) + regs->ram[regs->pc + 1];

    regs->pc += instruction_length(instruc, quirks.platform);

    //getting the next instruction size for skip instructions
    u16 next_instruc = (regs->ram[regs->pc] << 8) + regs->ram[regs->pc + 1];
    u16 next_opcode_length = instruction_length(next_instruc, quirks.platform);

    // decode
    const u8 x   = (instruc & 0x0F00) >> 8; // 2nd nibble, V selector
    const u8 y   = (instruc & 0x00F0) >> 4; // 3rd nibble, V selector
    const u8 n   = (instruc & 0x000F);      // 4th nibble, 4 bit number
    const u8 kk  = (instruc & 0x00FF);      // 3rd & 4th nibble, 8 bit number
    const int nnn = (instruc & 0x0FFF);      // 2-4th nibble, memory address

    // for general instructions
    const int type = instruc & 0xF000;
    // for 8VX instructions
    const int logical_type = instruc & 0x000F;
    // for E000 and F000
    const int other_types = instruc & 0x00FF;

    // execute
    switch (type) {
    case 0x0000:
        op_0000(regs, io, quirks, other_types, instruc);
        break;
    case 0x1000:
        regs->pc = nnn;
        break;
    case 0x2000:
        stackPush(&(regs->stack), regs->pc);
        regs->pc = nnn;
        break;
    case 0x3000:;
        if (regs->v[x] == kk) { regs->pc += next_opcode_length; }
        break;
    case 0x4000:;
        if (regs->v[x] != kk) regs->pc += next_opcode_length;
        break;
    case 0x5000:
        // TODO refactor this mess...
        if (n == 0) {
            if (regs->v[x] == regs->v[y]) regs->pc += next_opcode_length;
        }
        else if (n == 2) {
            // 5xy2: write registers vX to vY to memory pointed to by I
            int start, end;
            // index register should be unchanged, copying it
            u16 index = regs->index;
            if (y >= x) {
                // regular
                start = x;
                end = y;
                for (int j = start; j <= end; j++) {
                    regs->ram[index++] = regs->v[j];
                }
            }
            else { // (y < x)
                // reverse
                start = x;
                end = y;
                for (int j = start; j >= end; j--) {
                    regs->ram[index++] = regs->v[j];
                }
            }
        }
        else if (n == 3) {
            // 5xy3: load registers vX to vY from memory pointed to by I
            int start, end;
            // index register should be unchanged, copying it
            u16 index = regs->index;
            if (y >= x) {
                // regular
                start = x;
                end = y;
                for (int j = start; j <= end; j++) {
                    regs->v[j] = regs->ram[index++];
                }
            } else {
                // reverse
                start = x;
                end = y;
                for (int j = start; j >= end; j--) {
                    regs->v[j] = regs->ram[index++];
                }
            }
        }
        break;
    case 0x6000:
        regs->v[x] = kk;
        break;
    case 0x7000:
        // check for overflow
        regs->v[x] += kk;
        break;
    case 0x8000:
        op_8000(x, y, logical_type, regs, quirks);
        break;
    case 0x9000:
        if (regs->v[x] != regs->v[y]) regs->pc += next_opcode_length;
        break;
    case 0xA000:
        regs->index = nnn;
        break;
    case 0xB000:
        if (quirks.is_jump) { regs->pc = ((x << 8) | kk) + regs->v[x]; }
        else regs->pc = regs->v[0x0] + nnn;
        break;
    case 0xC000:;
        static unsigned int seed = 0xFDCBA937;
        regs->v[x] = (myRand() + seed) & kk;
        if ((seed % 3) == 0) seed += 5;
        if ((seed % 7) == 0) seed += 17;
        else seed -= 21;
        break;
    case 0xD000:
        op_DXYN(regs, io, quirks, x, y, n);
        break;
    case 0xE000:;
        int key_to_check;
        if (other_types == 0x009E) {
            key_to_check = regs->v[x] & 0x000F;
            if (io->keys_down[key_to_check])
                regs->pc += next_opcode_length;
        }
        else if (other_types == 0x00A1){
            key_to_check = regs->v[x] & 0x000F;
            if (!io->keys_down[key_to_check])
                regs->pc += next_opcode_length;
        }
        break;
    case 0xF000:
        op_FX00(x, other_types, regs, io, quirks);
        break;
    default:
        fprintf(stderr, "Unknown/Unimplemented instruction: %04X\n", instruc);
        break;
    }
}

static void op_DXYN(Regs *regs, IO *io, Quirks quirks, u8 x, u8 y, u16 n)
{
    if (regs->is_extended_mode == false) io->display_wait = true;

    int width_cap = DISPLAY_WIDTH;
    int height_cap = DISPLAY_HEIGHT;
    // consider the screen 2x smaller in lores mode
    if (regs->is_extended_mode == false) {
        width_cap /= 2;
        height_cap /= 2;
    }
    const u8 x_anchor = regs->v[x] % width_cap;
    const u8 y_anchor = regs->v[y] % height_cap;

    u16 sprite_height = (n == 0) ? 16 : n;

    int bytes_per_row = 1;
    if (sprite_height == 16) {
        switch (quirks.platform) {
        case SUPERCHIP1: case SUPERCHIP:
            bytes_per_row = regs->is_extended_mode ? 1 : 2;
            break;
        case MODERN_SUPERCHIP: case XO_CHIP:
            bytes_per_row = 2;
            break;
        default:
            bytes_per_row = 1;
            break;
        }
    }

    regs->v[0xF] = 0;
    // first plane:    01
    if (regs->selected_planes == 1) {
        draw_sprite(regs, x_anchor, y_anchor, sprite_height, bytes_per_row,
                    io->display01, quirks, regs->index);
    } // second plane: 10
    else if (regs->selected_planes == 2) {
        draw_sprite(regs, x_anchor, y_anchor, sprite_height, bytes_per_row,
                    io->display10, quirks, regs->index);
    } // both planes:  11
    else if (regs->selected_planes == 3) {
        u16 n_bytes = sprite_height * bytes_per_row;
        draw_sprite(regs, x_anchor, y_anchor, sprite_height, bytes_per_row,
                    io->display01, quirks, regs->index);
        draw_sprite(regs, x_anchor, y_anchor, sprite_height, bytes_per_row,
                    io->display10, quirks, regs->index + n_bytes);
    }

}

static void draw_sprite(Regs *regs, u8 x_anchor, u8 y_anchor,
                        int sprite_height, const int bytes_per_row,
                        bool display[], Quirks quirks, const u16 sprite_i)
{
    int width_cap = DISPLAY_WIDTH;
    int height_cap = DISPLAY_HEIGHT;
    // consider the screen 2x smaller in lores mode
    if (regs->is_extended_mode == false) {
        width_cap /= 2;
        height_cap /= 2;
    }
    u8 x = x_anchor;
    u8 y = y_anchor;

    for (int row = 0; row < sprite_height; row++) {
        x = x_anchor;
        u8 byte;
        if (bytes_per_row == 2) {
            byte = regs->ram[sprite_i + row * 2];
            draw_byte(regs, display, byte, x, y, width_cap, quirks);
            byte = regs->ram[sprite_i + row * 2 + 1];
            draw_byte(regs, display, byte, x + 8, y, width_cap, quirks);
        }
        else {
            byte = regs->ram[sprite_i + row];
            draw_byte(regs, display, byte, x, y, width_cap, quirks);
        }
        y++;

        if (y >= height_cap) {
            if (quirks.is_wrap) y %= height_cap;
            else break;
        }
    }
}

static void draw_byte(Regs *regs, bool display[], const u8 byte,
                      u8 x, const u8 y, const int width_cap, Quirks quirks)
{
    int mask = B1000_0000;
    for (int bitN = 0; bitN < 8; bitN++) {
        bool is_bit_on = byte & mask;
        bool is_collision = false;
        if (regs->is_extended_mode == false) {
            // 2x2 pixel
            is_collision = drawPixel(x*2, y*2, is_bit_on, display);
            drawPixel(x*2 + 1, y*2    , is_bit_on, display);
            drawPixel(x*2    , y*2 + 1, is_bit_on, display);
            drawPixel(x*2 + 1, y*2 + 1, is_bit_on, display);
        }
        else {
            is_collision = drawPixel(x, y, is_bit_on, display);
        }

        if (is_collision) {
            regs->v[0xF] = 1;
        }

        mask = mask >> 1;
        x++;

        if (x >= width_cap) {
            if (quirks.is_wrap) x %= width_cap;
            else break;
        }
    }
}

static void op_8000(
    u8 x_index, u8 y_index, int logical_type,
    Regs *regs, Quirks quirks)
{
    int sub, sum, shifted_bit;
    u8 *v = regs->v;
    switch (logical_type) {
    case 0x0000:
        v[x_index] = v[y_index];
        break;
    case 0x0001:
        v[x_index] = v[x_index] | v[y_index];
        if (quirks.is_logic) v[0xF] = 0;
        break;
    case 0x0002:
        v[x_index] = v[x_index] & v[y_index];
        if (quirks.is_logic) v[0xF] = 0;
        break;
    case 0x0003:
        v[x_index] = v[x_index] ^ v[y_index];
        if (quirks.is_logic) v[0xF] = 0;
        break;
    case 0x0004:
        sum = v[x_index] + v[y_index];
        v[x_index] += v[y_index];

        v[0xF] = (sum > 0xFF) ? 1 : 0;
        break;
    case 0x0005:
        sub = v[x_index] - v[y_index];
        v[x_index] -= v[y_index];

        v[0xF] = (sub < 0) ? 0 : 1;
        break;
    case 0x0006:
        if (!quirks.is_shift) { v[x_index] = v[y_index]; }
        shifted_bit = v[x_index] & 1;

        v[x_index] = v[x_index] >> 1;

        v[0xF] = (shifted_bit == 1) ? 1 : 0;
        break;
    case 0x0007:;
        int sub = v[y_index] - v[x_index];
        v[x_index] = v[y_index] - v[x_index];

        v[0xF] = (sub < 0) ? 0 : 1;
        break;
    case 0x000E:
        if (!quirks.is_shift) { v[x_index] = v[y_index]; }
        int shifted_bit = (v[x_index] & B1000_0000) >> 7;

        v[x_index] = v[x_index] << 1;

        v[0xF] = (shifted_bit == 1) ? 1 : 0;
        break;
    default:
        printf("Unknown/Unimplemented instruction: 800%01X\n", logical_type);
        break;
    }
}

static void op_FX00(
    u8 x_index, int other_type, Regs *regs, IO *io, Quirks quirks)
{
    // superchip uses only 8, XO-CHIP uses 16, shouldn't be an issue
    static u8 storage[V_QTY] = { 0 };
    switch (other_type) {
    case 0x0000: {
        // Since pc skipped F000XXXX as a whole
        // turning back 2 bytes to get XXXX
        u16 index_index = regs->pc - 2; // funny name
        u16 index = (regs->ram[index_index] << 8) + regs->ram[index_index + 1];
        regs->index = index;
        break;
    }
    case 0x0001:
        // Fx01: select bit planes to draw on when drawing with Dxy0/Dxyn
        regs->selected_planes = x_index & 3; // same as & 0b11
        break;
    case 0x0002:
        // Fx02: load 16 bytes audio pattern pointed to by I
        for (int j = 0; j < 16; j++) {
            regs->audio_pattern[j] = regs->ram[regs->index + j];
        }
        break;
    case 0x0007:
        regs->v[x_index] = regs->delay;
        break;
    case 0x000A:
        if (io->last_key_pressed != NO_KEY) {
            regs->v[x_index] = io->last_key_pressed;
        }
        else {
            regs->pc -= 2;
        }
        break;
    case 0x0015:
        regs->delay = regs->v[x_index];
        break;
    case 0x0018:
        regs->sound = regs->v[x_index];
        break;
    case 0x001E:
        regs->index += regs->v[x_index];
        break;
    case 0x0029: {
        u16 last_nibble = regs->v[x_index] & 0x0F;
        regs->index = FONT_START + (last_nibble * 5);
        break;
    }
    case 0x0030: {
        int last_nibble = regs->v[x_index] & 0xF;
        regs->index = BIG_FONT_START + (last_nibble * 10);
        break;
    }
    case 0x0033:;
        u8 number = regs->v[x_index];
        u8 digits[3] = { 0 };

        for (int i = 0; i < 3; i++) {
            digits[i] = number % 10;
            number /= 10;
        }

        for (int i = 2; i >= 0; i--) {
            regs->ram[regs->index + i] = digits[2 - i];
        }
        break;
    case 0x003A: {
        // Set audio pitch for a audio pattern playback rate of:
        // 4000*2^((vX-64)/48)Hz
        regs->pitch = 4000 * (int) exp2((double)(regs->v[x_index]-64)/48);
        break;
    }
    case 0x0055:
        for (int i = 0; i <= x_index; i++) {
            regs->ram[regs->index + i] = regs->v[i];
        }
        if (quirks.is_memory_leave_i_unchanged) break;

        if (quirks.is_memory_increment_by_x) {
            regs->index += x_index;
        }
        else {
            regs->index += x_index + 1;
        }
        break;
    case 0x0065:
        for (int i = 0; i <= x_index; i++) {
            regs->v[i] = regs->ram[regs->index + i];
        }
        if (quirks.is_memory_leave_i_unchanged) break;

        if (quirks.is_memory_increment_by_x) {
            regs->index += x_index;
        }
        else {
            regs->index += x_index + 1;
        }
        break;
    case 0x0075:
        for (int i = 0; i <= x_index; i++) {
            storage[i] = regs->v[i];
        }
        break;
    case 0x0085:
        for (int i = 0; i <= x_index; i++) {
            regs->v[i] = storage[i];
        }
        break;
    default:;
        const u16 instruc = (regs->ram[regs->pc] << 8) + regs->ram[regs->pc + 1];
        printf("Unknown/Unimplemented instruction: %04X\n", instruc);
        break;
    }
}
