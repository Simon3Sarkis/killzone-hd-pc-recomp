"""The effects of the PlayStation 2 (src/ps2_*.cpp): python tests/ps2_style.py [ARCHIVE]        in the folder of the game, a few seconds
An archive is made up here, changed by src/changed_archive.h, and read again by other code: what was changed is right, all else is as before. Reflections, tracers and the time of the flashes: with a small program and numbers of the test's own.
ARCHIVE: the player's data_ps3.psarc, only read. Every file that the effects change has to come out as it was when it was looked at in the game; the sums are below."""
import os, random, re, struct, subprocess, sys, tempfile, zlib
from pathlib import Path
G = Path(__file__).resolve().parents[1]; KIT = Path(os.environ.get('PORT_KIT') or G.parent / 'kit'); os.environ.setdefault('PORT_GAME', str(G)); sys.path.insert(0, str(KIT / 'tools')); import where
SUMS = {
    'AllWeapons.Default.core': 'e7d94ebbdca316428420932336630a49187b81a21c566f3e6a3c0463d2d93ee5',
    'Custom.MaterialEffects.core': '68db0336d3b7a7a8806573b8a87c7e2ede7e05829ba06b78d11e1f2aa2f721c3',
    'Entity.Helghast.3rd.BaseCommander.core': '65410f70fa0e229673f431b107aa06e9e8a94b68156aa6f27e8bb89242be3f83',
    'Entity.Helghast.3rd.BodyGuard.core': '726c18c373951fda84aa104bd285b6b8f73f018992d4e9f361d6a0806b16580c',
    'Entity.Helghast.3rd.Elite.core': '509f2c219dcc9b314ca3d4ae2fde1b4f34b3b88eeeb1c53e0dcf4693621cb89d',
    'Entity.Helghast.3rd.Light.core': '23a6cc21a6541d0b156e1709829d5a777eae5c5f56c81b6e0a1df34b8e445b66',
    'Entity.Helghast.3rd.Sniper.core': 'd182e07256b47f19b2ffa81cc935a76120a26266f3ff730d4b508d0cdb67739b',
    'Entity.Helghast.3rd.Soldier.core': 'b956a75dd5e2a4824fafda9203012898b4242c190b0616be3a8de87334292c7d',
    'Entity.Player.3rd.HGHonline.core': '42067db410349bc2f398426195eeb26445712490e0d86f58e04675fe053a0192',
    'Level.3.Station.core': '99d0492770d9dba889c41bb8b81ea51b3e18d29e66c08f1bec7d28fa9bb3bdaa',
    'Level.4.Lift.core': 'bb56160ef5c992b10a4e6c856aab318a97db1fd7c82daf272d97ff0876535055',
    'Level.4.Mall.core': 'a77b9ff0b46aa90bbbebef029739211090af7e11da3afcabaeb4dad3715a15bd',
    'Level.4.Street1.core': '6915f8a98a965611f37afd5f8272245da106e3f2a1ba87897f2a4aec96401c2c',
    'Level.4.Street2.core': '4a6b343d6f7723cef42441e57c9196b51a1494d13739ddd79cb12142a72f77b8',
    'Level.9.AlpineValley.core': 'b832bc4040dd62bdb64dfc04c245fa28e7a376d6695ad0e1df80af130757d938',
    'Level.ShootingRange.core': 'bc533e0a46511b00da96c6076fe281592cd39d811a0c3c58ccb38d221fabbc86',
    'Level.SuperLevel.core': 'fa47a837e2764a229c300b5586cc82a95d6d584aa6060d8157d139f558109c51'}
BLOCK = 65536
def archive(files):                                                    # PSARC with zlib: a block that does not get smaller stands there as it is, a whole one with the size 0
    files = [('', '\n'.join('Folder/' + n for n, _ in files).encode()), *files]; rows = sizes = body = b''; k = 0; table = 32 + 30 * len(files) + 2 * sum((len(d) + BLOCK - 1) // BLOCK for _, d in files)
    for _, d in files:
        rows += bytes(16) + struct.pack('>I', k) + len(d).to_bytes(5, 'big') + (table + len(body)).to_bytes(5, 'big')
        for a in range(0, len(d), BLOCK): b = d[a:a + BLOCK]; z = zlib.compress(b, 9); z = z if len(z) < len(b) else b; sizes += struct.pack('>H', len(z) % BLOCK); body += z; k += 1
    return struct.pack('>4sI4sIIIII', b'PSAR', 0x10004, b'zlib', table, 30, len(files), BLOCK, 0) + rows + sizes + body
def unpacked(a):
    table, _, n = struct.unpack_from('>III', a, 12); o = []
    for i in range(n):
        k, size, at = (int.from_bytes(a[32 + 30 * i + f:32 + 30 * i + t], 'big') for f, t in ((16, 20), (20, 25), (25, 30))); d = b''
        while len(d) < size: s = struct.unpack_from('>H', a, 32 + 30 * n + 2 * k)[0] or BLOCK; assert 32 + 30 * n + 2 * k + 2 <= table; b = a[at:at + s]; d += b if s == min(BLOCK, size - len(d)) else zlib.decompress(b); k += 1; at += s
        o.append(d)
    return dict(zip([x.rsplit('/', 1)[1] for x in o[0].decode().split('\n')], o[1:]))
r = random.Random(1); noise = lambda n: bytes(r.randrange(256) for _ in range(n)); text = lambda n: (b'some words that pack well, %d ' % n * (n // 20))[:n]
files = [('First.bin', text(1000)), ('Grows.bin', text(90000)), ('Other.bin', noise(500)), ('Large.bin', noise(65536) + text(140000)), ('Small.bin', text(77)), ('Last.bin', noise(65536))]
with tempfile.TemporaryDirectory() as t:
    t = Path(t); exe = t / 'ps2_style.exe'; c = subprocess.run([str(where.CLANG_CL), '-nologo', '-std:c++20', '-O2', '-EHsc', '-arch:AVX2', '-clang:-Wall', '-D_CRT_SECURE_NO_WARNINGS', *(f'-I{KIT / x}' for x in ('runtime/include', 'runtime/src', 'third_party')), str(G / 'tests/ps2_style.cpp'), str(KIT / 'runtime/src/programs.cpp'), f'-Fe{exe}', f'-Fo{t}/', '-link', 'user32.lib'], capture_output=True, text=True, errors='replace'); print((c.stdout + c.stderr)[-3000:].strip())
    if c.returncode: sys.exit('it does not compile')
    (t / 'in').write_bytes(archive(files)); bad = subprocess.run([exe, t / 'in', t / 'out']).returncode; want = {n: bytearray(d) for n, d in files}; want['Grows.bin'][5] ^= 255; want['Grows.bin'] += b'\7' * 150000; want['Large.bin'][70001] ^= 255; want['Small.bin'][0] = 99; got = unpacked((t / 'out').read_bytes())
    for n in want: bad += got[n] != want[n]; got[n] == want[n] or print('WRONG:', n)
    if len(sys.argv) > 1: o = subprocess.run([exe, '--game', sys.argv[1]], capture_output=True, text=True); print(o.stdout); s = dict(re.findall(r'^file \S+/(\S+) (\w{64})$', o.stdout, re.M)); bad += o.returncode + (s != SUMS); [print('WRONG:', n) for n in SUMS if s.get(n) != SUMS[n]]
print('all right' if not bad else 'WRONG'); sys.exit(bool(bad))
