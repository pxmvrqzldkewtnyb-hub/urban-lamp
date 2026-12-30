#include <gb/gb.h>
#include <gbdk/console.h>
#include <stdio.h>
#include <string.h>

/*
 * Pocket Home OS - compact Game Boy home/menu prototype.
 * Target: GBDK-2020 / classic Game Boy.
 *
 * Hardware limits:
 * - Standard Game Boy hardware has no real-time clock. The clock below is
 *   an uptime/stopwatch-style counter and resets when the console powers off.
 * - Camera capture requires Game Boy Camera hardware and mapper support.
 * - Printing requires a Game Boy Printer and a serial-print implementation.
 *   These features are shown as hardware-dependent screens, not emulated.
 * - Notes and sheet cells in this small starter build are volatile RAM data.
 */

#define APP_COUNT 8
#define NOTE_LEN 48
#define SHEET_ROWS 5
#define SHEET_COLS 4

static const char *app_names[APP_COUNT] = {
    "CLOCK", "NOTES", "CALENDAR", "SHEET",
    "CAMERA", "ALBUM", "PRINT", "ABOUT"
};

static UINT8 selected = 0;
static UINT8 seconds_count = 0;
static UINT8 frame_count = 0;
static UINT8 note_count = 0;
static char notes[4][NOTE_LEN];
static char cells[SHEET_ROWS][SHEET_COLS][8];

static void wait_frames(UINT8 frames) {
    UINT8 i;
    for (i = 0; i < frames; ++i) wait_vbl_done();
}

static void clear_screen(void) {
    cls();
}

static void draw_home(void) {
    UINT8 i;
    clear_screen();
    printf("  POCKET HOME OS\n");
    printf("--------------------\n\n");
    printf("    GAME BOY HOME\n\n");
    for (i = 0; i < APP_COUNT; ++i) {
        if (i == selected) printf(" > ");
        else printf("   ");
        printf("%s\n", app_names[i]);
    }
    printf("\n\nUP/DOWN: SELECT\nA: OPEN  B: BACK\n");
}

static void wait_for_release(void) {
    waitpadup();
}

static void screen_clock(void) {
    UINT8 running = 1;
    UINT8 local_frames = 0;
    UINT16 elapsed = 0;
    while (running) {
        clear_screen();
        printf("       CLOCK\n");
        printf("--------------------\n\n");
        printf(" SESSION TIMER\n\n");
        printf("   %02u:%02u\n", (UINT8)(elapsed / 60), (UINT8)(elapsed % 60));
        printf("\nA: START/PAUSE\n");
        printf("B: RESET / BACK\n");
        {
            UINT8 key = joypad();
            if (key & J_A) {
                wait_for_release();
                while (!(joypad() & J_B)) {
                    wait_vbl_done();
                    local_frames++;
                    if (local_frames >= 60) {
                        local_frames = 0;
                        elapsed++;
                    }
                    if (joypad() & J_A) break;
                }
                wait_for_release();
            }
            if (key & J_B) {
                wait_for_release();
                running = 0;
            }
        }
        wait_frames(2);
    }
}

static void screen_notes(void) {
    UINT8 i;
    UINT8 key;
    clear_screen();
    printf("        NOTES\n");
    printf("--------------------\n\n");
    printf("Saved notes: %u/4\n\n", note_count);
    for (i = 0; i < note_count; ++i) {
        printf("%u. %s\n", i + 1, notes[i]);
    }
    printf("\nA: ADD DEMO NOTE\n");
    printf("B: BACK\n");
    key = waitpad(J_A | J_B);
    if (key & J_A) {
        if (note_count < 4) {
            strcpy(notes[note_count], "NEW NOTE");
            note_count++;
        }
        wait_for_release();
    }
}

static void screen_calendar(void) {
    clear_screen();
    printf("      CALENDAR\n");
    printf("--------------------\n\n");
    printf("      MONTH VIEW\n\n");
    printf(" S  M  T  W  T  F  S\n");
    printf("                   1\n");
    printf(" 2  3  4  5  6  7  8\n");
    printf(" 9 10 11 12 13 14 15\n");
    printf("16 17 18 19 20 21 22\n");
    printf("23 24 25 26 27 28 29\n");
    printf("30 31\n\n");
    printf("Demo month: 31 days\n");
    printf("B: BACK\n");
    waitpad(J_B);
    wait_for_release();
}

static void screen_sheet(void) {
    UINT8 r, c;
    clear_screen();
    printf("     MINI SHEET\n");
    printf("--------------------\n\n");
    printf("     A    B    C    D\n");
    for (r = 0; r < SHEET_ROWS; ++r) {
        printf("%u ", r + 1);
        for (c = 0; c < SHEET_COLS; ++c) {
            if (cells[r][c][0] == 0) printf("  -  ");
            else printf("%-5s", cells[r][c]);
        }
        printf("\n");
    }
    printf("\nRAM demo grid: 4 x 5\n");
    printf("A: ADD SAMPLE VALUE\n");
    printf("B: BACK\n");
    if (waitpad(J_A | J_B) & J_A) {
        strcpy(cells[0][0], "1");
        wait_for_release();
    }
}

static void hardware_screen(const char *name, const char *message) {
    clear_screen();
    printf("       %s\n", name);
    printf("--------------------\n\n");
    printf("%s\n\n", message);
    printf("Requires matching\n");
    printf("external hardware.\n\n");
    printf("B: BACK\n");
    waitpad(J_B);
    wait_for_release();
}

static void screen_about(void) {
    clear_screen();
    printf("       ABOUT\n");
    printf("--------------------\n\n");
    printf("POCKET HOME OS\n");
    printf("Compact GB build\n\n");
    printf("Target ROM: under\n");
    printf("130 KB (estimate)\n\n");
    printf("B: BACK\n");
    waitpad(J_B);
    wait_for_release();
}

static void open_selected(void) {
    switch (selected) {
        case 0: screen_clock(); break;
        case 1: screen_notes(); break;
        case 2: screen_calendar(); break;
        case 3: screen_sheet(); break;
        case 4: hardware_screen("CAMERA", "Game Boy Camera\nhardware required.");
                break;
        case 5: hardware_screen("ALBUM", "Photo storage needs\ncamera + SRAM support.");
                break;
        case 6: hardware_screen("PRINT", "Game Boy Printer\nhardware required.");
                break;
        default: screen_about(); break;
    }
}

void main(void) {
    DISPLAY_ON;
    SHOW_BKG;
    wait_frames(30);

    while (1) {
        draw_home();
        {
            UINT8 key = joypad();
            if (key & J_UP) {
                if (selected == 0) selected = APP_COUNT - 1;
                else selected--;
                wait_for_release();
            } else if (key & J_DOWN) {
                selected++;
                if (selected >= APP_COUNT) selected = 0;
                wait_for_release();
            } else if (key & J_A) {
                wait_for_release();
                open_selected();
            }
        }
        wait_frames(3);
    }
}
