#pragma once
/*
 * Pure scheduling logic for the MasterRemote generator (Honda) timer and timed
 * manual run (MasterRemote 1.10.0, FSD §3.6). No ESP-IDF includes, so the same
 * code is compiled into the firmware (main.c) and into the host test in
 * MasterRemote/tests/host/ on a PC.
 *
 * HS_IRAM is IRAM_ATTR on the device (the GPIO ISRs call hs_honda_cmd via
 * honda_cmd_compute) and empty on the host.
 */
#include <stdbool.h>
#include <stdint.h>

#ifndef HS_IRAM
#define HS_IRAM
#endif

typedef struct {
    bool    enabled;
    uint8_t start_hh, start_mm;
    uint8_t stop_hh,  stop_mm;
} hs_day_t;

/* True when (hour, minute) falls inside the day's window [start, stop).
 * A window whose stop is earlier than its start wraps past midnight.
 * start == stop is an empty window and is never active. */
static inline bool hs_window_active(const hs_day_t *d, int hour, int minute)
{
    if (!d->enabled) return false;
    int cur_min   = hour * 60 + minute;
    int start_min = d->start_hh * 60 + d->start_mm;
    int stop_min  = d->stop_hh  * 60 + d->stop_mm;
    return (start_min <= stop_min)
        ? (cur_min >= start_min && cur_min < stop_min)
        : (cur_min >= start_min || cur_min < stop_min);
}

/* A timed manual run is in progress while now is before its end time.
 * until_us == 0 means no run. */
static inline bool hs_timed_active(int64_t now_us, int64_t until_us)
{
    return until_us != 0 && now_us < until_us;
}

/* Combined generator start command. The Victron input is active LOW (opto
 * open collector); the manual switch reads HIGH when On. Each physical input
 * counts only when its enable bit is set. The timer, the timed run and the web
 * Start/Stop button are extra sources; none of them can cancel a physical
 * switch that is On. */
HS_IRAM static inline bool hs_honda_cmd(bool en_start,  bool start_pin_level,
                                        bool en_manual, bool manual_pin_level,
                                        bool web, bool timer, bool timed)
{
    return (en_start  && !start_pin_level)  ||
           (en_manual &&  manual_pin_level) ||
           web || timer || timed;
}
