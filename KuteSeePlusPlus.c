/*******************************************************************\
  ######################## MIT License ##########################
  ######### Copyright (c) 2026 Mahmood Shakir Qasmi ###########

  Permission is hereby granted, free of charge, to any person
  obtaining a copy of this software and associated documentation
  files (the "Software"), to deal in the Software without
  restriction, including without limitation the rights to use,
  copy, modify, merge, publish, distribute, sublicense, and/or
  sell copies of the Software, and to permit persons to whom the
  Software is furnished to do so, subject to the following
  conditions:

  The above copyright notice and this permission notice shall be
  included in all copies or substantial portions of the Software.

  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,
  EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES
  OF MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND
  NONINFRINGEMENT.

  Compiling and running on Debian 13 (Trixie)
     sudo apt update
     sudo apt install build-essential libx11-dev
     gcc -Wall -Wextra -Wpedantic -O2 -o kutesee kutesee.c -lX11 -lm
     ./kutesee

  Compiling and running on FreeBSD 15.2
     sudo pkg install xorg-libraries
     clang -Wall -Wextra -Wpedantic -O2 -o kutesee kutesee.c \
        -I/usr/local/include -L/usr/local/lib -lX11 -lm
     ./kutesee

  Alternatively, use the Makefile on either system:
     make clean
     make

\ ******************************************************************/



#include <X11/Xlib.h>   // X11 core functions for windowing
#include <X11/Xutil.h>  // Additional X11 utilities for drawing and window management
#include <stdlib.h>     // Random numbers, memory management
#include <stdio.h>      // Printing and error messages
#include <unistd.h>     // Sleep for timing (usleep)
#include <math.h>       // Mathematical functions (sqrt, pow)
#include <time.h>       // Timing functions (clock_gettime, time)
#include <string.h>     // String operations (strlen)

// --- Enumerations for eye states and modes ---
// Eyes can either be open (idle) or closed (blink)
// Mode controls how pupils move: following the mouse or autonomous roaming
typedef enum {
    STATE_IDLE,   // Normal open eyes
    STATE_BLINK   // Eyes closed for a blink
} EyeState;

typedef enum {
    MODE_MOUSE,      // Pupils track the mouse pointer
    MODE_AUTONOMOUS  // Pupils move randomly (like exploring)
} EyeMode;

// --- Constants for magic numbers ---
const int WIN_WIDTH_DEFAULT = 1280 / 2;      // Initial window width
const int WIN_HEIGHT_DEFAULT = 720 / 2;      // Initial window height
const int REFRESH_US = 100000;               // Refresh rate (~10 FPS)
const int MODE_TEXT_MAX_FRAMES = 30;         // Frames for fade-out text
const int RANDOM_BLINK_CHANCE = 3;           // 3% chance to blink per frame
const int BLINK_MIN_US = 50000;              // Minimum blink duration in microseconds
const int BLINK_MAX_US = 350000;             // Maximum additional random duration (i.e. +350 ms)
const double SCALE_W_DIV = 16.0;             // Width scale reference
const double SCALE_H_DIV = 9.0;              // Height scale reference

// --- Helper function to compute elapsed time in microseconds ---
// This is used to time blinks, so they last a realistic duration
long elapsed_us(struct timespec start, struct timespec end) {
    return (end.tv_sec - start.tv_sec) * 1000000L + (end.tv_nsec - start.tv_nsec) / 1000L;
}

// --- Function to toggle mode and update text/title ---
// Changes between FOLLOW (mouse) and AUTONOMOUS modes
void toggle_mode(EyeMode *mode, char *modeText, Display *display, Window win,
                 const char *baseTitle, const char *mode1Text, const char *mode2Text, int *modeTextTimer) {
    *mode = (*mode == MODE_MOUSE) ? MODE_AUTONOMOUS : MODE_MOUSE;

    // Update the on-screen mode text
    snprintf(modeText, 32, "%s", (*mode == MODE_MOUSE) ? mode1Text : mode2Text);
    *modeTextTimer = MODE_TEXT_MAX_FRAMES / 4; // shorter fade

    // Update window title dynamically
    char title[64];
    snprintf(title, sizeof(title), "%s - %s", baseTitle, (*mode == MODE_MOUSE) ? mode1Text : mode2Text);
    XStoreName(display, win, title);
}

// --- Function to compute pupil offsets ---
// Determines where each pupil should be relative to the eye center
// In FOLLOW mode, each eye independently tracks the cursor
// In AUTONOMOUS mode, pupils move randomly in small steps

