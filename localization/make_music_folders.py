# PSO2-Nova (2026-12-12): Your Music's quest folders, Music/Quests/<number> <English title>, from your copy's quest lists.
# usage: make_music_folders.py <folder of extracted *quest_registry*.csv> <localization/text/messages.json> <Music folder>
# The game makes a bare <number> folder by itself for a quest it meets without one; this names them all ahead.
# Existing folders are kept (one already starting with the number counts). Numbers are six digits, 010010 not 10010,
# so the story's quests sort together ahead of the Danger quests' (the game reads the number, leading zeros or not).
import csv, glob, json, os, re, sys

regs, msgs_path, music = sys.argv[1:4]
msgs = json.load(open(msgs_path, encoding="utf-8"))
quests = {}
for p in sorted(glob.glob(os.path.join(regs, "*quest_registry*.csv"))):
    rows = list(csv.reader(open(p, "rb").read().decode("utf-8", "replace").splitlines()))
    head = next((i for i, r in enumerate(rows) if r and r[0] == "quest"), None)
    if head is None or os.path.basename(p).split(".")[0] not in ("region01", "region02", "region03", "region05", "region06", "region08", "Patch"):
        continue
    for r in rows[head + 1:]:
        if not r or not r[0].strip().isdigit() or len(r) <= 13: continue
        title = (msgs.get(r[13].strip()) or [""])[0] if r[13].strip() else ""
        if title: quests.setdefault(int(r[0]), title)
qdir = os.path.join(music, "Quests"); os.makedirs(qdir, exist_ok=True)
have = os.listdir(qdir); made = 0
for q, title in sorted(quests.items()):
    if any(re.match(rf"0*{q}(\D|$)", h) for h in have): continue
    safe = re.sub(r'[<>:"/\\|?*\x00-\x1f]', "", title).strip().rstrip(".")
    os.makedirs(os.path.join(qdir, f"{q:06d} {safe}" if safe else f"{q:06d}")); made += 1
print(f"{len(quests)} quests, {made} folders made in {qdir}")
