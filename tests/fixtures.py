"""Download test fixtures without installing or running the binaries."""
import hashlib
import json
from pathlib import Path
import ssl
import sys
import urllib.request

out = Path(sys.argv[1])
out.mkdir(parents=True,exist_ok=True)
repos = ['Atmosphere-NX/Atmosphere','CTCaer/hekate','Horizon-OC/Horizon-OC','masagrator/SaltyNX',
         'masagrator/FPSLocker','ppkantorski/ReverseNX-RT','ppkantorski/Status-Monitor-Overlay',
         'ppkantorski/Ultrahand-Overlay','ndeadly/MissionControl','Lightos1/NX-FanControl',
         'ppkantorski/ovl-sysmodules','ppkantorski/QuickNTP','proferabg/EdiZon-Overlay','masagrator/sys-dock','dominatorul/emummc-overclocking','000MiSi/OneNX']
files = {'dist_ext.zip','SaltyNX.zip','fusee.bin','FPSLocker.ovl','ReverseNX-RT-ovl.ovl',
         'Status-Monitor-Overlay.ovl','sdout.zip','NX-FanControl.zip',
         'ovlSysmodules.ovl','QuickNTP.ovl','ovlEdiZon.ovl','sys-dock.zip'}

def read(url):
    request = urllib.request.Request(url,headers={'User-Agent':'OneNX-tests'})
    with urllib.request.urlopen(request,timeout=90,context=ssl.create_default_context()) as response:
        assert response.geturl().startswith('https://')
        data = response.read(32*1024*1024+1)
        assert len(data)<=32*1024*1024
        return data

for repo in repos:
    data = read(f'https://api.github.com/repos/{repo}/releases/latest')
    (out/(repo.split('/')[-1]+'.json')).write_bytes(data)
    for asset in json.loads(data)['assets']:
        filename = asset['name']
        if (repo=="000MiSi/OneNX" and filename.startswith("OneNX-v") and filename.endswith("-SD.zip")) or filename in files or (repo.endswith('emummc-overclocking') and filename.endswith('.zip')) or (filename.startswith(('atmosphere-','hekate_ctcaer_','MissionControl-')) and filename.endswith('.zip')):
            assert '/' not in filename and '\\' not in filename
            assert asset['browser_download_url'].startswith('https://github.com/'+repo+'/releases/download/')
            content = read(asset['browser_download_url'])
            assert asset['digest']=='sha256:'+hashlib.sha256(content).hexdigest()
            (out/filename).write_bytes(content)
            print(repo,filename)
