# Session notes — 2026-10-11

One long session: browser flasher, two firmware features, Wallas hardware docs with a safety
disclaimer, MIT license, repo cleanup. Full detail is in [FSD_RemoteStart_CHANGELOG.md](FSD_RemoteStart_CHANGELOG.md)
v1.54–v1.61; this file is the hand-over: what is where, what is verified, what is open.

## Update 2026-12-26, later — generator timer (read first — newest)

**Production now:** MasterRemote **1.10.0** (flashed 16:21 after the timed run ended; running
`app1`, same build as release `master-v1.10.0`), SlaveWallas 1.8.1, SlaveHonda 1.5.0. ESPNowRelay
(.103) still offline. Live state at the last check: generator off, heater idle.

**What was built and shipped**
- **Generator weekly timer + timed manual run**, MasterRemote 1.10.0. Master only; SlaveHonda is
  not told about either. Spec §3.6, changelog v1.64, FSD version 1.64. Web tab "Generator Timer".
  A physical switch that is on keeps the generator running; the timer and the run can't cancel it.
- **Timed run UI:** -5 / +5 minute buttons beside the minutes box; Cancel is red while a run is
  active and grey otherwise.
- **Shared logic:** `MasterRemote/main/honda_schedule.h` holds the window rule, the timed-run check
  and the Honda command, with no ESP-IDF includes. Both the firmware and the host test build it.
- **Host test:** `MasterRemote/tests/host/test_honda_schedule.c`, 42 checks, 0 failed on the local
  compiler. Run in CI by `.github/workflows/host-tests.yml` on push to `master`/`honda-timer` and on
  pull requests.
- **Commits on `honda-timer`, fast-forwarded into `master` and pushed (`master` = `a9c96a6`):**
  `99bd0ac` (timer + timed run), `d5b258c` (shared header + host test), `2365e73` (CI workflow),
  `a9c96a6` (-5/+5 buttons, red Cancel).
- **Release** `master-v1.10.0` (not latest), asset `MasterRemote_v1.10.0.bin`, sha256 `568a0ee3…`.

**Hardware results (production Master, 2026-12-26)**
- Flash: the first OTA upload returned curl exit 56 with no HTTP reply, but the Master had taken
  the image. Checked `/api/version` before doing anything else, as with the earlier timeouts.
- **Timed run, 30 minutes:** started from the UI, ran with the countdown, and the generator stopped
  when it reached 0 (16:20:35).
- **Weekly window, Saturday 16:32–16:33:** start command on at about 16:32:25, engine running by
  16:32:42, command off at about 16:33:33. Sampled every ~17 s. The Honda timer table is still set to
  Saturday 16:32–16:33 and will fire again next Saturday.
- **Not yet tested on hardware:** the Cancel button, the -5 / +5 buttons, and a timed run cancelled
  early.

**Tooling**
- A host C compiler is installed at `D:\tools\winlibs\mingw64\bin` (WinLibs, MinGW-w64 gcc 16.2.0).
  The winget install was stuck and was stopped; the zip was downloaded from the `brechtsanders/winlibs_mingw`
  release and unpacked there.

**Stale line from earlier today:** the "Production now" paragraph of the 2026-12-26 section below
still says MasterRemote 1.9.0 — that was true before the update and is kept as history.

## Update 2026-12-26 (earlier)

**Production at that point:** MasterRemote 1.9.0 (updated today), SlaveWallas
1.8.1 (updated today, from 1.8.0), SlaveHonda 1.5.0 (updated today, after three OTA attempts).
ESPNowRelay (.103) is offline; its version is unknown, and it is not in the path while offline.
All three answering units are on v1.36.0 firmware.

**Shipped today**

| Item | Commit / tag | What |
|------|--------------|------|
| SlaveWallas 1.8.1 | `105b387`, tag `wallas-v1.8.1` | Debug tab GPIO poll every 500 ms, so the onboard LED's blink shows. FSD v1.63, changelog v1.63. Release `wallas-v1.8.1` (not latest) with `SlaveWallas_v1.8.1.bin`. |
| Session notes | `77ae9cd` | Production IPs and versions from 2026-12-21 (previous entry). |

Commits `187d6d5` and `40a7b89` were rewritten to the GitHub noreply author
(`7194159+SEspe@users.noreply.github.com`) because GitHub's email-privacy rule (GH007) blocked the
push. Both are now on `origin/session-notes-2026-12-21`; the original author email is in the
pushed history of `master` (`6c13e89` and earlier).

