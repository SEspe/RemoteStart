/*
 * Host test for the MasterRemote generator timer and timed run (MasterRemote 1.10.0).
 * Compiles the same honda_schedule.h the firmware uses, so no ESP-IDF is needed.
 *
 * Build and run from this folder:
 *   gcc -std=c99 -Wall -Wextra -Werror -I../../main test_honda_schedule.c -o test_honda_schedule
 *   ./test_honda_schedule
 */
#include <stdio.h>
#include <stdlib.h>
#include "honda_schedule.h"

static int g_checks = 0, g_fails = 0;

#define CHECK(cond, what)                                                  \
    do {                                                                   \
        g_checks++;                                                        \
        if (!(cond)) {                                                     \
            g_fails++;                                                     \
            printf("FAIL line %d: %s\n", __LINE__, what);                  \
        }                                                                  \
    } while (0)

static hs_day_t day(bool en, int sh, int sm, int ph, int pm)
{
    hs_day_t d = { en, (uint8_t)sh, (uint8_t)sm, (uint8_t)ph, (uint8_t)pm };
    return d;
}

static void test_window_basic(void)
{
    hs_day_t d = day(true, 10, 0, 11, 0);
    CHECK(!hs_window_active(&d,  9, 59), "10:00 window: 09:59 is off");
    CHECK( hs_window_active(&d, 10,  0), "10:00 window: 10:00 is on");
    CHECK( hs_window_active(&d, 10, 59), "10:00 window: 10:59 is on");
    CHECK(!hs_window_active(&d, 11,  0), "10:00 window: stop is exclusive (11:00 off)");
    CHECK(!hs_window_active(&d, 23, 30), "10:00 window: evening is off");
}

static void test_window_disabled(void)
{
    hs_day_t d = day(false, 10, 0, 11, 0);
    CHECK(!hs_window_active(&d, 10, 30), "disabled day never active, even inside its times");
}

static void test_window_midnight_wrap(void)
{
    hs_day_t d = day(true, 23, 58, 0, 2);
    CHECK(!hs_window_active(&d, 23, 57), "wrap 23:58-00:02: 23:57 is off");
    CHECK( hs_window_active(&d, 23, 58), "wrap 23:58-00:02: 23:58 is on");
    CHECK( hs_window_active(&d, 23, 59), "wrap 23:58-00:02: 23:59 is on");
    CHECK( hs_window_active(&d,  0,  0), "wrap 23:58-00:02: 00:00 is on");
    CHECK( hs_window_active(&d,  0,  1), "wrap 23:58-00:02: 00:01 is on");
    CHECK(!hs_window_active(&d,  0,  2), "wrap 23:58-00:02: 00:02 is off");
    CHECK(!hs_window_active(&d, 12,  0), "wrap 23:58-00:02: noon is off");
}

static void test_window_ends_at_midnight(void)
{
    /* The notes' advice: a day ending at 00:00 runs until 23:59:59, no gap. */
    hs_day_t d = day(true, 6, 0, 0, 0);
    CHECK( hs_window_active(&d, 23, 59), "06:00-00:00: 23:59 is on");
    CHECK(!hs_window_active(&d,  0,  0), "06:00-00:00: 00:00 is off (stop exclusive)");
    CHECK(!hs_window_active(&d,  5, 59), "06:00-00:00: 05:59 is off");
}

static void test_window_empty(void)
{
    hs_day_t d = day(true, 0, 0, 0, 0);
    int h, m, any = 0;
    for (h = 0; h < 24; h++)
        for (m = 0; m < 60; m++)
            if (hs_window_active(&d, h, m)) any = 1;
    CHECK(!any, "start == stop is an empty window (never active)");
}

static void test_window_full_day(void)
{
    /* 00:00 to 23:59 covers every minute except the last one. */
    hs_day_t d = day(true, 0, 0, 23, 59);
    CHECK( hs_window_active(&d,  0,  0), "00:00-23:59: first minute on");
    CHECK( hs_window_active(&d, 23, 58), "00:00-23:59: 23:58 on");
    CHECK(!hs_window_active(&d, 23, 59), "00:00-23:59: last minute off");
}

