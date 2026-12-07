// SPDX-License-Identifier: GPL-3.0-or-later
// GENERATED from LVGL PROTO/design_handoff_reps_lessons/prototype/lessons-game.js
// by gen_lessons.py: 15 courses, 117 lessons. Lanes are sorted by pad (lane 0 = lowest pad).

#include "RepsLessons.hpp"

namespace reps {
namespace {

const Lane kL1_1[] = {
    {1, Voice::Kick, "KICK", 0x1111},
};
const Lane kL1_2[] = {
    {1, Voice::Kick, "KICK", 0x0101},
};
const Lane kL1_3[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
};
const Lane kL1_4[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
};
const Lane kL1_5[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x1111},
};
const Lane kL1_6[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL1_7[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {4, Voice::Clap, "CLAP", 0x1010},
};
const Lane kL1_8[] = {
    {1, Voice::Kick, "KICK", 0x0141},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {4, Voice::Clap, "CLAP", 0x1000},
};
const Lesson kC1[] = {
    {"ONE PAD PULSE", "Kick on every beat. Lock into the click.", 80, 1, kL1_1},
    {"HALF NOTES", "Kick on 1 and 3 only. Count the gaps.", 80, 1, kL1_2},
    {"BACKBEAT", "Snare on 2 and 4 against the kick.", 84, 2, kL1_3},
    {"FOUR ON FLOOR", "Kick on every beat, snare on 2 and 4.", 88, 2, kL1_4},
    {"QUARTER HATS", "Hats on the beat with kick and snare.", 88, 3, kL1_5},
    {"EIGHTH HATS", "Even eighths while kick and snare move.", 88, 3, kL1_6},
    {"CLAP STACK", "Clap on top of the snare.", 90, 4, kL1_7},
    {"FIRST GROOVE", "Second kick and a clap. Your first full beat.", 92, 4, kL1_8},
};

const Lane kL2_1[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {3, Voice::Hat, "HAT", 0x4444},
};
const Lane kL2_2[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {4, Voice::Open, "OPEN", 0x4444},
};
const Lane kL2_3[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x1555},
    {4, Voice::Open, "OPEN", 0x4000},
};
const Lane kL2_4[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xFFFF},
};
const Lane kL2_5[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {3, Voice::Hat, "HAT", 0xBBBB},
};
const Lane kL2_6[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xDDDD},
};
const Lane kL2_7[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {4, Voice::Open, "OPEN", 0x4444},
};
const Lane kL2_8[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x4444},
    {4, Voice::Clap, "CLAP", 0x1010},
};
const Lesson kC2[] = {
    {"OFFBEAT HATS", "Hats only on the \"and\". Classic house feel.", 96, 2, kL2_1},
    {"OPEN ON AND", "Open hat on every offbeat.", 100, 3, kL2_2},
    {"CLOSE THE HAT", "Closed eighths, open on the last one.", 96, 4, kL2_3},
    {"SIXTEENTHS", "Sixteenth hats with one hand. Keep it even.", 80, 3, kL2_4},
    {"GALLOP", "Hat on 1, e and a. Feels like a horse.", 84, 2, kL2_5},
    {"SKIP HAT", "Skip the \"e\" every beat.", 88, 3, kL2_6},
    {"DISCO", "Four on floor with open offbeats.", 112, 4, kL2_7},
    {"HOUSE 909", "The full house pattern.", 118, 4, kL2_8},
};

