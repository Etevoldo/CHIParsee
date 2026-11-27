#pragma once
#include "types.h"

IO init_io(void);
void handle_input(bool *keys_down, int *last_key_pressed);
void load_font(u8 *ram);
int load_rom(u8 *ram, int ram_size, char *file_name);
bool drawPixel(int x, int y, bool isBitOn, bool display[]);
void clear_display(IO *io, u8 selected_planes);

void scroll_down(IO *io, u8 selected_planes, int amount);
void scroll_plane_down(bool display[], int amount);

void scroll_left(IO *io, u8 selected_planes, int amount);
void scroll_plane_left(bool display[], int amount);

void scroll_right(IO *io, u8 selected_planes, int amount);
void scroll_plane_right(bool display[], int amount);

void scroll_up(IO *io, u8 selected_planes, int amount);
void scroll_plane_up(bool display[], int amount);