void compute_pupil_offsets(EyeMode mode, Display *display, Window win,
                           int lx, int ly, int rx, int ry,
                           int outerEyeRadius, int innerEyeRadius,
                           int *dx_l, int *dy_l, int *dx_r, int *dy_r,
                           int *lookTimer, int *gazeX, int *gazeY) {
    if (mode == MODE_MOUSE) {

        // --- NEW: get window's absolute position on the screen ---
        int win_abs_x = 0, win_abs_y = 0;
        Window child_ret;
        XTranslateCoordinates(display, win, RootWindow(display, DefaultScreen(display)),
                              0, 0, &win_abs_x, &win_abs_y, &child_ret);

        // --- NEW: convert eye centers to absolute screen coordinates ---
        int lx_screen = win_abs_x + lx;
        int ly_screen = win_abs_y + ly;
        int rx_screen = win_abs_x + rx;
        int ry_screen = win_abs_y + ry;

        // --- Query pointer relative to root window (absolute coords) ---
        int root_x, root_y, dummy1, dummy2;
        Window root_ret, child_ret2;
        unsigned int mask;
        XQueryPointer(display, RootWindow(display, DefaultScreen(display)),
                      &root_ret, &child_ret2,
                      &root_x, &root_y,
                      &dummy1, &dummy2, &mask);

        double maxOffset = outerEyeRadius - innerEyeRadius; // max pupil travel

        float proximal_eye_weighting = 0.75;
        float distal_eye_weighting = 0.25;

        // --- Compute left eye target (absolute screen space) ---
        double dx_l_target = root_x - lx_screen;
        double dy_l_target = root_y - ly_screen;
        double dist = sqrt(dx_l_target*dx_l_target + dy_l_target*dy_l_target);
        if (dist > maxOffset) {
            dx_l_target = dx_l_target / dist * maxOffset;
            dy_l_target = dy_l_target / dist * maxOffset;
        }

        // --- Compute right eye target (absolute screen space) ---
        double dx_r_target = root_x - rx_screen;
        double dy_r_target = root_y - ry_screen;
        dist = sqrt(dx_r_target*dx_r_target + dy_r_target*dy_r_target);
        if (dist > maxOffset) {
            dx_r_target = dx_r_target / dist * maxOffset;
            dy_r_target = dy_r_target / dist * maxOffset;
        }

        // --- Apply subtle inter-eye influence (80/20) ---
        *dx_l = (int)(proximal_eye_weighting * dx_l_target + distal_eye_weighting * dx_r_target);
        *dy_l = (int)(proximal_eye_weighting * dy_l_target + distal_eye_weighting * dy_r_target);
        *dx_r = (int)(proximal_eye_weighting * dx_r_target + distal_eye_weighting * dx_l_target);
        *dy_r = (int)(proximal_eye_weighting * dy_r_target + distal_eye_weighting * dy_l_target);

    } else {
        // Autonomous mode (unchanged)
        if (*lookTimer <= 0) {
            int offset = outerEyeRadius / 3;
            int r = rand() % 6;
            if (r == 0 || r == 5) { *gazeX = 0; *gazeY = 0; }
            else if (r == 1) { *gazeX = offset; *gazeY = -offset; }
            else if (r == 2) { *gazeX = -offset; *gazeY = -offset; }
            else if (r == 3) { *gazeX = offset; *gazeY = offset; }
            else { *gazeX = -offset; *gazeY = offset; }
            *lookTimer = 2 + rand() % 5;
        } else {
            (*lookTimer)--;
        }
        *dx_l = *dx_r = *gazeX;
        *dy_l = *dy_r = *gazeY;
    }
}