**OTA results, 2026-12-26**
- MasterRemote 1.6.15 → 1.9.0: first attempt accepted, came back within about a minute. Roster intact.
- SlaveWallas 1.8.0 → 1.8.1 build: accepted; the Wallas timer is now present (`rev:1`, copied from Master).
- SlaveHonda 1.4.13 → 1.5.0 (`SlaveHonda_v1.5.0.bin`, sha256 `de2971eb…`, same file as in release
  v1.36.0): attempts 1 and 2 returned HTTP 500 "OTA failed", and the unit stayed on 1.4.13 (`app0`).
  A 1.4.13 upload succeeded (test, so activation works in principle). Attempt 3 succeeded and the
  unit ran 1.5.0 from `app0`. The cause of the first two failures is **not known**. Both were on a weak
  link (-82 to -88 dBm); the release file checks out with esptool (valid checksum and hash). A serial
  log would settle it, and USB is not possible on the unit.
- Rebuild of SlaveHonda 1.5.0 from tag `v1.36.0` (1,096,352 bytes) differs from the release file
  (1,089,328 bytes), as expected for a different compile date. Not used.

**Antenna test:** moving the AP antenna did not clearly improve SlaveHonda's signal. Its own reading
went from -80 to -82/-84 dBm; the Master's view went from -90/-92 to -87/-88 dBm.

**Test start/stop:** the generator was started manually as a test after the update; SlaveHonda
was then stopped through MasterRemote `/api/honda/stop` (HTTP 200). A test start of SlaveWallas
stopped at once; the user stopped it by hand. Note: after the Honda reboot, MasterRemote still had
`gHS:true` (start commanded) for a while; the cause of that command is not known.

**Observed, not caused by today's update:** the Master's weekly timer changed between the morning
read and later on 2026-12-26. Sunday went from disabled 12:00–23:00 to enabled 04:00–09:0x. Thu/Fri
in the 2026-12-21 notes do not match the live table; neither is enabled. Check the Weekly Timer tab.

**Open**
1. ESPNowRelay (.103) is offline. When it returns, update it to 1.3.0.
2. SlaveHonda's Wi-Fi is weak (-82 to -88 dBm). Fix the antenna or placement before the next OTA.
3. Cause of the first two SlaveHonda 1.5.0 OTA failures is unknown (needs serial log).
4. SlaveHonda's Debug tab probably has the same 2 s GPIO poll as SlaveWallas had. Parked by request.
5. `session-notes-2026-12-21` is not merged into `master` (it holds these notes and the SlaveWallas
   1.8.1 change). Merge or PR when wanted; `master` already has the generator timer.
6. Generator Timer: test the Cancel button, the -5 / +5 buttons, and cancelling a run early on the
   Master. Each of these starts the real generator, so do it with the user present.
7. Check the first `host-tests` CI run on `master` (started by the fast-forward push).
8. Decide whether to clear the Saturday 16:32–16:33 Honda timer window.

## Update 2026-12-21 (newer than the rest of this file)

**Production IPs (static, confirmed live):** MasterRemote 192.168.1.100, SlaveHonda .101,
SlaveWallas .102, ESPNowRelay .103. Read-only check on 2026-12-21:

| IP | Unit | Installed | Notes |
|----|------|-----------|-------|
| .100 | MasterRemote | 1.6.15 | answering |
| .101 | SlaveHonda | 1.4.13 | answering |
| .102 | SlaveWallas | 1.6.13 | answering; **`cmd:true`, `relay:true` at check time — don't reboot/OTA while active** |
| .103 | ESPNowRelay | — | no HTTP answer; powered down or off-network (unknown) |

None of the production units is on v1.36.0 yet.

**Weekly timer — Master's midnight behaviour (answered from code, not bench-tested):** the
Master's evaluation wraps past midnight (`cur >= start || cur < stop`), identical in v1.34.0
(the release that ships MasterRemote 1.6.15) and in HEAD. A window that ends at `00:00` is
therefore active until 23:59:59 and the next day's window takes over at midnight with no
switch. Ending a day at `23:59` leaves a ~60 s gap (relay off 23:59:00–23:59:59). **Advice:
end a day's window at 00:00 when the next day starts at 00:00.** The user's current production
timer (Master, read 2026-12-21): Thu enabled 06:00–00:00, Fri enabled 00:00–15:00; Sun/Mon/Tue/Wed
disabled or as listed on `/api/timer` (Mon 04:30–15:00 enabled).

