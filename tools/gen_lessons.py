#!/usr/bin/env python3
"""Generate RepsLessons.cpp from the prototype's lessons-game.js (COURSES raw array)."""
import json, re, sys

js = open(sys.argv[1], encoding="utf-8").read()
line = next(l for l in js.splitlines() if l.startswith("const COURSES="))
raw = json.loads(line[line.index("const raw=") + 10: line.index(";return raw.map")])

# GROOVES[0..3] from the prototype (line 7-10), resolved by hand.
G = {
 "@0": [[1,"KICK","x...x...x...x..."],[2,"SNARE","....x.......x..."],[3,"HAT","..x...x...x...x."],[4,"CLAP","....x.......x..."]],
 "@1": [[1,"KICK","x......x..x....."],[2,"SNARE","....x.......x..."],[3,"HAT","x.x.x.x.x.x...x."],[4,"OPEN","............x..."],[6,"RIM",".......x.......x"]],
 "@2": [[1,"KICK","x.....x...x..x.."],[2,"SNARE","....x.......x..."],[3,"HAT","x.x.x.x.x.x.x..."],[4,"OPEN","..............x."],[5,"RIM","...x.......x...."],[8,"CLAP","............x..."],[9,"TOM","..........x.....","LO TOM"],[10,"TOM",".............x..","HI TOM"],[13,"CRASH","x..............."]],
 "@3": [[1,"KICK","x.....x...x....."],[2,"SNARE","....x.......x..."],[3,"HAT","x.x.x.x.x.x....."],[4,"OPEN","..............x."],[5,"CLAP","............x..."],[6,"RIM",".......x........"],[7,"SNAP","...x............"],[8,"SHAK",".x.x.x.x.x.x.x.x"],[9,"TOM","..........x.....","LO TOM"],[10,"TOM","...........x....","MID TOM"],[11,"TOM",".............x..","HI TOM"],[12,"PERC",".....x.....x...."],[13,"CRASH","x..............."],[14,"RIDE","........x......."],[15,"BELL","......x........."],[16,"FX","...............x"]],
}
COL = {"lime":"0xC6FF47","teal":"0x4FE0B0","red":"0xFF5C5C","amber":"0xFFC857","blue":"0x4EA6D3","purple":"0xA77BF0"}
VOICE = {"KICK":"Kick","SNARE":"Snare","HAT":"Hat","OPEN":"Open","CLAP":"Clap","RIM":"Rim","SNAP":"Snap","SHAK":"Shak",
         "PERC":"Perc","CRASH":"Crash","RIDE":"Ride","BELL":"Bell","FX":"Fx"}
TOM = {"LO TOM":"TomLo","MID TOM":"TomMid","HI TOM":"TomHi"}

def cstr(s): return json.dumps(s, ensure_ascii=True)

out = []
out.append("// SPDX-License-Identifier: GPL-3.0-or-later\n"
           "// GENERATED from LVGL PROTO/design_handoff_reps_lessons/prototype/lessons-game.js\n"
           "// by gen_lessons.py: 15 courses, 117 lessons. Lanes are sorted by pad (lane 0 = lowest pad).\n\n"
           "#include \"RepsLessons.hpp\"\n\nnamespace reps {\nnamespace {\n\n")
courses = []
total = 0
for ci, (cn, cd, cc, ls, lv) in enumerate(raw):
    lessons = []
    for li, (nm, ds, bpm, lanes) in enumerate(ls):
        if isinstance(lanes, str): lanes = G[lanes]
        rows = []
        for x in sorted(lanes, key=lambda x: x[0]):
            pad, v, pat = x[0], x[1], x[2]
            name = x[3] if len(x) > 3 else v
            voice = TOM[name] if v == "TOM" else VOICE[v]
            assert len(pat) == 16, (nm, pat)
            bits = sum(1 << i for i, c in enumerate(pat) if c == "x")
            rows.append(f"    {{{pad}, Voice::{voice}, {cstr(name)}, 0x{bits:04X}}},")
        tag = f"kL{ci+1}_{li+1}"
        out.append(f"const Lane {tag}[] = {{\n" + "\n".join(rows) + "\n};\n")
        lessons.append(f"    {{{cstr(nm)}, {cstr(ds)}, {bpm}, {len(rows)}, {tag}}},")
        total += 1
    out.append(f"const Lesson kC{ci+1}[] = {{\n" + "\n".join(lessons) + "\n};\n\n")
    courses.append(f"    {{{cstr(cn)}, {cstr(cd)}, {COL[cc[2:]]}, {lv}, {len(ls)}, kC{ci+1}}},")
out.append("} // namespace\n\nconst Course kCourses[kCourseCount] = {\n" + "\n".join(courses) + "\n};\n\n} // namespace reps\n")
assert len(raw) == 15 and total == 117, (len(raw), total)
open(sys.argv[2], "w").write("".join(out))
print("courses", len(raw), "lessons", total)