const Lane kL3_1[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL3_2[] = {
    {1, Voice::Kick, "KICK", 0x0501},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL3_3[] = {
    {1, Voice::Kick, "KICK", 0x0181},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL3_4[] = {
    {1, Voice::Kick, "KICK", 0x0501},
    {2, Voice::Snare, "SNARE", 0x1010},
    {14, Voice::Ride, "RIDE", 0x1111},
};
const Lane kL3_5[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5554},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lane kL3_6[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0xF010},
    {3, Voice::Hat, "HAT", 0x0555},
};
const Lane kL3_7[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x0010},
    {3, Voice::Hat, "HAT", 0x0555},
    {9, Voice::TomLo, "LO TOM", 0xC000},
    {11, Voice::TomHi, "HI TOM", 0x3000},
};
const Lane kL3_8[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {4, Voice::Open, "OPEN", 0x5555},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lesson kC3[] = {
    {"ROCK BASIC", "Kick on 1 and 3, snare on 2 and 4, hats on eighths.", 90, 3, kL3_1},
    {"KICK ON 3 AND", "Add the \"and\" of 3 to the kick.", 92, 3, kL3_2},
    {"DOUBLE KICK", "Two kicks into beat 3.", 94, 3, kL3_3},
    {"QUARTER RIDE", "Move from hats to ride on the beat.", 96, 3, kL3_4},
    {"CRASH ONE", "Crash on the one, then hats.", 96, 4, kL3_5},
    {"SNARE FILL", "Four snares close the bar.", 96, 3, kL3_6},
    {"TOM FILL", "Down the toms on beat 4.", 94, 5, kL3_7},
    {"STADIUM", "Four on the floor, open hats, crash.", 120, 4, kL3_8},
};

const Lane kL4_1[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL4_2[] = {
    {1, Voice::Kick, "KICK", 0x0409},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL4_3[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {3, Voice::Hat, "HAT", 0x5555},
    {7, Voice::Snap, "SNAP", 0x1010},
};
const Lane kL4_4[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xFFFF},
};
const Lane kL4_5[] = {
    {1, Voice::Kick, "KICK", 0x2401},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xD555},
};
const Lane kL4_6[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x0010},
    {3, Voice::Hat, "HAT", 0x5555},
    {6, Voice::Clap, "CLAP", 0x1000},
};
const Lane kL4_7[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xFFFF},
    {6, Voice::Clap, "CLAP", 0x1010},
};
const Lane kL4_8[] = {
    {1, Voice::Kick, "KICK", 0x0449},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {8, Voice::Shak, "SHAK", 0xAAAA},
};
const Lesson kC4[] = {
    {"HEAD NOD", "The basic hip hop beat.", 86, 3, kL4_1},
    {"KICK PUSH", "Kick on the \"a\" of 1.", 86, 3, kL4_2},
    {"SNAP BACK", "Finger snaps instead of snare.", 88, 3, kL4_3},
    {"SIXTEENTH HATS", "Even sixteenths in the right hand.", 80, 3, kL4_4},
    {"HAT SKIP", "Double hat at the end of the bar.", 88, 3, kL4_5},
    {"CLAP ON 4", "Snare on 2, clap on 4.", 88, 4, kL4_6},
    {"WEST COAST", "Clap on the snare, busy hats.", 92, 4, kL4_7},
    {"G-FUNK", "Shaker on the offbeats on top.", 94, 4, kL4_8},
};