// --- Function to draw eyes and pupils ---
// Draws open or closed eyes depending on state
// Handles blinking with timing and random triggers
void draw_eyes(Display *display, Window win, GC gc, EyeState *state, struct timespec *blinkStart,
                long *blinkDuration_us, int lx, int ly, int rx, int ry, int outerEyeRadius,
                int innerEyeRadius, int eyeThickness, int dx_l, int dy_l, int dx_r, int dy_r) {

    if (*state == STATE_BLINK) {
        // Check if blink duration is over
        struct timespec now;
        clock_gettime(CLOCK_MONOTONIC, &now);
        if (elapsed_us(*blinkStart, now) >= *blinkDuration_us) *state = STATE_IDLE;

        // Draw horizontal lines to represent closed eyes
        XSetLineAttributes(display, gc, eyeThickness, LineSolid, CapRound, JoinRound);
        XDrawLine(display, win, gc, lx - outerEyeRadius, ly, lx + outerEyeRadius, ly);
        XDrawLine(display, win, gc, rx - outerEyeRadius, ry, rx + outerEyeRadius, ry);
    } else {
        // --- Open eyes ---
        XSetLineAttributes(display, gc, eyeThickness, LineSolid, CapRound, JoinRound);

        // White eyeball
        XSetForeground(display, gc, WhitePixel(display, DefaultScreen(display)));
        XFillArc(display, win, gc, lx - outerEyeRadius, ly - outerEyeRadius, outerEyeRadius*2, outerEyeRadius*2, 0, 360*64);
        XFillArc(display, win, gc, rx - outerEyeRadius, ry - outerEyeRadius, outerEyeRadius*2, outerEyeRadius*2, 0, 360*64);

        // Black outline
        XSetForeground(display, gc, BlackPixel(display, DefaultScreen(display)));
        XDrawArc(display, win, gc, lx - outerEyeRadius, ly - outerEyeRadius, outerEyeRadius*2, outerEyeRadius*2, 0, 360*64);
        XDrawArc(display, win, gc, rx - outerEyeRadius, ry - outerEyeRadius, outerEyeRadius*2, outerEyeRadius*2, 0, 360*64);

        // Pupils
        XFillArc(display, win, gc, lx - innerEyeRadius + dx_l, ly - innerEyeRadius + dy_l, innerEyeRadius*2, innerEyeRadius*2, 0, 360*64);
        XFillArc(display, win, gc, rx - innerEyeRadius + dx_r, ry - innerEyeRadius + dy_r, innerEyeRadius*2, innerEyeRadius*2, 0, 360*64);

        // Pupils reflection (adds a glint effect)
        XSetForeground(display, gc, WhitePixel(display, DefaultScreen(display)));
        int reflRadius = innerEyeRadius / 1.05;
        XFillArc(display, win, gc, lx - reflRadius + dx_l, ly - reflRadius + dy_l, reflRadius*2, reflRadius*2, 25*64, 30*64);
        XFillArc(display, win, gc, rx - reflRadius + dx_r, ry - reflRadius + dy_r, reflRadius*2, reflRadius*2, 25*64, 30*64);

        XSetForeground(display, gc, BlackPixel(display, DefaultScreen(display)));

        // Random blink trigger (~3% chance per frame)
        if (rand() % 100 < RANDOM_BLINK_CHANCE) {
            *state = STATE_BLINK;
            blinkDuration_us = BLINK_MIN_US +
            rand() % (BLINK_MAX_US - BLINK_MIN_US + 1);
            *blinkDuration_us = BLINK_MIN_US + rand() % BLINK_MAX_US;
            clock_gettime(CLOCK_MONOTONIC, blinkStart);
        }
    }
}

// --- Function to draw mode text with fade ---
// Draws the mode text and gradually fades it to background color
void draw_mode_text(Display *display, Window win, GC gc, char *modeText, int *modeTextTimer, Colormap colormap, XColor bgColor) {
    if (*modeTextTimer > 0) {
        double alpha = (double)(*modeTextTimer) / MODE_TEXT_MAX_FRAMES; // fade factor
        int r_bg = bgColor.red >> 8, g_bg = bgColor.green >> 8, b_bg = bgColor.blue >> 8;
        int r = (int)(0 * alpha + r_bg * (1 - alpha));
        int g = (int)(0 * alpha + g_bg * (1 - alpha));
        int b = (int)(0 * alpha + b_bg * (1 - alpha));

        XColor fadeColor;
        fadeColor.red = r << 8;
        fadeColor.green = g << 8;
        fadeColor.blue = b << 8;
        fadeColor.flags = DoRed | DoGreen | DoBlue;
        XAllocColor(display, colormap, &fadeColor);

        XSetForeground(display, gc, fadeColor.pixel);
        XDrawString(display, win, gc, 10, 20, modeText, strlen(modeText));
        (*modeTextTimer)--; // decrease fade timer
    }
}

