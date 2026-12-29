"""Find add-ons reaching Streamline through repository-local literal includes."""

import re
import sys
from collections import defaultdict
from pathlib import Path

root = Path(sys.argv[1]).resolve()
entries = [Path(line).resolve() for line in sys.stdin.read().splitlines()]
pending = list(entries)
parents = defaultdict(set)
visited = set()
consumers = set()
include = re.compile(r'^\s*#\s*include\s*[<"]([^>"\n]+)[>"]', re.MULTILINE)
while pending:
    path = pending.pop()
    if path in visited:
        continue
    visited.add(path)
    if path == root / 'src/mods/streamline.hpp':
        consumers.add(path)
    for name in include.findall(path.read_text(encoding='utf-8-sig', errors='surrogateescape')):
        if name == 'renodx/mods/streamline/embed/shaders.h':
            consumers.add(path)
            continue
        header = path.parent / name
        if not header.is_file():
            continue
        header = header.resolve()
        if not any(header.is_relative_to(root / folder) for folder in ('src', 'test')):
            continue
        parents[header].add(path)
        pending.append(header)

pending = list(consumers)
while pending:
    for parent in parents[pending.pop()] - consumers:
        consumers.add(parent)
        pending.append(parent)

print(';'.join(path.as_posix() for path in entries if path in consumers))
Path(sys.argv[2]).write_text(';'.join(sorted(path.as_posix() for path in visited)), encoding='utf-8')