const Lane kL5_1[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL5_2[] = {
    {1, Voice::Kick, "KICK", 0x0405},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL5_3[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {6, Voice::Rim, "RIM", 0x8080},
};
const Lane kL5_4[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x4555},
    {4, Voice::Open, "OPEN", 0x1000},
};
const Lane kL5_5[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x2010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL5_6[] = {
    {1, Voice::Kick, "KICK", 0x0285},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL5_7[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {8, Voice::Shak, "SHAK", 0x4444},
};
const Lane kL5_8[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x4555},
    {4, Voice::Open, "OPEN", 0x1000},
    {6, Voice::Rim, "RIM", 0x8080},
};
const Lesson kC5[] = {
    {"LAZY KICK", "The kick lands on the \"and\". Don't rush it.", 84, 3, kL5_1},
    {"DOUBLE KICK", "Two kicks in a row before the snare.", 84, 3, kL5_2},
    {"GHOST RIM", "Quiet rim hits fill the gaps.", 84, 4, kL5_3},
    {"OPEN HAT", "Open the hat to lift the loop.", 86, 4, kL5_4},
    {"LATE SNARE", "Snare pushed a sixteenth late on 4.", 86, 3, kL5_5},
    {"CHOP", "Kick pattern from a chopped break.", 88, 3, kL5_6},
    {"TAMBOURINE", "Shaker on top of the beat.", 88, 4, kL5_7},
    {"DUSTY", "The full boom bap pattern.", 88, 5, kL5_8},
};

const Lane kL6_1[] = {
    {1, Voice::Kick, "KICK", 0x0100},
    {3, Voice::Hat, "HAT", 0x5555},
    {5, Voice::Rim, "RIM", 0x0100},
};
const Lane kL6_2[] = {
    {1, Voice::Kick, "KICK", 0x0100},
    {4, Voice::Open, "OPEN", 0x4444},
    {5, Voice::Rim, "RIM", 0x0100},
};
const Lane kL6_3[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {3, Voice::Hat, "HAT", 0x5555},
    {5, Voice::Rim, "RIM", 0x0100},
};
const Lane kL6_4[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {3, Voice::Hat, "HAT", 0x4444},
    {5, Voice::Rim, "RIM", 0x0100},
};
const Lane kL6_5[] = {
    {1, Voice::Kick, "KICK", 0x0100},
    {3, Voice::Hat, "HAT", 0x5555},
    {5, Voice::Rim, "RIM", 0x0180},
};
const Lane kL6_6[] = {
    {1, Voice::Kick, "KICK", 0x0100},
    {3, Voice::Hat, "HAT", 0x0555},
    {5, Voice::Rim, "RIM", 0x0100},
    {9, Voice::TomLo, "LO TOM", 0xA000},
    {11, Voice::TomHi, "HI TOM", 0x5000},
};
const Lane kL6_7[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x4848},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL6_8[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x4848},
    {8, Voice::Shak, "SHAK", 0xFFFF},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lesson kC6[] = {
    {"ONE DROP", "Kick and rim together on beat 3 only.", 76, 3, kL6_1},
    {"DROP AND SKANK", "Open hat on the offbeats.", 76, 3, kL6_2},
    {"ROCKERS", "Kick on 1 and 3, rim on 3.", 80, 3, kL6_3},
    {"STEPPERS", "Kick on every beat, rim on 3.", 84, 3, kL6_4},
    {"RIM SWING", "Rim on the \"a\" of 2.", 78, 3, kL6_5},
    {"DUB FILL", "Toms answer at the end.", 76, 5, kL6_6},
    {"DEMBOW", "The dancehall / reggaeton pattern.", 92, 3, kL6_7},
    {"RIDDIM", "Dembow with shaker and crash.", 96, 4, kL6_8},
};

const Lane kL7_1[] = {
    {1, Voice::Kick, "KICK", 0x0081},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL7_2[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x5090},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL7_3[] = {
    {1, Voice::Kick, "KICK", 0x2449},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL7_4[] = {
    {1, Voice::Kick, "KICK", 0x2449},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {5, Voice::Rim, "RIM", 0x0808},
};
const Lane kL7_5[] = {
    {1, Voice::Kick, "KICK", 0x0909},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xA2A2},
};
const Lane kL7_6[] = {
    {1, Voice::Kick, "KICK", 0x2449},
    {2, Voice::Snare, "SNARE", 0x1010},
    {15, Voice::Bell, "BELL", 0x1111},
};
const Lane kL7_7[] = {
    {1, Voice::Kick, "KICK", 0x0C05},
    {2, Voice::Snare, "SNARE", 0x9290},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL7_8[] = {
    {1, Voice::Kick, "KICK", 0x2449},
    {2, Voice::Snare, "SNARE", 0x1090},
    {3, Voice::Hat, "HAT", 0x5555},
    {4, Voice::Open, "OPEN", 0x4000},
    {6, Voice::Rim, "RIM", 0x0202},
};
const Lesson kC7[] = {
    {"ONE AND A", "Kick on 1 and the \"a\" of 2.", 92, 3, kL7_1},
    {"GHOST SNARE", "Ghost snares on the \"e\".", 88, 3, kL7_2},
    {"SYNCOPATION", "Kicks off the beat, snare stays put.", 90, 3, kL7_3},
    {"RIM CLICK", "Rim on the offbeats.", 92, 4, kL7_4},
    {"LINEAR", "No two hits at once. One pad at a time.", 84, 3, kL7_5},
    {"COWBELL", "Bell on the beat with funk kick.", 96, 3, kL7_6},
    {"BREAK", "A break you know but can't name.", 96, 3, kL7_7},
    {"FUNK 5", "Five pads, full funk groove.", 94, 5, kL7_8},
};

const Lane kL8_1[] = {
    {5, Voice::Rim, "RIM", 0x1449},
};
const Lane kL8_2[] = {
    {5, Voice::Rim, "RIM", 0x4914},
};
const Lane kL8_3[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {5, Voice::Rim, "RIM", 0x1449},
};
const Lane kL8_4[] = {
    {1, Voice::Kick, "KICK", 0x9999},
    {3, Voice::Hat, "HAT", 0x5555},
    {5, Voice::Rim, "RIM", 0x2449},
};
const Lane kL8_5[] = {
    {9, Voice::TomLo, "LO TOM", 0x0808},
    {11, Voice::TomHi, "HI TOM", 0x4040},
    {12, Voice::Perc, "PERC", 0x1010},
};
const Lane kL8_6[] = {
    {5, Voice::Rim, "RIM", 0x1449},
    {15, Voice::Bell, "BELL", 0xB5B5},
};
const Lane kL8_7[] = {
    {1, Voice::Kick, "KICK", 0x9999},
    {5, Voice::Rim, "RIM", 0x4444},
    {8, Voice::Shak, "SHAK", 0xFFFF},
};
const Lane kL8_8[] = {
    {1, Voice::Kick, "KICK", 0x0808},
    {5, Voice::Rim, "RIM", 0x1449},
    {11, Voice::TomHi, "HI TOM", 0x4040},
    {12, Voice::Perc, "PERC", 0x1010},
    {15, Voice::Bell, "BELL", 0x1111},
};
const Lesson kC8[] = {
    {"SON CLAVE 3-2", "The rhythm everything sits on.", 90, 1, kL8_1},
    {"SON CLAVE 2-3", "Same clave, halves swapped.", 90, 1, kL8_2},
    {"CLAVE + KICK", "Clave over a kick on the beat.", 92, 2, kL8_3},
    {"BOSSA NOVA", "Bossa kick with rim clave.", 110, 3, kL8_4},
    {"TUMBAO", "Conga slaps and open tones.", 96, 3, kL8_5},
    {"COWBELL", "Mambo bell over the clave.", 100, 2, kL8_6},
    {"SAMBA", "Surdo kick, shaker 16ths, rim.", 100, 3, kL8_7},
    {"SALSA PARTY", "Bell, clave, congas and bass kick.", 100, 5, kL8_8},
};

const Lane kL9_1[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL9_2[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL9_3[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0x5555},
    {6, Voice::Clap, "CLAP", 0x0100},
};
const Lane kL9_4[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0xFFFF},
};
const Lane kL9_5[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0xF555},
};
const Lane kL9_6[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0x5249},
};
const Lane kL9_7[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x0100},
    {3, Voice::Hat, "HAT", 0x5555},
    {4, Voice::Open, "OPEN", 0x8080},
};
const Lane kL9_8[] = {
    {1, Voice::Kick, "KICK", 0x2441},
    {2, Voice::Snare, "SNARE", 0x4100},
    {3, Voice::Hat, "HAT", 0x4949},
};
const Lesson kC9[] = {
    {"HALF TIME", "Snare only on beat 3.", 140, 3, kL9_1},
    {"808 KNOCK", "Kick pattern around the snare.", 140, 3, kL9_2},
    {"CLAP STACK", "Clap layered on the snare.", 140, 4, kL9_3},
    {"HAT 16THS", "Sixteenth hats at 140.", 140, 3, kL9_4},
    {"HAT ROLL", "Roll the hats into the next bar.", 140, 3, kL9_5},
    {"TRIPLET HATS", "3-3-3-3-2-2 grouping.", 140, 3, kL9_6},
    {"OPEN TAG", "Open hat tags on the \"a\".", 142, 4, kL9_7},
    {"DRILL", "Sliding kicks, late snare, gliding hats.", 142, 3, kL9_8},
};

const Lane kL10_1[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x4444},
};
const Lane kL10_2[] = {
    {1, Voice::Kick, "KICK", 0x0409},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x4444},
};
const Lane kL10_3[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {5, Voice::Rim, "RIM", 0x2222},
};
const Lane kL10_4[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x6D6D},
};
const Lane kL10_5[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {4, Voice::Open, "OPEN", 0x4444},
};
const Lane kL10_6[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1090},
    {4, Voice::Open, "OPEN", 0x4444},
};
const Lane kL10_7[] = {
    {1, Voice::Kick, "KICK", 0x0481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x6D6D},
    {6, Voice::Clap, "CLAP", 0x8080},
};
const Lane kL10_8[] = {
    {1, Voice::Kick, "KICK", 0x2481},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x6D6D},
    {5, Voice::Rim, "RIM", 0x2222},
    {8, Voice::Shak, "SHAK", 0x4444},
};
const Lesson kC10[] = {
    {"2-STEP KICK", "The kick skips beat 3.", 130, 3, kL10_1},
    {"SKIPPY", "Kick on the \"a\" before the snare.", 130, 3, kL10_2},
    {"RIM SKIP", "Rim ghosts between.", 130, 3, kL10_3},
    {"SHUFFLE HAT", "Swung hats in sixteenths.", 128, 3, kL10_4},
    {"OPEN LIFT", "Open hats on the offbeats.", 130, 3, kL10_5},
    {"SPEED GARAGE", "Four on the floor with 2-step snares.", 132, 3, kL10_6},
    {"CLAP SWING", "Clap answers the snare.", 132, 4, kL10_7},
    {"UKG", "The full 2-step groove.", 134, 5, kL10_8},
};

