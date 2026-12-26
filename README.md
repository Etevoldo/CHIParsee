![screenshot](/screenshot.png)

# What is this

CHIParsee is Yet another CHIP-8 emulator.
Written with C with help of [raylib](https://github.com/raysan5/raylib) as window and graphics.

# Features

 - Sorta of a debugger, compile with -DDEBUG (default) to have a view of the ram and step through the instructions, you can add breakpoints in the upper left text box
 - Automatic platform configuration, you most probably won't need to mess arround with the configuring quirks thanks to the CHIP-8 database.
 - Set one memory location at boot to any value, useful for Timendus test roms

# Requirements

 - A C 99 compliant compiler (both gcc and clang are confirmed to be suported, altough gcc only for Windows)
 - Make
 - raylib library binaries on the "lib" folder in the project's root directory or in your compiler default libraries include location
 - That's it!

# How to Build (Windows)

Download the raylib libraries fit for your system/compiler in [raylib](https://github.com/raysan5/raylib/releases) and drop it in the "lib" and "include" directory.

You might need to add `-Wl,--defsym,stat64i32=_stat64` in the Makefile FLAGS variable if you are using windows. [see more about this error](https://github.com/raysan5/raylib/discussions/5971)

```console
mkdir build
make
./chiparsee.exe
```

# How to Build (Linux)

Follow the [instructions to install raylib in GNU Linux](https://github.com/raysan5/raylib/wiki/Working-on-GNU-Linux)
Or Download the library files binaries and include them in a "lib" directory.

You can then `make` it

```console
mkdir build
make
./chiparsee
```

# Command Line Interface
```
Usage: chiparsee [PROGRAM_PATH] [OPTION]...
Runs the interpreter, instantly loading PROGRAM_PATH, if present

Options:
    -m, --memory ADDRESS:VALUE
        Sets VALUE at ram[ADDRESS], both VALUE and ADDRESS can be in
        hexadecimal (leading 0x), decimal, octal (leading 0)
        and binary (leading 0b)
    -p, --platform PLATFORM
        specify the platform/mode the interpreter should run, possible values:
            originalChip8
            hybridVIP
            twoPageChip8
            modernChip8
            chip8x
            chip48
            superchip1
            superchip
            modernSuperchip
            xochip
```
Examples
```console
# load game-title instantly at boot
./chiparsee game/game-title.ch8

# load game-title running with modernSuperchip configuration
./chiparsee game/game-title.ch8 -p modernSuperchip

# load Timendus scrolling test rom with legacy superchip, selecting the SUPER-CHIP lores legacy automatically by setting ram[0x1FF] to 2
./chiparsee test/8-scrolling.ch8 -p superchip -m 0x1FF:2
```

Enjoy!

Future Goals:
- [x] Sound
- [x] Add quirk configurations
- [ ] Pixel Fade out screen effect to reduce flickering
- [x] Texture manipulation for screen rendering instead of rec spam
- [x] Debug Functionality
    - [x] Stack
    - [x] All Registers
    - [x] Instructions scroller
- [x] SUPER-CHIP
- [ ] XO-CHIP
    - [x] Booting
    - [ ] Sound
    - [x] Implement the wrap quirk
- [x] implement [chip-8 database](https://github.com/chip-8/chip-8-database) for automatic plataform configuration
- [ ] Other Keyboard-layout Configs
- [x] Other Systems Compilation Scripts
- [ ] Colors from the database
- [ ] Display orientation from the database
- [ ] CLI for the interpreter
    - [x] Variant selector
    - [x] ROM selector
    - [ ] Random settings (Volume, Pitch, specific quirks)

# Libraries

All libraries licenses are either in the [externals directory](/externals/) or directly in the code as comments.

- [raylib](https://www.raylib.com/) by raysan. awesome and simple graphics and input library.
- [raygui](https://github.com/raysan5/raygui) ditto.
    - [file_dialog_window](https://github.com/raysan5/raygui/blob/master/examples/custom_file_dialog/gui_window_file_dialog.h) With some small modifications listed on the comments at the beggining of the ![file](/include/gui_window_file_dialog.h).
- [teenysha1](https://github.com/tsoding/teenysha1) by tsoding (yes, that tsoding)
- [cJSON](https://github.com/DaveGamble/cJSON) by Dave Gamble and cJSON contributors. Easy and effective to use json parser.
- [chip-8-database](https://github.com/chip-8/chip-8-database) by The CHIP-8 database authors.