**Correction to the earlier notes:** production SlaveWallas **1.6.13 has no weekly timer and no
standalone fallback** (`/api/timer` returns 404). The standalone + timer-sync behaviour described
above exists only in SlaveWallas 1.8.0+ (v1.36.0 and later). Until .102 is updated, if the Master
drops out, the heater has no schedule.

**Bench SlaveWallas (192.168.10.220)** did not answer when checked, so the new timer could not be
compared with the Master's table.

**Still to do:** update production (.100–.102, and .103 if it is installed) to v1.36.0, starting
with the three that answer, after .102 is idle. Confirm the .103 status with the user.

## Shipped today

| FSD | Commit / tag | What |
|-----|--------------|------|
| v1.54 | `dbcd302` | **Browser flasher** at https://sespe.github.io/RemoteStart/ — esp-web-tools, one button per unit, rebuilt from `master` by `webflash-pages.yml` (BirdBox pattern). Pages source = GitHub Actions. Also fixed the release notes' USB instructions (app-only `write_flash 0x10000` doesn't boot a blank board). |
| v1.55 | `e744ee2`, `master-v1.7.0` | **MasterRemote inputs:** internal pull-ups on GPIO15/GPIO4 (an absent interface board now reads idle, not "start"), and a Debug-tab **Input Sources** enable mask (`/api/inputs/set?mask=0-15`, NVS `inen`, default all on). All recompute sites go through `honda_cmd_compute()`/`wallas_cmd_compute()`. |
| v1.56 | `12aaef9`, **`v1.35.0`** | **SlaveWallas standalone** + **weekly timer on both units, synced** over ESP-NOW (newest edit wins), SlaveWallas Start/Stop buttons, self-refreshing Weekly Timer tabs. MasterRemote 1.8.2, SlaveWallas 1.7.2, ESPNowRelay 1.2.0, SlaveHonda 1.4.13 (unchanged). FSD §3.5. |
| v1.57 | `f2c2c97`, `fbca35c` | **Wallas wiring** in the hardware guide §3.1–3.2: older **Wallas M26**, 12 V block 6 −, 5 +, 4 joined to 5 = on. Planned ESP32-C6 single-relay module: supply 5/6, COM→5, **NO**→4, ≥ 0.7 mm². |
| v1.58 | `340985e` | Removed the five unused Arduino `.ino` sketches (last in `fbca35c`). |
| v1.59 | `a376c1f` | **Safety precautions + at-your-own-risk disclaimer** for connecting SlaveWallas to a heater: CAUTION block opening Hardware Guide §3, banner at the top of the guide, README "Safety and disclaimer" section. |
| — | `cccbd90` | Hardware guide §3.2 links an **example (unverified) eBay listing** for the relay module. |
| v1.60 | `fd59711` | **MIT license** (`LICENSE`, as BirdBox); README License section excludes the two third-party images. |
| — | `9b18acf` | README **screenshots** of SlaveWallas (standalone Status tab, Weekly Timer tab), taken by the user on 1.7.2; stored in `docs/screenshots/`. |
| v1.61 | `7a628cf`, **`v1.36.0`** | **`<unit>.local` + self-redirecting setup page:** DHCP hostname + mDNS on all four units (`masterremote`, `slavehonda`, `slavewallas`, `espnowrelay`); after Connect & Save / Save & Apply the Saved! page polls `<unit>.local` and opens it by itself; a note under each save button says so. MasterRemote 1.9.0, SlaveHonda 1.5.0, SlaveWallas 1.8.0, ESPNowRelay 1.3.0. The browser flasher serves these builds. |
| — | `79b3815` | README Build & Flash: setup walk-through with each unit's `.local` address, when `.local` works, and two flasher troubleshooting notes ("Failed to initialize" → BOOT+EN; port busy → close the flasher's Logs & console). OTA section uses `<unit>.local`. |
| v1.62 | `683ae4f` | **Relay module's relay = GPIO19, active HIGH** (three Start/Stop pulses → three clicks, user confirmed). The board runs standard SlaveWallas firmware; the bench SlaveWallas (.220) **is** this relay module. |

## Decisions the user made (don't re-ask)

- **Standalone is automatic:** 30 s without a Master beacon, or none since boot.
- **Master lost while heating:** fall back to SlaveWallas's own timer/buttons; heater off unless
  one of those wants it.