const Lane kL11_1[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x9010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL11_2[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {8, Voice::Shak, "SHAK", 0xDDDD},
};
const Lane kL11_3[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {15, Voice::Bell, "BELL", 0x6AD5},
};
const Lane kL11_4[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {5, Voice::Rim, "RIM", 0x1244},
    {12, Voice::Perc, "PERC", 0x4148},
};
const Lane kL11_5[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {8, Voice::Shak, "SHAK", 0xFFFF},
    {12, Voice::Perc, "PERC", 0x2449},
};
const Lane kL11_6[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {11, Voice::TomHi, "HI TOM", 0x8888},
    {15, Voice::Bell, "BELL", 0x5AB5},
};
const Lane kL11_7[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {9, Voice::TomLo, "LO TOM", 0x4900},
    {11, Voice::TomHi, "HI TOM", 0x0049},
};
const Lane kL11_8[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x9010},
    {3, Voice::Hat, "HAT", 0x5555},
    {8, Voice::Shak, "SHAK", 0xDDDD},
    {15, Voice::Bell, "BELL", 0x6AD5},
};
const Lesson kC11[] = {
    {"AFROBEAT KICK", "Kick on 1, the \"a\" of 2 and 3.", 104, 3, kL11_1},
    {"SHEKERE", "Shaker plays the gaps.", 104, 3, kL11_2},
    {"BELL LINE", "Afro bell over the groove.", 104, 3, kL11_3},
    {"AMAPIANO", "Four kick, log drum, rim.", 112, 3, kL11_4},
    {"LOG DRUM", "Log drum leads the bass.", 112, 3, kL11_5},
    {"HIGHLIFE", "Bell and conga dialogue.", 110, 3, kL11_6},
    {"TALKING DRUM", "Toms call, snare answers.", 100, 4, kL11_7},
    {"LAGOS", "Everything together.", 106, 5, kL11_8},
};

