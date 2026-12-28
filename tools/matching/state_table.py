#!/usr/bin/env python3
"""Rewrites the table of parts in docs/matching_build.md from the text a full build printed.
usage: state_table.py BUILD_OUTPUT"""
import re, sys
rows = []
for line in open(sys.argv[1], encoding='utf-8', errors='replace'):
    m = re.match(r'\s*(\d+) of\s+(\d+) functions,\s+(\d+) bytes\s+(\S+)', line)
    if m: rows.append((int(m[1]), int(m[2]), int(m[3]), m[4]))
PARTS = [('the game', 'matching/game/'), ('engine library', 'matching/engine/'), ('iPad layer (Objective-C)', 'matching/ios/'),
         ('network', 'matching/net/'), ('JSON library', 'matching/json/'), ('pilot', 'matching/pilot')]
out = ['| part | files | compiled functions that match | bytes |', '|---|---|---|---|']
rest = list(rows)
for name, path in PARTS:
    r = [x for x in rows if x[3].startswith(path)]
    rest = [x for x in rest if not x[3].startswith(path)]
    out.append(f'| {name}, `{path}` | {len(r)} | {sum(x[0] for x in r):,} of {sum(x[1] for x in r):,} | {sum(x[2] for x in r):,} |')
out.append(f'| TinyXML and zlib, public source with the developers\' edits (not in git) | {len(rest)} | {sum(x[0] for x in rest):,} of {sum(x[1] for x in rest):,} | {sum(x[2] for x in rest):,} |')
big = sorted((x for x in rows if x[2] >= 6000 and x[3].startswith('matching/')), key=lambda x: -x[2])
out += ['', 'The largest files:', '', '| file | functions | bytes | file | functions | bytes |', '|---|---|---|---|---|---|']
cell = lambda x: f'`{x[3][9:]}` | {x[0]} of {x[1]} | {x[2]:,}'
for i in range(0, len(big), 2):
    out.append('| ' + ' | '.join(cell(x) for x in big[i:i + 2]) + (' |' if i + 1 < len(big) else ' | | | |'))
p = 'docs/matching_build.md'
t = open(p, encoding='utf-8', newline='').read()
nl = '\r\n' if '\r\n' in t else '\n'
t = t.replace('\r\n', '\n')
a, b = '<!-- parts -->\n', '<!-- /parts -->\n'
i, j = t.index(a) + len(a), t.index(b)
open(p, 'w', encoding='utf-8', newline='').write((t[:i] + '\n'.join(out) + '\n' + t[j:]).replace('\n', nl))