// --- Main program ---
int main() {
    srand(time(NULL));  // Seed randomness for blinking and autonomous gaze

    // --- Connect to the X server ---
    Display *display = XOpenDisplay(NULL);
    if (!display) { fprintf(stderr, "Cannot open X display\n"); return 1; }
    int screen = DefaultScreen(display);
    Window root = RootWindow(display, screen);

    // --- Create a simple window ---
    int win_width = WIN_WIDTH_DEFAULT;
    int win_height = WIN_HEIGHT_DEFAULT;
    Window win = XCreateSimpleWindow(display, root,
                                    0, 0, win_width, win_height,
                                    0, BlackPixel(display, screen), WhitePixel(display, screen));

    // --- Title and mode strings ---
    const char *baseTitle = "KuteSeePlusPlus";
    const char *mode1Text = "Follow Me Around!";   // mouse mode
    const char *mode2Text = "Do Your Thing!"; // random gaze mode

    char modeText[32] = "";
    int modeTextTimer = 0;
    int modeTextShow = 0;

    char title[64];
    snprintf(title, sizeof(title), "%s - %s", baseTitle, mode2Text); // default title
    XStoreName(display, win, title);

    // --- Listen for events (resize, key press, button press) ---
    XSelectInput(display, win, ExposureMask | StructureNotifyMask | KeyPressMask | ButtonPressMask);
    XMapWindow(display, win); // make window visible

    // --- Create graphics context for drawing ---
    GC gc = XCreateGC(display, win, 0, NULL);
    unsigned long black = BlackPixel(display, screen);
    unsigned long white = WhitePixel(display, screen);

    // --- Background color setup ---
    Colormap colormap = DefaultColormap(display, screen);
    XColor bgColor;
    XParseColor(display, colormap, "#D3D3D3", &bgColor); // light grey
    XAllocColor(display, colormap, &bgColor);
    unsigned long background = bgColor.pixel;

    // --- Eye state and mode initialization ---
    EyeState state = STATE_IDLE;
    EyeMode mode = MODE_AUTONOMOUS;
    struct timespec blinkStart;
    long blinkDuration_us = 0;

    int lookTimer = 0;
    int gazeX = 0, gazeY = 0;

    // --- Main loop (heartbeat of the program) ---
    while (1) {
        // --- Handle X11 events ---
        XEvent e;
        while (XPending(display)) {
            XNextEvent(display, &e);

            if (e.type == ConfigureNotify) { // window resize
                win_width = e.xconfigure.width;
                win_height = e.xconfigure.height;
            }

            if (e.type == KeyPress) { // space key toggles mode
                KeySym key = XLookupKeysym(&e.xkey, 0);
                if (key == XK_space) toggle_mode(&mode, modeText, display, win, baseTitle, mode1Text, mode2Text, &modeTextTimer);
                modeTextShow = 1; // mark text to show
            }

            if (e.type == ButtonPress && e.xbutton.button == Button3) { // right-click toggles mode
                toggle_mode(&mode, modeText, display, win, baseTitle, mode1Text, mode2Text, &modeTextTimer);
                modeTextShow = 1;
            }
        }

        // --- Compute scaling based on window size ---
        double scale_w = win_width / SCALE_W_DIV;
        double scale_h = win_height / SCALE_H_DIV;
        double scale = (scale_w < scale_h ? scale_w : scale_h);

        // --- Compute face geometry ---
        int cx = win_width / 2;
        int cy = win_height / 2;
        int eyeOffsetX = 3 * scale;
        int eyeOffsetY = 2 * scale;
        int outerEyeRadius = 1.25 * scale;
        int innerEyeRadius = 0.666 * scale;
        int smileWidth = 8 * scale;
        int smileHeight = 2.5 * scale;
        int smileThickness = scale / 9;
        int eyeThickness = 4 * smileThickness / 5;

        int lx = cx - eyeOffsetX, ly = cy - eyeOffsetY; // left eye center
        int rx = cx + eyeOffsetX, ry = cy - eyeOffsetY; // right eye center

        int dx_l = 0, dy_l = 0, dx_r = 0, dy_r = 0; // pupil offsets

        // --- Compute pupil positions ---
        compute_pupil_offsets(mode, display, win, lx, ly, rx, ry, outerEyeRadius, innerEyeRadius,
                                &dx_l, &dy_l, &dx_r, &dy_r, &lookTimer, &gazeX, &gazeY);

        // --- Clear the window for new frame ---
        XSetForeground(display, gc, background);
        XFillRectangle(display, win, gc, 0, 0, win_width, win_height);

        // --- Draw smile ---
        XSetForeground(display, gc, black);
        XSetLineAttributes(display, gc, smileThickness, LineSolid, CapRound, JoinRound);
        XDrawArc(display, win, gc, cx - smileWidth/2, cy, smileWidth, smileHeight, 180*64, 180*64);

        // --- Draw eyes and pupils ---
        draw_eyes(display, win, gc, &state, &blinkStart, &blinkDuration_us,
                    lx, ly, rx, ry, outerEyeRadius, innerEyeRadius, eyeThickness,
                    dx_l, dy_l, dx_r, dy_r);

        // --- Draw mode text if active ---
        if (modeTextShow == 1){
            draw_mode_text(display, win, gc, modeText, &modeTextTimer, colormap, bgColor);
            modeTextShow = 0; // reset flag
        }

        // --- Flush drawing commands to the X server ---
        XFlush(display);
        usleep(REFRESH_US); // control frame rate
    }

    // --- Cleanup (never reached in this infinite loop) ---
    XFreeGC(display, gc);
    XDestroyWindow(display, win);
    XCloseDisplay(display);
    return 0;
}
