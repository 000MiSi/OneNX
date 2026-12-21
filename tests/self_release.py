"""Generate offline GitHub metadata for a locally built OneNX SD archive."""
import hashlib, json, shutil, sys
from pathlib import Path
src=Path(sys.argv[1])
out=Path(sys.argv[2])
out.mkdir(exist_ok=True,parents=True)
version=src.name.removeprefix('OneNX-v').removesuffix('-SD.zip')
asset=dict(name=src.name,size=src.stat().st_size,digest='sha256:'+hashlib.sha256(src.read_bytes()).hexdigest(),
           browser_download_url=f'https://github.com/000MiSi/OneNX/releases/download/v{version}/{src.name}')
(out/'OneNX.json').write_text(json.dumps(dict(draft=False,prerelease=False,tag_name='v'+version,assets=[asset])))
shutil.copyfile(src,out/src.name)
