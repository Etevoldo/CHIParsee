#pragma once
#include "types.h"

IO init_io(void);
void handle_input(bool *keys_down, int *last_key_pressed);
void load_font(u8 *ram);
int load_rom(u8 *ram, char *file_name);
bool drawPixel(int x, int y, bool isBitOn, bool display[]);
void clear_display(bool display[]);
void scroll_down(bool display[], int amount);
void scroll_left(bool display[], int amount);
void scroll_right(bool display[], int amount);
void scroll_up(bool display[], int amount);
