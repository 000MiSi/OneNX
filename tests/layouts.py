"""Generate offline packaging changes for the desktop installer tests."""
import hashlib
import json
from pathlib import Path
import zipfile

fixtures = Path('fixtures')
out = Path('layouts')
for name, repo, filename in [
    ('wrapped', 'sys-dock', 'sys-dock.zip'),
    ('mixed', 'sys-dock', 'sys-dock.zip'),
    ('unsafe', 'sys-dock', 'sys-dock.zip'),
    ('unknown', 'sys-dock', 'sys-dock.zip'),
    ('empty', 'sys-dock', 'sys-dock.zip'),
    ('without-benchmark', 'Horizon-OC', 'dist_ext.zip'),
    ('without-sdbench', 'emummc-overclocking', None),
]:
    data = json.loads((fixtures / (repo+'.json')).read_text())
    if not filename:
        filename = 'v'+data['tag_name'].lstrip('v')+'-DDR200.zip'
    asset = next(a for a in data['assets'] if a['name']==filename)
    target = out / name
    target.mkdir(parents=True, exist_ok=True)
    path = target / filename
    with zipfile.ZipFile(fixtures / filename) as src, zipfile.ZipFile(path, 'w', compression=zipfile.ZIP_DEFLATED) as dst:
        dst.writestr('README.md', 'Release documentation')
        for entry in src.infolist():
            if entry.is_dir() or entry.filename in ('switch/Benchmark-Toolbox.nro','switch/sdbench.nro'):
                continue
            prefix = './SDCard/' if name in ('wrapped','mixed') else ''
            contents = src.read(entry)
            if name=='empty' and entry.filename.endswith('exefs.nsp'):
                contents = b''
            dst.writestr(prefix+entry.filename, contents)
        if name=='unsafe': dst.writestr('../outside.bin', b'x')
        if name=='mixed': dst.writestr('config/mixed.ini', b'x')
        if name=='unknown': dst.writestr('switch/other.nro', b'x')
    asset['size'] = path.stat().st_size
    asset['digest'] = 'sha256:'+hashlib.sha256(path.read_bytes()).hexdigest()
    (target/'release.json').write_text(json.dumps(data))
