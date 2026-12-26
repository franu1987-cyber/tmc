#!/usr/bin/env python3
"""Every Spanish format string must take the same arguments as its English key."""
from pathlib import Path
import re

text = (Path(__file__).resolve().parents[1] / 'port/port_ui_es.inc').read_text()
pairs = re.findall(r'\{ "((?:[^"\\]|\\.)*)",\s*"((?:[^"\\]|\\.)*)" \}', text)
spec = lambda s: re.findall(r'%[-0-9.*#+]*(?:ll|z|l)?[a-zA-Z]', s.replace('100% ', '').replace('100%', ''))
assert len(pairs) > 800
assert len({en for en, _ in pairs}) == len(pairs), 'duplicate key'
for en, es in pairs:
    assert spec(en) == spec(es), (en, es)
print(f'{len(pairs)} UI strings OK')
