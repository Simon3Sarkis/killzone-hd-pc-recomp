# The pictures of the setup window and of folders in the guide, for make_pictures.py and explorer_pictures.py. W: the work folder, comes from there. The files that are found: real ones of the person the port is for, linked, never copied out (REAL), or made up; shown are neutral folders
import os, re, shutil, subprocess
from pathlib import Path
import made_up as m
TITLE = 'Killzone HD'; EXE = TITLE + '.exe'; ID = 'BCES01743'; GAME = 'Killzone HD'
PORT = Path('F:/ports/Killzone/1 Killzone HD/port'); REAL = Path('F:/port-work/setup'); NAME = f'{TITLE.replace(chr(32), chr(45))}-v' + re.search(r'(?m)^version = ([\d.]+)', (PORT / 'game.txt').read_text('utf8'))[1] + '-Windows-x64'
m.SOME = {'PS3_GAME/USRDIR/EBOOT.BIN': 19708512, 'PS3_GAME/USRDIR/data_ps3.psarc': 3416897765}
def link(a, b): b.parent.mkdir(parents=True, exist_ok=True); b.exists() or os.link(a, b)
def iso(d): r = REAL / 'iso/My game/Killzone test.iso'; link(r, d / f'{TITLE}.iso') if r.exists() else m.put(d / f'{TITLE}.iso', b'', 3_620_000_000)      # made up when the real one is gone: only its size is seen
def copy(d): m.game(d / TITLE, GAME, ID) if not (REAL / 'fakecopy').exists() else shutil.copytree(REAL / 'fakecopy/PS3_GAME', d / TITLE / 'PS3_GAME', copy_function=os.link, dirs_exist_ok=True)
def all_there(d): iso(d); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP')
def missing(d): iso(d)
def encrypted(d): m.image(d / f'{TITLE}.iso', GAME, ID, encrypted=True, films=3); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP')
def real_one(d): copy(d); shutil.copytree(REAL / 'iso/My game/RPCS3', d / 'RPCS3', dirs_exist_ok=True); link(REAL / 'iso/My game/PS3UPDAT.PUP', d / 'PS3UPDAT.PUP')
def own_copy(): c = W / 'one/copy'; c.exists() or (copy(c), m.rpcs3(c / 'RPCS3')); return c
def older():                                                          # an installed earlier version, as its shortcut shows it
    at, s, c = W / 'installed', W / 'shortcuts/Desktop', own_copy(); u = at / 'recompdata/user'; u.mkdir(parents=True, exist_ok=True); s.mkdir(parents=True, exist_ok=True)
    if not (at / EXE).exists(): (at / EXE).write_bytes(b'MZ')
    (u / 'setup.ini').write_text(f'[setup]\ndisc = {(c / TITLE).as_posix()}\ndecrypt = {(c / "RPCS3/rpcs3.exe").as_posix()}\ninstalled = 0.0.9\n', 'utf8')
    subprocess.run(['powershell', '-NoProfile', '-Command', f'$s = (New-Object -ComObject WScript.Shell).CreateShortcut("{s / (TITLE + ".lnk")}"); $s.TargetPath = "{at / EXE}"; $s.Save()'], check=True); return ''
def damaged(home):                                                    # an installation whose copy of the game has lost a file
    shutil.copytree(REAL / 'in3/recompdata', home / 'recompdata', copy_function=os.link, ignore=shutil.ignore_patterns('user', 'logs', 'reports')); c = W / 'one/damaged'; c.exists() or copy(c); (c / TITLE / 'PS3_GAME/USRDIR/EBOOT.BIN').unlink(missing_ok=True); u = home / 'recompdata/user'; u.mkdir(parents=True)
    t = (REAL / 'in3/recompdata/user/setup.ini').read_text('utf8'); (u / 'setup.ini').write_text(re.sub(r'(?m)^(disc|disc_from) = .*$', lambda k: f'{k[1]} = {(c / TITLE).as_posix()}', t), 'utf8')
SNAP = 'snap guide; close'
PICTURES = {
    'dialog_repair': dict(exe=EXE, message=True, fill=damaged),
    'setup_all': dict(exe=EXE, fill=all_there, script=SNAP), 'setup_missing': dict(exe=EXE, fill=missing, script=SNAP), 'setup_encrypted': dict(exe=EXE, fill=encrypted, script=SNAP),
    'setup_options': dict(exe=EXE, fill=all_there, script='press options; ' + SNAP), 'setup_update': dict(exe=EXE, fill=lambda d: d.mkdir(parents=True), at=older, shortcuts=W / 'shortcuts', script=SNAP, **{'as': [(W / 'one/copy', 'C:\\Games\\My game')]}),
    'setup_progress': dict(exe=EXE, real=True, script='press install', take='progress', env=dict(TMX_JOBS='14'), line=['--snap-at', '80', '--no-shaders'], at=W / 'installed_real', **{'as': [(W / 'installed_real', 'C:\\Users\\You\\AppData\\Local\\Programs\\' + TITLE)]}),
}
# Folders as Windows shows them
def zipped(d):                                                        # the download: a real zip file with the names that are in it
    import zipfile; d.mkdir(parents=True); z = zipfile.ZipFile(d / f'{NAME}.zip', 'w'); [z.writestr(f'{NAME}/{n}', b'x') for n in ('bin/VERSION', f'{TITLE} - Guide.pdf', f'{TITLE} Configuration.exe', EXE, 'README.txt', 'recomplauncher.json')]; z.writestr(f'{NAME}/bin/tools', os.urandom(1 << 20) * 86); z.close()
def unpacked(d):
    d.mkdir(parents=True); (d / 'bin').mkdir()
    for n in (EXE, f'{TITLE} Configuration.exe', 'README.txt', 'recomplauncher.json'): shutil.copy2(W / 'release' / n, d)
    p = PORT / f'launcher/packaging/{TITLE} - Guide.pdf'; shutil.copy2(p, d) if p.exists() else m.put(d / p.name, b'%PDF-1.4', 5_000_000)
def one_folder(d): iso(d); m.archive7(d / m.RPCS3_7Z); m.system(d / 'PS3UPDAT.PUP'); (d / NAME).mkdir()
def one_folder_dirs(d): [(d / n).mkdir(parents=True) for n in (NAME, 'RPCS3', TITLE)]; m.system(d / 'PS3UPDAT.PUP')
SHOWN = W / 'shown'
FOLDERS = {
    'folder_zip': dict(folder=SHOWN / '1/My game', fill=zipped, size=(1120, 480), more=f'--menu "{NAME}.zip"'), 'folder_extract': dict(folder=SHOWN / '1/My game', fill=zipped, size=(1120, 560), more=f'--do extract "{NAME}.zip" "C:\\Games\\My game\\{NAME}"', only=True),
    'folder_unpacked': dict(folder=SHOWN / f'2/{NAME}', fill=unpacked, size=(1000, 400), more='--no-types'), 'folder_all': dict(folder=SHOWN / '3/My game', fill=one_folder, size=(1120, 330)), 'folder_dirs': dict(folder=SHOWN / '4/My game', fill=one_folder_dirs, size=(1000, 330)),
}
