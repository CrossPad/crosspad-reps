# REPS

Finger-drumming lessons for the CrossPad. The one app of the **reps** firmware
kit.

A lesson is one bar of 16 sixteenths that loops; every pass is one **rep**.
REPS judges each hit against the click, counts reps, raises the tempo after
clean reps in practice and gives 1-3 stars for a scored run of four reps.

- **15 courses, 117 lessons** (LV 1-7): First Beats, Hats & Groove, Rock, Hip
  Hop, Boom Bap, Reggae, Funk & Ghosts, Latin, Trap, Garage, Afro, DnB, Finger
  Skills, Polyrhythm, Full Kit. A course opens after 2 lessons of the one
  before have a star, and a lesson after the one before it.
- **Judging:** PERFECT within 40 ms, GOOD (EARLY / LATE) within 100 ms, a note
  left 100 ms behind is a MISS, a hit near no note an EXTRA. A rep scores
  (P + G/2) / notes - 5 % per EXTRA; clean = no miss and at least 90 %.
- **Practice** loops forever: -4 / +4 BPM from the next rep, AUTO +4 BPM after
  3 clean reps (up to the lesson's tempo + 16), DEMO plays the part quietly
  with you. **Play** is 4 reps at the lesson's tempo: stars at 60 / 80 / 95 %.
- **ALL 16** shows all sixteen pads as lanes; LESSON PADS goes back.
- **Pads** light up to half a second before their next note and play a
  built-in synthesised kit (kick, snare, hats, clap, rim, snap, shaker, three
  toms, perc, crash, ride, bell, FX), so no samples are needed.
- **Today / streak:** every rep you played counts towards 40 a day, in
  Practice and in Play; the streak is the run of days practised. A rep is
  played when at least one of its notes was hit in time (PERFECT or GOOD), so
  a loop left running by itself earns nothing. Progress lives in
  `/sdcard/crosspad/reps/progress.txt`, keyed by course and lesson name. The
  date comes from the board's clock, which the host's hub sets; without it the
  last day seen stands in for today.

**On a computer:** `CrossPad --follow` (the desktop CrossPad) shows the REPS of
the CrossPad on its USB, big and sharp; **SHOW ON PC** on Home, there while a
computer is connected, makes a running desktop CrossPad open that view. The
view is only a picture: it takes no input, saves nothing and is silent.
`src/RepsFeed.hpp` is what is sent.

Encoder: turn = move, click = choose (in a lesson: back), hold = back. The
power button and a swipe right go back; on Home they offer the main firmware.

The screens follow `LVGL PROTO/design_handoff_reps_lessons`;
`src/RepsLessons.cpp` is generated from its prototype by
`tools/gen_lessons.py`.

```
idf.py -B build_v2_reps -DSDKCONFIG=sdkconfig.v2 -DCROSSPAD_FW_KIT=reps build
```

Host test (game, lessons, progress, the state for a computer):

```
c++ -std=c++17 -O1 -Wall -Wextra -Werror -fsanitize=address,undefined,float-cast-overflow \
    -fno-sanitize-recover=all -I src tests/test_game.cpp \
    src/RepsGame.cpp src/RepsLessons.cpp src/RepsProgress.cpp -o /tmp/reps_test && /tmp/reps_test
```

The audio clock and the transport beside a running render: `tests/test_drums.cpp` (its first lines say how).

GPL-3.0-or-later.

## Changelog

- **0.2.0**: a computer can show it (`CrossPad --follow`, SHOW ON PC); runs in the desktop CrossPad
- **0.1.2**: fix: LAST REPS follows every rep
- **0.1.1**: fix: the streak survives a restart past 32 days
- **0.1.0**: first version: finger-drumming lessons
