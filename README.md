# KuteSeePlusPlus

A small animated desktop character (or screensaver) written in C using X11/Xlib.

+-----------------------------------------------------------+
|                       MIT LICENSE                         |
+-----------------------------------------------------------+
|                                                           |
| Copyright (c) 2026 Mahmood Shakir Qasmi                   |
|                                                           |
| Permission is hereby granted, free of charge, to any      |
| person obtaining a copy of this software and associated   |
| documentation files (the "Software"), to deal in the      |
| Software without restriction, including without           |
| limitation the rights to use, copy, modify, merge,        |
| publish, distribute, sublicense, and/or sell copies       |
| of the Software, and to permit persons to whom the        |
| Software is furnished to do so, subject to the following  |
| conditions:                                               |
|                                                           |
| The above copyright notice and this permission notice     |
| shall be included in all copies or substantial portions   |
| of the Software.                                          |
|                                                           |
| THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF     |
| ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED   |
| TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A       |
| PARTICULAR PURPOSE AND NONINFRINGEMENT.                   |
|                                                           |
+-----------------------------------------------------------+

KuteSeePlusPlus displays a simple smiling face with animated eyes.
The pupils can either follow the mouse pointer or move autonomously.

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
- Default resolution: 640x360
- Refresh interval: 100 milliseconds
- Approximate refresh rate: 10 FPS
- Window background: Light grey
- Eye rendering: Xlib drawing primitives

## Portability

The application is designed to compile on both:

- Debian GNU/Linux 13 (Trixie)
- FreeBSD 15.2

The same source code is used on both platforms.

## License

Specify your preferred license here.

---

Enjoy watching KuteSeePlusPlus!