const Lane kL12_1[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x1010},
};
const Lane kL12_2[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL12_3[] = {
    {1, Voice::Kick, "KICK", 0x0C01},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL12_4[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x1290},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL12_5[] = {
    {1, Voice::Kick, "KICK", 0x0C05},
    {2, Voice::Snare, "SNARE", 0x9290},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL12_6[] = {
    {1, Voice::Kick, "KICK", 0x0C05},
    {2, Voice::Snare, "SNARE", 0x9290},
    {14, Voice::Ride, "RIDE", 0x5555},
};
const Lane kL12_7[] = {
    {1, Voice::Kick, "KICK", 0x0401},
    {2, Voice::Snare, "SNARE", 0x1010},
    {9, Voice::TomLo, "LO TOM", 0x8080},
    {11, Voice::TomHi, "HI TOM", 0x4040},
};
const Lane kL12_8[] = {
    {1, Voice::Kick, "KICK", 0x0C05},
    {2, Voice::Snare, "SNARE", 0x9290},
    {3, Voice::Hat, "HAT", 0x5555},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lesson kC12[] = {
    {"TWO STEP", "The DnB skeleton at half speed.", 150, 2, kL12_1},
    {"TWO STEP HATS", "Add eighth hats.", 156, 3, kL12_2},
    {"ROLLER", "Kick doubles before the snare.", 160, 3, kL12_3},
    {"GHOST BREAK", "Ghost snares between hits.", 160, 3, kL12_4},
    {"AMEN-ISH", "A famous break, simplified.", 160, 3, kL12_5},
    {"RIDE BREAK", "Ride instead of hats.", 164, 3, kL12_6},
    {"JUNGLE TOMS", "Toms over the break.", 166, 4, kL12_7},
    {"JUNGLIST", "The full jungle break.", 170, 4, kL12_8},
};

const Lane kL13_1[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0xFFFF},
};
const Lane kL13_2[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x0010},
    {3, Voice::Hat, "HAT", 0x0155},
    {9, Voice::TomLo, "LO TOM", 0x0C00},
    {10, Voice::TomHi, "HI TOM", 0x3000},
};
const Lane kL13_3[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {9, Voice::TomLo, "LO TOM", 0x0411},
    {10, Voice::TomHi, "HI TOM", 0x0104},
};
const Lane kL13_4[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5554},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lane kL13_5[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {8, Voice::Clap, "CLAP", 0x0808},
};
const Lane kL13_6[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {4, Voice::Open, "OPEN", 0x4000},
    {5, Voice::Rim, "RIM", 0x0808},
};
const Lane kL13_7[] = {
    {1, Voice::Kick, "KICK", 0x2441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x1555},
    {4, Voice::Open, "OPEN", 0x4000},
    {5, Voice::Rim, "RIM", 0x0808},
    {8, Voice::Clap, "CLAP", 0x1000},
    {9, Voice::TomLo, "LO TOM", 0x0400},
    {10, Voice::TomHi, "HI TOM", 0x2000},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lesson kC13[] = {
    {"TWO HANDS", "Hats with one hand, kick and snare with the other.", 88, 3, kL13_1},
    {"TOM FILL", "Two-tom fill at the end of the bar.", 86, 5, kL13_2},
    {"TOM RUN", "Toms down the pads, then back.", 84, 4, kL13_3},
    {"CRASH IN", "Crash on the one, then the groove.", 88, 4, kL13_4},
    {"CLAP FLAM", "Clap and snare a sixteenth apart.", 90, 4, kL13_5},
    {"SPREAD", "Kick and snare on opposite sides of the grid.", 88, 5, kL13_6},
    {"FINGER DRUM 9", "All nine pads in one groove.", 88, 9, kL13_7},
};

const Lane kL14_1[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {5, Voice::Rim, "RIM", 0x9249},
};
const Lane kL14_2[] = {
    {1, Voice::Kick, "KICK", 0x4949},
    {3, Voice::Hat, "HAT", 0x5555},
};
const Lane kL14_3[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x1249},
};
const Lane kL14_4[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {12, Voice::Perc, "PERC", 0x9249},
};
const Lane kL14_5[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {5, Voice::Rim, "RIM", 0x8421},
};
const Lane kL14_6[] = {
    {1, Voice::Kick, "KICK", 0x1010},
    {2, Voice::Snare, "SNARE", 0x0101},
    {3, Voice::Hat, "HAT", 0x9249},
};
const Lane kL14_7[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {5, Voice::Rim, "RIM", 0x9249},
    {8, Voice::Shak, "SHAK", 0x8421},
};
const Lane kL14_8[] = {
    {1, Voice::Kick, "KICK", 0x4949},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x1249},
    {13, Voice::Crash, "CRASH", 0x0001},
    {15, Voice::Bell, "BELL", 0x8421},
};
const Lesson kC14[] = {
    {"DOTTED EIGHTHS", "Every three sixteenths against the beat.", 84, 2, kL14_1},
    {"TRESILLO", "3-3-2: the root of half the world's music.", 90, 2, kL14_2},
    {"DOTTED HATS", "Hats in threes, kick in fours.", 86, 3, kL14_3},
    {"THREE OVER FOUR", "Perc in threes over a backbeat.", 88, 3, kL14_4},
    {"CROSS STICK", "Rim in fives over the kick.", 84, 2, kL14_5},
    {"TWO HANDS 3:2", "One hand in threes, the other in twos.", 80, 3, kL14_6},
    {"MACHINE", "Four layers, four cycles.", 90, 4, kL14_7},
    {"POLY KIT", "Everything at once. Good luck.", 92, 5, kL14_8},
};

const Lane kL15_1[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x1010},
    {13, Voice::Crash, "CRASH", 0x0001},
    {14, Voice::Ride, "RIDE", 0x4444},
};
const Lane kL15_2[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {8, Voice::Shak, "SHAK", 0xAAAA},
    {12, Voice::Perc, "PERC", 0x0820},
};
const Lane kL15_3[] = {
    {1, Voice::Kick, "KICK", 0x0101},
    {2, Voice::Snare, "SNARE", 0x0010},
    {9, Voice::TomLo, "LO TOM", 0x0100},
    {10, Voice::TomMid, "MID TOM", 0x0400},
    {11, Voice::TomHi, "HI TOM", 0x1000},
    {13, Voice::Crash, "CRASH", 0x0001},
};
const Lane kL15_4[] = {
    {1, Voice::Kick, "KICK", 0x1111},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x5555},
    {16, Voice::Fx, "FX", 0x8000},
};
const Lane kL15_5[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {7, Voice::Snap, "SNAP", 0x0808},
    {15, Voice::Bell, "BELL", 0x0040},
};
const Lane kL15_6[] = {
    {1, Voice::Kick, "KICK", 0x0441},
    {2, Voice::Snare, "SNARE", 0x1010},
    {3, Voice::Hat, "HAT", 0x0555},
    {4, Voice::Open, "OPEN", 0x4000},
    {5, Voice::Clap, "CLAP", 0x1000},
    {6, Voice::Rim, "RIM", 0x0080},
    {7, Voice::Snap, "SNAP", 0x0008},
    {8, Voice::Shak, "SHAK", 0xAAAA},
    {9, Voice::TomLo, "LO TOM", 0x0400},
    {10, Voice::TomMid, "MID TOM", 0x0800},
    {11, Voice::TomHi, "HI TOM", 0x2000},
    {12, Voice::Perc, "PERC", 0x0820},
    {13, Voice::Crash, "CRASH", 0x0001},
    {14, Voice::Ride, "RIDE", 0x0100},
    {15, Voice::Bell, "BELL", 0x0040},
    {16, Voice::Fx, "FX", 0x8000},
};
const Lesson kC15[] = {
    {"CRASH AND RIDE", "Crash on the one, ride on the beat.", 80, 4, kL15_1},
    {"PERC LAYER", "Shaker and perc on top.", 82, 4, kL15_2},
    {"THREE TOMS", "Lo, mid, hi in a row.", 80, 6, kL15_3},
    {"FX HIT", "Effect on the last sixteenth.", 84, 4, kL15_4},
    {"SNAP & BELL", "Snap and bell around the backbeat.", 86, 4, kL15_5},
    {"FULL KIT 16", "All 16 pads. The final exam.", 80, 16, kL15_6},
};

} // namespace

