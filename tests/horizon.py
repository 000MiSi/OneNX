"""Generate offline regression fixtures from official releases and their API JSON.
Run from the project root with paths to 2.6.2 JSON and dist_ext.zip, 2.7.0
JSON and dist_ext.zip, and Hekate JSON and ZIP, in that order.
"""
from pathlib import Path
import json, hashlib, shutil, sys, zipfile

out=Path('hoc-test')
out.mkdir(exist_ok=True)
def verified(meta,src):
    data=json.loads(Path(meta).read_text())
    digest='sha256:'+hashlib.sha256(Path(src).read_bytes()).hexdigest()
    a=next(a for a in data['assets'] if a['digest']==digest)
    assert Path(a['name']).name==a['name']
    return data,a

legacy,old,current,new,hk,hzip=sys.argv[1:]
h,asset=verified(hk,hzip)
(out/'hekate.json').write_text(json.dumps(h))
with zipfile.ZipFile(hzip) as z:
    for name in ('bootloader/update.bin','bootloader/sys/nyx.bin'):
        (out/Path(name).name).write_bytes(z.read(name))
for folder in ('current','legacy','partial','missing'):
    dest=out/folder
    dest.mkdir(exist_ok=True)
    shutil.copyfile(hzip,dest/asset['name'])
    source=old if folder=='legacy' else new
    data,a=verified(legacy if source==old else current,source)
    assert a['name']=='dist_ext.zip'
    path=dest/a['name']
    if folder in ('legacy','current'):
        shutil.copyfile(source,path)
    else:
        with zipfile.ZipFile(source) as z, zipfile.ZipFile(path,'w') as w:
            for i in z.infolist():
                if folder=='missing' and i.filename=='atmosphere/kips/hoc.kip': continue
                w.writestr(i,z.read(i))
            if folder=='partial': w.writestr('payload.bin',b'incomplete')
        a['size']=path.stat().st_size
        a['digest']='sha256:'+hashlib.sha256(path.read_bytes()).hexdigest()
    (dest/'hoc.json').write_text(json.dumps(data))