static void test_timed(void)
{
    const int64_t s = 1000000;   /* 1 s in microseconds */
    CHECK(!hs_timed_active(0,        0),           "no timed run when until == 0");
    CHECK(!hs_timed_active(123 * s,  0),           "no timed run when until == 0 (later now)");
    CHECK( hs_timed_active(100 * s, 220 * s),      "timed run active before its end");
    CHECK(!hs_timed_active(220 * s, 220 * s),      "timed run ends exactly at until");
    CHECK(!hs_timed_active(300 * s, 220 * s),      "timed run over after its end");
}

/* Honda command: (en_start, start_pin_level, en_manual, manual_pin_level, web, timer, timed) */
static void test_command_sources(void)
{
    /* Nothing asking: off. */
    CHECK(!hs_honda_cmd(true, true, true, false, false, false, false), "no source: off");

    /* Victron input is active LOW. */
    CHECK( hs_honda_cmd(true, false, true, false, false, false, false), "Victron LOW + enabled: on");
    CHECK(!hs_honda_cmd(false, false, true, false, false, false, false), "Victron LOW but disabled: off");
    CHECK(!hs_honda_cmd(true, true, true, false, false, false, false),  "Victron HIGH (idle): off");

    /* Manual switch reads HIGH when On. */
    CHECK( hs_honda_cmd(true, true, true, true, false, false, false),  "manual HIGH + enabled: on");
    CHECK(!hs_honda_cmd(true, true, false, true, false, false, false), "manual HIGH but disabled: off");

    /* The three extra sources each start the generator alone. */
    CHECK( hs_honda_cmd(false, true, false, false, true,  false, false), "web Start alone: on");
    CHECK( hs_honda_cmd(false, true, false, false, false, true,  false), "weekly timer alone: on");
    CHECK( hs_honda_cmd(false, true, false, false, false, false, true ), "timed run alone: on");
}

/* "Switch wins": a physical switch that is On keeps the generator running,
 * whatever the timer or timed run says. */
static void test_switch_wins(void)
{
    /* Manual switch On, timed run cancelled, timer off: still on. */
    CHECK(hs_honda_cmd(true, true, true, true, false, false, false),
          "switch On keeps generator on after timed run cancelled");
    /* Manual switch On, weekly window ended: still on. */
    CHECK(hs_honda_cmd(true, true, true, true, false, false, false),
          "switch On keeps generator on after weekly window ends");
    /* Victron input LOW: still on when the timer ends. */
    CHECK(hs_honda_cmd(true, false, false, false, false, false, false),
          "Victron LOW keeps generator on after weekly window ends");
    /* Once no source is asking, it turns off. */
    CHECK(!hs_honda_cmd(true, true, true, false, false, false, false),
          "all sources released: off");
}

/* Timer and timed run together: the generator stays on until both are done. */
static void test_timer_and_timed_together(void)
{
    CHECK( hs_honda_cmd(false, true, false, false, false, true,  true ), "timer + timed: on");
    CHECK( hs_honda_cmd(false, true, false, false, false, false, true ), "timed still running after timer ends: on");
    CHECK( hs_honda_cmd(false, true, false, false, false, true,  false), "timer still running after timed run ends: on");
    CHECK(!hs_honda_cmd(false, true, false, false, false, false, false), "timer and timed both done: off");
}

int main(void)
{
    test_window_basic();
    test_window_disabled();
    test_window_midnight_wrap();
    test_window_ends_at_midnight();
    test_window_empty();
    test_window_full_day();
    test_timed();
    test_command_sources();
    test_switch_wins();
    test_timer_and_timed_together();

    printf("%d checks, %d failed\n", g_checks, g_fails);
    return g_fails ? EXIT_FAILURE : EXIT_SUCCESS;
}
