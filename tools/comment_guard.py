#!/usr/bin/env python3
"""2.12.1: catches code that slipped into the end of a // comment (it happened three times in 2.11-2.12: a whole statement - a preset reset,
a state change, a variable - became part of a comment and silently stopped running). Flags a // comment that contains a C++ statement
pattern such as `set("x", 0);`, `const double x =`, `riseState = 1;`. Exit code 1 = suspicious lines found."""
import re, sys, glob
pat = re.compile(r'//.*?(\b(?:set|push|add|check)\("[A-Za-z_]+",[^)]*\);|\bconst (?:double|int|float|bool|auto|size_t) [a-zA-Z_]\w* =|\b[a-z]\w*(?:State|Mode|Pos|Count) = [-\w.]+;)')
bad = 0
for f in sorted(glob.glob('core/*.h') + glob.glob('source/*.cpp') + glob.glob('source/*.h') + glob.glob('tools/*.cpp') + glob.glob('tests/*.cpp')):
    for n, line in enumerate(open(f, encoding='utf-8', errors='replace'), 1):
        code = re.sub(r'"(?:\\.|[^"\\])*"', '""', line)          # ignore // inside strings
        if '//' not in code: continue
        m = pat.search(line[line.find('//', len(line) - len(line.lstrip())):] if '//' in line else '')
        if m: print(f'{f}:{n}: code inside a comment? -> {m.group(1)}'); bad += 1
print(f'{bad} suspicious line(s)' if bad else 'no code hidden in comments'); sys.exit(1 if bad else 0)
