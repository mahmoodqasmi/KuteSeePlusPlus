# KuteSeePlusPlus

A small animated desktop character (or screensaver depending on how you want to use it) written in C using X11/Xlib.

### Copyright (c) 2026 Mahmood Shakir Qasmi

KuteSeePlusPlus displays a simple smiling face with animated eyes inspired by the Macintosh Librarian's companion *Maccy*.
The pupils can either follow the mouse pointer or move autonomously depending on the mode selected.
Originally created during the COVID-19 quarantine to keep my daughter company, KuteSeePlusPlus started out as a little animated companion with eyes that follow you around.

And yes, the irony of it being written in C (instead of C++) isn't lost on me...
![KuteSeePlusPlus Screenshot](images/KuteSeePlusPlus.png)

## Features

- Animated eyes and pupils
- Mouse-following gaze mode
- Autonomous random gaze mode
- Random blinking with variable duration
- Resizable window with automatic scaling
- Simple smile animation-free drawing
- Lightweight X11 implementation
- Written in portable C

## Controls

| Input       | Action                          |
|-------------|---------------------------------|
| SPACE       | Toggle between gaze modes       |
| Right-click | Toggle between gaze modes       |

### Gaze modes

**Follow Me Around!**
The pupils track the mouse pointer, wherever it moves on screen.

**Do Your Thing!**
The pupils move autonomously, randomly looking in different directions.

The current mode is also displayed in the window title.

## Requirements

An X11 graphical environment is required.

### Debian 13 (Trixie)

Install the required packages:

```sh
sudo apt update
sudo apt install build-essential libx11-dev
```

### FreeBSD 15.2

Install the X11 libraries:

```sh
sudo pkg install xorg-libraries
```

FreeBSD includes Clang by default, so no additional compiler
installation should normally be necessary.

## Compilation

### Debian 13

Compile using GCC:

```sh
gcc -Wall -Wextra -Wpedantic -O2 \
    -o kutesee kutesee.c -lX11 -lm
```

### FreeBSD 15.2

Compile using Clang:

```sh
clang -Wall -Wextra -Wpedantic -O2 \
    -I/usr/local/include \
    -L/usr/local/lib \
    -o kutesee kutesee.c -lX11 -lm
```

## Running

After compilation:

```sh
./kutesee
```

The application will open an X11 window.

Make sure you are running inside an active X11 session.

## Cleaning

Remove the compiled executable:

```sh
rm -f kutesee
```

## Building with Make

A Makefile is also provided for convenience.

Build:

```sh
make
```

Clean:

```sh
make clean
```

## Technical Details

- Language: C
- Graphics: X11 / Xlib
- Math library: libm
- Default screen ratio: 16/9
- Refresh interval: 100 milliseconds
- Approximate refresh rate: 10 FPS
- Window background: Light grey
- Eye rendering: Xlib drawing primitives

## Portability

The application has been tested on both:

- Debian GNU/Linux 13 (Trixie)
- FreeBSD 15.2

The same source code is used on both platforms.

## License

MIT License - please retain original attribution.

---

Enjoy watching KuteSeePlusPlus!
