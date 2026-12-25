# check_fonts.py <Fonts.zip> : checks every translation in l10n/ against the game's own fonts, and its length.
# The game shows a box for a character its font lacks or has no drawing for; its Japanese, Korean and Chinese fonts only have some characters.
# Fonts.zip is the game's: <game>\Mount\media\ui\Fonts.zip. Exits with 1 and lists the texts when something is wrong.
import glob, os, re, struct, sys, zipfile
sys.dont_write_bytecode = True
ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
sys.path.insert(0, os.path.join(ROOT, 'fh2-mod-platform', 'tools', 'l10n'))
import pofile  # noqa: E402

LATIN = ['Anthem_A', 'Anthem_B', 'Anthem_C', 'Anthem_D']   # the menus use all four, so a character has to be in each
FALLBACK = {'ja': 'DFGHSGothic-W5', 'ko': 'MalgunBdGm', 'zh_Hant': 'DFYuanMedium-B5', 'ru': 'verdana'}   # fontsettings.xml


def glyphs(data):
    """{character: does the font draw it}. A .vfont has 28-byte records in ascending order, the code point first, from
    the space on. A font can list a character and still have only the box for it, with the same record as U+FFFD
    (Anthem's Russian yo): the game shows that box, and doesn't try the fallback font."""
    i = -1
    while True:
        i = data.find(struct.pack('<I', 0x20), i + 1)
        if i < 0:
            sys.exit('a font in Fonts.zip has no list of characters')
        if data[i + 28:i + 32] == struct.pack('<I', 0x21):
            break
    records, last = {}, 0
    while i + 4 <= len(data):
        c = struct.unpack_from('<I', data, i)[0]
        if c <= last or c > 0x10FFFF:
            break
        records[chr(c)] = data[i + 4:i + 28]
        last = c
        i += 28
    box = records.get('\ufffd')
    return {c: c.isspace() or (r != box and any(r[4:])) for c, r in records.items()}


if len(sys.argv) != 2:
    sys.exit('usage: python check_fonts.py <Fonts.zip>')
sys.stdout.reconfigure(encoding='utf-8')
fonts = zipfile.ZipFile(sys.argv[1])
latin = [glyphs(fonts.read(f + '.vfont')) for f in LATIN]
problems = texts = 0
for path in sorted(glob.glob(os.path.join(ROOT, 'l10n', '*.po'))):
    lang = os.path.splitext(os.path.basename(path))[0]
    fallback = glyphs(fonts.read(FALLBACK[lang] + '.vfont')) if lang in FALLBACK else {}
    have = {c for c in set(fallback).union(*latin) if all(f.get(c, fallback.get(c, False)) for f in latin)}
    chars = set()
    with open(path, encoding='utf-8') as f:
        entries = pofile.parse(f.read(), path)
    for e in entries:
        if e.is_header():
            continue
        limit = next((int(m[1]) for m in (re.match(r'max-length:(\d+)', x) for x in e.flags) if m), None)
        for t in e.forms():
            texts += 1
            chars |= set(t)
            missing = ''.join(sorted(c for c in set(t + t.upper()) if c not in have and c != '\n'))   # menus show some in capitals
            if missing:
                print(f'{lang} {e.ctxt}: the font has no [{missing}]: {t}')
            if limit and len(t) > limit:
                print(f'{lang} {e.ctxt}: {len(t)} characters, room for {limit}: {t}')
            problems += bool(missing) + bool(limit and len(t) > limit)
    print(f'{lang}: {len(chars)} different characters, font has {len(have)}')
print(f'{texts} texts, {problems} problems')
sys.exit(problems > 0)