const Course kCourses[kCourseCount] = {
    {"FIRST BEATS", "Kick, snare and hats on 4 pads", 0xC6FF47, 1, 8, kC1},
    {"HATS & GROOVE", "Hi-hat control and open hats", 0x4FE0B0, 1, 8, kC2},
    {"ROCK", "Straight eighths, fills, crashes", 0xFF5C5C, 2, 8, kC3},
    {"HIP HOP", "Head nod grooves and 16th hats", 0xFFC857, 2, 8, kC4},
    {"BOOM BAP", "Lazy kicks, rim ghosts, swing", 0xFFC857, 3, 8, kC5},
    {"REGGAE", "One drop, rockers, steppers", 0xC6FF47, 3, 8, kC6},
    {"FUNK & GHOSTS", "Syncopation and ghost notes", 0xFF5C5C, 4, 8, kC7},
    {"LATIN", "Clave, bossa, samba, tumbao", 0x4FE0B0, 4, 8, kC8},
    {"TRAP", "Half time, 808s, hat rolls", 0xA77BF0, 4, 8, kC9},
    {"GARAGE & 2-STEP", "Skippy kicks and shuffled hats", 0x4EA6D3, 5, 8, kC10},
    {"AFRO & WORLD", "Afrobeat, amapiano, bell patterns", 0xFFC857, 5, 8, kC11},
    {"DNB & BREAKS", "Two-step, broken breaks, jungle", 0xFF5C5C, 6, 8, kC12},
    {"FINGER SKILLS", "Two hands across 9 pads", 0x4EA6D3, 6, 7, kC13},
    {"POLYRHYTHM", "Three over four, tresillo, cross-rhythms", 0xA77BF0, 7, 8, kC14},
    {"FULL KIT", "Every pad, cymbals included", 0xA77BF0, 7, 6, kC15},
};

} // namespace reps
