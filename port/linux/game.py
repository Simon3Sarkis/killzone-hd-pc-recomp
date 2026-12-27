"""Killzone HD (2012) for the general Linux setup (kit: linux_setup). Everything that is this game and no other: what the player's files have to look like, and the steps from them to the game's own code. The steps are those of build/made/prepare.txt (Windows)."""
from words import _
PAGE = 'Simon3Sarkis/killzone-hd-pc-recomp'                            # the public page with the releases: "Check for updates" looks there
TITLE, PROGRAM, FOLDER, TITLE_ID, VERSION = 'Killzone HD', 'killzone-hd', 'KillzoneHD', 'BCES01743', '1.0.1'
CODE = 'tmx_code.so'                                                   # the player's half: the game's own program, translated and compiled here
EDITION = 'Killzone HD, European edition (BCES01743)'; SOUNDS_LIKE = ('killzone', 'killzonehd')
SAMPLE = (('PS3_GAME/USRDIR/EBOOT.BIN', 19708512), ('PS3_GAME/USRDIR/data_ps3.psarc', 3416897765))      # always there; the first one is the program and begins with SCE
DISC_FILES, DISC_BYTES = 12, 3_440_000_000                              # of a whole copy, without PS3_UPDATE
# What the game cannot do without. The number of files says nothing: copies differ by small files that copying tools add (issue 1: a whole disc with 10, ours had 12)
DISC_NEEDED = ('PS3_GAME/PARAM.SFO', 'PS3_GAME/TROPDIR/NPWR03819_00/TROPHY.TRP') + tuple(n for n, _size in SAMPLE)
SYSTEMS, SYSTEMS_TEXT = ('4.92', '4.93'), '4.92 / 4.93'
UPDATE = None; UPDATE_SAMPLE = (); PACKAGES = ()                       # the disc's own version is the one this port is made for
PARCELS = dict(
    rpcs3=[dict(what='RPCS3', source='github.com/RPCS3', url='https://github.com/RPCS3/rpcs3-binaries-linux/releases/download/build-127867be7ace3eb40b2bdc0ac0b2e75bfedce18b/rpcs3-v0.0.44-20783-127867be_linux64.AppImage', file='rpcs3-v0.0.44-20783-127867be_linux64.AppImage', bytes=84066152, sha256='4f06dfa1f02b917ae09d19a48ac579365557a4ceb43eb1918f6bb71f6b9d8f89')],
    system=[dict(what='PS3 system software 4.93', source='playstation.net', url='http://dus01.ps3.update.playstation.net/update/ps3/image/us/2026_0318_a2b60b6ac1d2e49e230144345616927c/PS3UPDAT.PUP', file='PS3UPDAT.PUP', bytes=206197916, sha256='158471fd834f8ea8036136b6aab43cd86c7ba73d79ca30e0af3c0fe0001cf365')], update=[])
def WHAT_TO_BRING(): return _('It is the European edition, BCES01743: a decrypted disc image (.iso), or a folder with PS3_GAME in it.')
def UPDATE_HELP(): return ''
EBOOT = {'1.00': '442672e3651f3d16bb942d392c374759f999a2bf'}; CHANGES = {'1.00': 'patches.txt'}
def version_of(update): return '1.00'
def encrypted(version):                                                # from, the name for RPCS3, the name it gives, where to, SHA-1 of the right one, kind
    return [(('disc', 'PS3_GAME/USRDIR/EBOOT.BIN'), 'EBOOT.BIN', 'EBOOT.elf', 'exe/game/EBOOT.elf', EBOOT[version], 'program'),
            (('system', 'sys/external/libsre.sprx'), 'libsre.sprx', 'libsre.prx', 'exe/system/libsre.prx', 'c2f5d2dbf1c58eadcc3367dc34b28f80c4251a67', 'library'),
            (('system', 'sys/external/flashMP3.pic'), 'flashMP3.pic', 'flashMP3.pic', 'exe/system/flashMP3.pic', '421bfa0839843c6c917616c96eeae2b7f6fa95bf', 'data')]      # the console's own MP3 decoder for an SPU, not encrypted
# ---- translating: rounds of commands; those of one round may run at the same time. {ppu}, {py}. All paths from the working folder. The lists of the game lie beside the translators
def rounds(version):
    py = ['{py}', '-I', '-B', '-X', 'utf8']; L = 'tools/ppu/'
    return [[[*py, 'tools/ppu/link_prx.py', 'exe/system/libsre.prx', '0x02000000', 'exe/system/libsre.elf']],
            [[*py, 'tools/scan/spu_library.py', 'exe/system/spu', 'libsre=2000000'], [*py, 'tools/scan/spu_files.py', 'exe/system/flashMP3.pic', 'exe/spu_files'], [*py, 'tools/scan/spu_programs.py', 'exe/game/EBOOT.elf', 'exe/game/spu']],
            [['{ppu}', 'exe/game/EBOOT.elf', 'generated/main', '--hooks', L + 'hooks.txt', '--patches', L + 'patches.txt', '--careful-waits'],
             ['{ppu}', '--module', 'libsre', '1000', 'exe/system/libsre.elf', 'generated/libsre', '--careful-waits'],
             [*py, 'tools/spu/translate.py', '--natives', 'tools/spu/natives.txt', 'exe/game/spu', 'exe/system/spu', 'exe/spu_files', 'generated/spu']]]
# ---- compiling. Never -ffreestanding: then every memcpy of 4 or 8 bytes in the translated code becomes a call
FLAGS = '--target=x86_64-unknown-linux-gnu -std=c++20 -O2 -fPIC -fvisibility=hidden -nostdinc -fms-extensions -fno-strict-aliasing -Xclang -fms-volatile -ffp-contract=off -march=haswell -mtune=znver2 -fno-math-errno -fno-omit-frame-pointer -fno-exceptions -fno-rtti -fno-stack-protector -fno-threadsafe-statics -w -DTMX_MODULE'.split()
GROUPS = (('main', 'generated/main/*.cpp', []), ('libsre', 'generated/libsre/*.cpp', ['-frounding-math']), ('spu', 'generated/spu/*.cpp', ['-DTMX_SPU_ONLY_NARROW', '-frounding-math']), ('split', 'code/module.cpp', ['-frounding-math', '-DTMX_SPU_ONLY_NARROW']))
INCLUDES = ('code/linux', '{clang}', 'include', 'code')                # in this order; {clang}: the compiler's own
LINK = '-shared -Bsymbolic --gc-sections --no-undefined -z now -z relro --build-id=sha1 -soname tmx_code.so --strip-all'.split()
def PROFILE(version): return ''                        # how often which piece of code runs, for a faster result
LEAST_FILES, LEAST_BYTES, MARK = 200, 20_000_000, b'tmx_game_code\0'
KEEP = ('exe',)                                                        # of the working folder, into data/ of the installation
SAVE = None                                                            # saves of RPCS3 are not brought over yet
# ---- how long the parts take on a Steam Deck, in seconds: for the bar and the time left
SECONDS = dict(rpcs3=8, update=0, decrypt=2, translate=30, compile=500, disc=20, finish=5, shaders=15)
WORK_ROOM = 2_600_000_000                                              # bytes that the work needs beside the game's files
