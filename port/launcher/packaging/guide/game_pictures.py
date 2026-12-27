"""python game_pictures.py   the pictures of the game for the guide, out of the test runs (work/killzone1/runs; gshots.sh, gshots2.sh, gshots3.sh, up.sh). The menu is dark on paper, so its pages are made a little brighter here"""
import glob
from pathlib import Path
from PIL import Image, ImageEnhance
R = 'F:/port-work/runs/'; OUT = Path(__file__).resolve().parent / 'pictures'
FROM = {'game_main': ('i_1/shot_038*', 1.25), 'game_options': ('g_1/shot_038.5*', 1.25), 'game_changed': ('g_1/shot_044.8*', 1.25), 'game_question': ('g_1/shot_047.8*', 1.25), 'game_graphics': ('g_8/shot_043.5*', 1.25), 'game_controls': ('g_7/shot_043.5*', 1.25), 'game_hdr': ('g_5/shot_046*', 1.25),
        'game_licence': ('j_3/shot_050.5*', 1.25), 'game_photo': ('ph10/shot_062*', 1.1), 'game_play': ('c_dlss/shot_057*', 1.1)}
for name, (at, light) in FROM.items():
    i = Image.open(sorted(glob.glob(R + at + '.png'))[0]).convert('RGB'); i.thumbnail((1600, 900), Image.LANCZOS); ImageEnhance.Brightness(i).enhance(light).save(OUT / f'{name}.png', optimize=True); print(name)
