r"""Builds the playable game folder from the original disc: no installer, nothing written outside the folder.

    python tools/build.py [--out game]

Source: Dragon Throne PC.iso (the US disc, 2002-03-05), unpacked the first time with 7-Zip into extracted/iso and its
InstallShield 6 cabinets with tools/is6cab.py into extracted/cab/<file group>.

Layout, as the installer's "Maximum" setup leaves it: the exe from the disc root (as DragonThroneGame.exe); the "Data" file group (DATA, LEVS,
SCNS, Face, Mfx.dll, game state files); the "Res565" group's Res\ (pictures for 16-bit RGB565 displays, which is
what our ddraw.dll offers); the text of every language in DATA\ (English and Traditional Chinese from the disc,
Italian, French, German, Spanish, Polish and Russian from deps\epic: the registry value Language picks one) and the
digital edition's two font sets in DATA\BASE and DATA\RUSSIAN (ddraw.dll picks the set for the language); the voices
in Dialog\ and the movies in DATA\ (the same for every language). Files already in the
folder that are not ours (settings, saves, logs) are kept; files are rewritten only when their size or date differs.
"""
import argparse
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
ISO = os.path.join(ROOT, 'Dragon Throne PC.iso')
DISC = os.path.join(ROOT, 'extracted', 'iso')
CAB = os.path.join(ROOT, 'extracted', 'cab')
SEVENZIP = r'C:\Program Files\7-Zip\7z.exe'

# files the game rewrites (player profile and campaign progress, settings, log): copied only when missing
GAME_STATE = {'default.sty', 'sysinfo.cfg', 'sanguo.log'}

OURS = [
    (os.path.join(ROOT, 'wrapper', 'build', 'ddraw', 'Release', 'ddraw.dll'), 'ddraw.dll'),
    (os.path.join(ROOT, 'wrapper', 'build', 'launcher', 'Release', 'DragonThrone.exe'), 'DragonThrone.exe'),
    (os.path.join(ROOT, 'docs', 'README-Revived.txt'), 'README-Revived.txt'),
    (os.path.join(ROOT, 'wrapper', 'DragonThrone.ini'), 'DragonThrone.ini'),  # only when missing
    (os.path.join(ROOT, 'deps', 'Ir50_32.dll'), 'Ir50_32.dll'),
    # The other languages are not on the US disc: they come from the game's current digital edition (Epic Games
    # Store), which reads the same files. deps\epic\text: its DATA\<language>.tib/.txd/.txs; deps\epic\fonts-base
    # and fonts-russian: the DATA\*.fnt of its two language packs, base.zoomplatform and russian.zoomplatform (zip).
    # Polish needs the base fonts (Polish letters in place of some Latin-1 ones), Russian its own (Cyrillic).
] + [(os.path.join(ROOT, 'deps', 'epic', 'text', f'{lang}.{ext}'), os.path.join('DATA', f'{lang}.{ext}'))
     for lang in ('ITALIAN', 'FRENCH', 'GERMAN', 'SPANISH', 'POLISH', 'RUSSIAN') for ext in ('TIB', 'TXD', 'TXS')
] + [(os.path.join(ROOT, 'deps', 'epic', 'fonts-' + fonts.lower(), f), os.path.join('DATA', fonts, f))
     for fonts in ('BASE', 'RUSSIAN') for f in ('16Point.fnt', '20Point.fnt', '24Point.fnt')
]


def unpack():
    if not os.path.isdir(DISC):
        if not os.path.isfile(ISO):
            sys.exit(f'missing {ISO}')
        subprocess.run([SEVENZIP, 'x', '-y', '-o' + DISC, ISO], check=True, stdout=subprocess.DEVNULL)
    if not os.path.isdir(CAB):
        subprocess.run([sys.executable, os.path.join(ROOT, 'tools', 'is6cab.py'), DISC, CAB], check=True)


def files(top):
    for dp, dn, fn in os.walk(top):
        for f in fn:
            p = os.path.join(dp, f)
            yield os.path.relpath(p, top), p


def copy(src, dst, stats):
    if os.path.isfile(dst) and os.path.getsize(dst) == os.path.getsize(src) and \
            int(os.path.getmtime(dst)) == int(os.path.getmtime(src)):
        stats['same'] += 1
        return
    os.makedirs(os.path.dirname(dst), exist_ok=True)
    shutil.copy2(src, dst)
    stats['copied'] += 1


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out', default=os.path.join(ROOT, 'game'))
    args = ap.parse_args()
    unpack()
    out = args.out
    stats = {'copied': 0, 'same': 0}
    # the exe under another name: Windows' compatibility database knows adsanguo.exe and applies the WinXPSp2_GW
    # layer to it (administrator rights, a virtual registry, Windows XP lies), which the port does not want
    plan = [('DragonThroneGame.exe', os.path.join(DISC, 'AdSanguo.exe'))]
    plan += files(os.path.join(CAB, 'Data'))
    plan += files(os.path.join(CAB, 'Res565'))
    # text: English and Chinese side by side (the fonts are the shared ones)
    plan += [('DATA\\' + f.upper(), os.path.join(DISC, 'English', 'data', f))
             for f in os.listdir(os.path.join(DISC, 'English', 'data'))]
    plan += [('DATA\\' + f.upper(), os.path.join(DISC, 'ChineseTaiwan', 'data', f))
             for f in os.listdir(os.path.join(DISC, 'ChineseTaiwan', 'data')) if not f.lower().endswith('.fnt')]
    # voices and music: identical in both folders, the Chinese one has noice.mp3 too
    plan += [('Dialog\\' + f, os.path.join(DISC, 'English', 'Dialog', f))
             for f in os.listdir(os.path.join(DISC, 'English', 'Dialog'))]
    plan.append(('Dialog\\noice.mp3', os.path.join(DISC, 'ChineseTaiwan', 'DIALOG', 'noice.mp3')))
    # movies: the game plays them from its data folder; the same for both languages
    plan += [('DATA\\' + f, os.path.join(DISC, 'Video', 'English', f))
             for f in os.listdir(os.path.join(DISC, 'Video', 'English')) if f.lower().endswith('.avi')]
    plan.append(('readme.txt', os.path.join(DISC, 'Readme.txt')))
    plan.append(('History\\HISTORICAL BACKGROUND.pdf', os.path.join(DISC, 'History', 'HISTORICAL BACKGROUND.pdf')))

    for rel, src in plan:
        dst = os.path.join(out, rel)
        if rel.lower() in GAME_STATE and os.path.isfile(dst):
            continue
        copy(src, dst, stats)

    # the folder must play on its own: every file of ours, the Indeo 5 codec included, or no build
    missing = [src for src, _ in OURS if not os.path.isfile(src)]
    if missing:
        sys.exit('missing, the folder would not be complete: ' + ', '.join(missing))
    for src, name in OURS:
        dst = os.path.join(out, name)
        if name.endswith('.ini') and os.path.isfile(dst):
            continue
        os.makedirs(os.path.dirname(dst), exist_ok=True)
        shutil.copy2(src, dst)
    print(f'{out}: {stats["copied"]} files copied, {stats["same"]} unchanged')


if __name__ == '__main__':
    main()
