#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-or-later
"""mkassets - the APK's assets for X7 Android.

    python3 tools/android/mkassets.py OUT_DIR

Writes, under OUT_DIR (Gradle adds it to the APK's assets):

  x7/frontend/models/... the packed models (tools/frontend/mkmodels.py)
  x7/frontend/sfx/*.wav  the UI sounds
                         (x7/ is /usr/share/x7game: the console's layout,
                         the paths the frontend's sources name)
  x7/licenses/*          the licences the Settings' third-party page reads
  x7/systems.txt         the systems (tools/android/systems.txt)
  x7/emulators.txt       the emulators' launch recipes
  x7/frontend/bios.tsv   the BIOS Checklist's table
  x7/index.txt           a stamp (a hash of all of it), then every file
                         above, one a line: the app extracts them once per
                         stamp (plat.c)
  x7f/*.x7f              the CJK, Arabic and Thai glyph tables: stored
                         uncompressed, mapped from the APK, never extracted

Stdlib only; the output is deterministic.
"""
import hashlib
import os
import shutil
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
SRC = os.path.join(ROOT, "app", "src", "main", "cpp", "x7")
LICENSES = ["OFL-Roboto.txt", "OFL-NotoSansSC.txt", "OFL-NotoSansJP.txt",
            "OFL-NotoSansArabic.txt", "OFL-NotoSansThai.txt",
            "LICENSE.stb_image"]


def main(out):
    x7 = os.path.join(out, "x7")
    x7f = os.path.join(out, "x7f")
    for d in (x7, x7f):
        if os.path.isdir(d):
            shutil.rmtree(d)
        os.makedirs(d)
    # the models, as the console's build packs them
    subprocess.check_call([sys.executable, "-B",
                           os.path.join(ROOT, "tools", "frontend", "mkmodels.py"),
                           os.path.join(ROOT, "assets", "models"),
                           os.path.join(x7, "frontend", "models")],
                          stdout=subprocess.DEVNULL)
    sfx = os.path.join(x7, "frontend", "sfx")
    os.makedirs(sfx)
    for f in sorted(os.listdir(os.path.join(ROOT, "assets", "sfx"))):
        if f.endswith(".wav"):
            shutil.copy(os.path.join(ROOT, "assets", "sfx", f), sfx)
    lic = os.path.join(x7, "licenses")
    os.makedirs(lic)
    for f in LICENSES:
        shutil.copy(os.path.join(SRC, f), lic)
    shutil.copy(os.path.join(ROOT, "LICENSE"), os.path.join(lic, "GPL-3.0.txt"))
    # the systems and the emulators' launch recipes (android/emu_android.c)
    for f in ("systems.txt", "emulators.txt"):
        shutil.copy(os.path.join(ROOT, "tools", "android", f), os.path.join(x7, f))
    shutil.copy(os.path.join(ROOT, "tools", "android", "bios.tsv"),
                os.path.join(x7, "frontend", "bios.tsv"))
    fonts = os.path.join(ROOT, "assets", "i18n", "fonts")
    for f in sorted(os.listdir(fonts)):
        if f.endswith(".x7f"):
            shutil.copy(os.path.join(fonts, f), x7f)

    files = []
    for base, dirs, names in os.walk(x7):
        dirs.sort()
        for n in sorted(names):
            rel = os.path.relpath(os.path.join(base, n), x7).replace(os.sep, "/")
            files.append(rel)
    files.sort()
    h = hashlib.sha256()
    for rel in files:
        h.update(rel.encode())
        with open(os.path.join(x7, rel), "rb") as fp:
            h.update(hashlib.sha256(fp.read()).digest())
    with open(os.path.join(x7, "index.txt"), "w", newline="\n") as fp:
        fp.write(h.hexdigest()[:16] + "\n")
        for rel in files:
            fp.write(rel + "\n")
    print("mkassets: %d files, stamp %s" % (len(files), h.hexdigest()[:16]))


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
