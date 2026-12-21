"""Check the overlay format without running it."""
from pathlib import Path
import struct
import hashlib
import sys
import zipfile

src = Path(sys.argv[1] if len(sys.argv)>1 else 'OneNX.ovl')
if src.suffix == '.zip':
    with zipfile.ZipFile(src) as z:
        assert not z.testzip()
        b = z.read('switch/.overlays/OneNX.ovl')
        assert not any(name.startswith("config/onenx/lang/") for name in z.namelist())
        assert not any(".packages" in p for p in z.namelist())
        files = [f for f in z.namelist() if not f.endswith('/')]
        assert {f.split('/')[0] for f in z.namelist()} == {'switch','atmosphere','config'}
        assert len(files)==4 and len(set(files))==4
        folder = 'atmosphere/contents/4200004F4E454E58/'
        assert z.read(folder+'flags/boot2.flag') == b''
        nsp = z.read(folder+'exefs.nsp')
        assert b"boot.log" not in nsp
        assert nsp[:4] == b'PFS0'
        count, names = struct.unpack_from('<II',nsp,4)
        assert count == 2
        table = 16+count*24
        parts = {}
        for i in range(count):
            off, length, name = struct.unpack_from('<QQI',nsp,16+i*24)
            filename = nsp[table+name:table+names].split(b'\0')[0]
            start = table+names+off
            parts[filename] = nsp[start:start+length]
            assert len(parts[filename]) == length
        assert parts[b'main'][:4] == b'NSO0'
        meta = parts[b'main.npdm']
        assert meta[:4] == b'META' and b'onenx-boot' in meta
        assert meta.count(struct.pack('<Q',0x4200004F4E454E58)) == 3
        assert b'bsd:u' in meta and b'fsp-srv' in meta and b'ssl' in meta
        rgba = z.read('config/ultrahand/assets/notifications/OneNX.rgba')
        assert len(rgba) == 10000
        assert rgba == (Path(__file__).resolve().parents[1] / 'assets/OneNX.rgba').read_bytes()
else:
    b = src.read_bytes()
u32 = lambda i: struct.unpack_from('<I', b, i)[0]
assert b[16:20] == b'NRO0'
mod = u32(4)
assert b[mod:mod+4] == b'MOD0'
assert b'LNY2' in b[mod:mod+96]
aset = u32(24)
assert b[aset:aset+4] == b'ASET'
off, length = struct.unpack_from('<QQ', b, aset+24)
assert length >= 0x4000 and aset+off+length <= len(b)
nacp = b[aset+off:aset+off+length]
assert nacp.split(b'\0')[0] == b'OneNX'
assert nacp[0x200:0x300].split(b'\0')[0] == b'MiSi'
assert nacp[0x3060:0x3070].split(b'\0')[0] == b'1.0.0'
assert b'ppkantorski/Status-Monitor-Overlay\0' in b
assert b'https://api.github.com/repos/' in b
for label in ("Update OneNX","Options","Startup delay","Notification duration","HOS update checks","000MiSi/OneNX","Game Versions", "Game Updates", "No updates found",  "Check game updates", "16BitWonder/nx-versions/master/versions.txt", "Restore Hekate original", "HOS Version", "Check SD compatibility and stability", "THZoria/NX_Firmware", "Invalid Hekate backup", "Low memory - try again", "Installed / Latest", "Reinstall", "Install", "dist_ext.zip", "sdout.zip", "ppkantorski/ReverseNX-RT", "ndeadly/MissionControl", "Lightos1/NX-FanControl", "ovlSysmodules.ovl", "QuickNTP.ovl", "ovlEdiZon.ovl", "sys-dock.zip", "dominatorul/emummc-overclocking", "DDR166", "DDR200", "DDR250", "SDR142", "SDR166", "SDR204", "SDR250", "Select", "Delete", "Clear selection", "Check compatibility before updating.", "available. Update from Options", "Restart", "Install latest versions", "OneNX/1.0.0"):
    assert label.encode() in b, label
for removed in (b"check.log", b"boot.log", b"Game Updated", b"All in one Switch homebrew updater Overlay", b"Check busy or SD unavailable", b"Instalar todas las actualizaciones", b"language.txt", b"Review selection", b"Finish in Packages", b"Get all available updates", b"Homebrew updates", b"Test notification", b"GitHub access or rate limit", b"Select a current version to reinstall", b"Custom Update", b"Update All", b"Reinstall current versions", b"Switch AIO", b"Load preset", b"Save preset", b"Before you install", b"masagrator/ReverseNX-RT", b"dist.zip\0"):
    assert removed not in b, removed
wordmark = (Path(__file__).resolve().parents[1] / "assets/packed/wordmark.bin").read_bytes()
assert len(wordmark)==168*39*4 and wordmark in b
assert min(wordmark[3::4])==0 and max(wordmark[3::4])==255
icon = (Path(__file__).resolve().parents[1] / 'assets/packed/onenx.bin').read_bytes()
assert len(icon) == 50 * 50 * 2 and icon in b
assert icon[1] & 15 == 0 and icon[2*(25*50+25)+1] & 15 == 15
assert b.endswith(b'ULTR')
print('OK NRO0 MOD0 LNY2 ASET NACP ULTR | SHA-256', hashlib.sha256(b).hexdigest())
