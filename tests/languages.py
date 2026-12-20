"""Regenerate the embedded Spanish fallback and the English translation template."""
from pathlib import Path
base = Path(__file__).resolve().parents[1]
es = (base/'lang/es.ini').read_text(encoding='utf-8')
keys = [line.split('=',1)[0] for line in es.splitlines()]
assert len(keys)==len(set(keys)) and len(es.encode())<=16384
(base/'lang/en.ini').write_text(''.join(f'{k}={k}\n' for k in keys),encoding='utf-8')
(base/'source/spanish.inc').write_text('R"ES('+es+')ES"\n',encoding='utf-8')