- **Timer conflicts:** last edit wins (rev = edit's NTP epoch, never below rev + 1).
- **SlaveWallas buttons with Master present** act exactly like Master's own web Start/Stop.
- **Clock:** NTP per unit, no timer before first sync, no RTC / no time-from-Master — "OK for now".
- **Manual-switch fail-safe:** firmware mask now; rewiring each switch to its other contact
  (ground = On, read inverted) is the real fix, at a later hardware visit.
- **Wallas wiring:** relay **NO** across terminals 4–5, board powered from 5/6 (the user's own
  description of their M26). Every Wallas wiring text must carry the safety precautions and the
  at-your-own-risk disclaimer (Hardware Guide §3, README `#safety`).
- **License:** MIT, "Copyright (c) 2026 SEspe", as BirdBox. The two third-party images in
  `docs/hardware/` are excluded in the README's License section.

## Test bench (192.168.10.x)

| Unit | IP | MAC | Firmware |
|------|----|-----|----------|
| MasterRemote (spare board) | 192.168.10.224 | `30:AE:A4:4B:E1:78` | 1.8.2, input mask 5 (manual switches off — nothing wired) |
| SlaveWallas | 192.168.10.220 (`slavewallas.local`) | `98:A3:16:9D:8D:0C` | 1.8.0 — the user did a full erase + flash round trip with the browser flasher on COM13 (native USB) and set it up again through the portal; it came back on `slavewallas.local`. The erase wiped its timer table (the test MasterRemote's newer copy will sync back). |

At the end of the session the test MasterRemote (.224) was **unplugged** and SlaveWallas was
running standalone. Timer table: Sun 19:24–19:26 and Mon 19:22–19:25 saved but unticked, all
other days empty, last change 19:41:07.

A third bare ESP32 (`30:ae:a4:4c:31:b0`) was probed on COM12; its auto-reset doesn't work —
hold BOOT, tap EN, release BOOT before flashing. The test MasterRemote beacons on channel 6:
if the real MasterRemote goes quiet > 30 s, a real slave in radio range could adopt it.

**The user tests on the bench in parallel.** The timer entries there are theirs (Sun 19:24–19:26,
Mon 19:22–19:25, both unticked now). Ask before editing them; I overwrote Wednesday twice today
and had to clean up.

## Verified on the bench

- Browser flasher: full erase + flash of MasterRemote and SlaveWallas, first-boot portal, pairing.
- 1.7.0 inputs: GPIO4/15 read 0 → 1 with nothing connected; mask 5 dropped both commands and the
  slave relay; bad mask → 400; survives reboot.
- Standalone: Start/Stop through Master; timer sync both ways in ~2 s; Master unplugged →
  `sa:true`, local Start/Stop drive the relay, a window covering "now" switched it on (`ta:true`);
  boot with no Master → standalone; Master back → follows it and has the standalone edits.

## Still open

1. **Production units are NOT updated** — latest release is **v1.36.0**. .100–.103 still run MasterRemote 1.6.15,
   SlaveHonda 1.4.13, SlaveWallas 1.6.13, ESPNowRelay 1.1.9 (1.1.12 never installed; it was
   offline 2026-08-08). Update to **v1.36.0** from each OTA tab. **If ESPNowRelay is in the path,
   update it with the others** — an old relay drops the new timer/button messages (sizes 71/33).
   Check SlaveWallas `/api/status` for an active command before rebooting it.
2. **Untested:** `.local` names and the redirect on MasterRemote, SlaveHonda and ESPNowRelay (built, not run — verified only on SlaveWallas); a local Start made while standalone being handed to Master when it returns;
   anything through ESPNowRelay (no relay on the bench).
3. **New SlaveWallas board (ESP32-C6 relay module): relay GPIO found — GPIO19**, works with the
   standard firmware. Remaining: wire it to the Wallas M26 (Hardware Guide §3.2 — read the
   safety block first) and test at the heater while present.
4. Manual-switch rewiring (above). Fix the redrawn MasterRemote schematic (hardware guide §6).
5. FSD §12 still says MasterRemote's `max_uri_handlers` is 22 (it's 32) — stale line.

## What went wrong today (lessons)

- **"COM port taken"** was the user's own Chrome tab: the web flasher's **Logs & console** view holds the port while open. Check with a .NET `SerialPort.Open()` test; don't kill Chrome (it closes every tab) — ask the user to close the dialog/tab or replug.

- An inline Python edit wrote a **literal NUL byte** into `web_server.c` (`'\\0'` inside a
  heredoc'd triple-quoted string). Long patch scripts go in a scratchpad file, not a heredoc.
- `re.sub` with `\"` in the replacement left stray backslashes; read back after regex edits.
- Editing the test bench's timer while the user was also using it.
- The "Failed to initialize" web-flasher error was the board's auto-reset, not the page —
  reproduce with esptool before blaming the flasher.
