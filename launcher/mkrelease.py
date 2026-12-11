#!/usr/bin/env python3
"""Pack a release zip for a game profile with "runner": "python" (release.sh calls this):

    <Program>-<tag>-Windows-x64.zip
      python/                 the official Windows embeddable Python (signed by the Python Software Foundation)
      ps2launcher.py          the launcher, run with python/pythonw.exe (no console window)
      game.json               the game profile
      release_tag.txt         the project version the setup step installs
      recomplauncher.json     RecompLauncher installs from it (start/prepare run python/pythonw.exe)
      THIRD_PARTY_NOTICES.txt Python's licence

No unsigned program is in the release: the PyInstaller program it replaces drew generic virus-scanner detections.

usage: python -I launcher/mkrelease.py <tag> <out folder> (--python-zip ZIP | --python-dir DIR)
  --python-zip: the embeddable zip from python.org; its SHA-256 must be the one ps2launcher.py pins (PY_SHA256).
  --python-dir: that zip already unpacked by the launcher (tools/python, with its version mark naming PY_NAME).
"""
import hashlib
import json
import os
import sys
import zipfile

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import ps2launcher as L      # noqa: E402  (the pinned Python and the profile)
import mkmanifest            # noqa: E402

NEED = ("python.exe", "pythonw.exe", "python312.dll", "python312.zip", "python312._pth", "LICENSE.txt")


def python_files(args):
    """[(name, bytes)] of the embeddable Python, checked."""
    if args[0] == "--python-zip":
        data = open(args[1], "rb").read()
        if hashlib.sha256(data).hexdigest() != L.PY_SHA256:
            sys.exit("%s is not the pinned %s (SHA-256 differs)" % (args[1], L.PY_NAME))
        with zipfile.ZipFile(args[1]) as z:
            files = [(i.filename, z.read(i)) for i in z.infolist() if not i.is_dir()]
    elif args[0] == "--python-dir":
        d = args[1]
        try:
            mark = open(os.path.join(d, L.TOOL_MARK), encoding="utf-8").read().strip()
        except OSError:
            mark = ""
        if mark != L.PY_NAME:
            sys.exit("%s has no version mark naming %s (unpack it with the launcher, or use --python-zip)" % (d, L.PY_NAME))
        files = [(n, open(os.path.join(d, n), "rb").read()) for n in sorted(os.listdir(d))
                 if n != L.TOOL_MARK and os.path.isfile(os.path.join(d, n))]
    else:
        sys.exit(__doc__)
    names = set(n for n, _b in files)
    miss = [n for n in NEED if n not in names]
    if miss:
        sys.exit("the embeddable Python lacks %s" % ", ".join(miss))
    return files


def main(argv):
    if len(argv) < 4:
        sys.exit(__doc__)
    tag, out = argv[0], argv[1]
    g = L.GAME
    if g.get("runner") != "python":
        sys.exit("game.json has no \"runner\": \"python\": use build_exe.sh for a PyInstaller program")
    if not (tag.startswith("v") and L.version_tuple(tag)):
        sys.exit("the version must look like v1.2.3, not %s" % tag)
    manifest = os.path.join(HERE, "..", "recomplauncher.json")
    with open(manifest, encoding="utf-8") as f:
        shipped = f.read()
    if shipped != mkmanifest.text_of(mkmanifest.build(g)):
        sys.exit("recomplauncher.json is out of date: run python -I launcher/mkmanifest.py")
    m = json.loads(shipped)
    if m["start"]["program"] != ["python/pythonw.exe"]:
        sys.exit("recomplauncher.json does not start python/pythonw.exe")
    files = python_files(argv[2:4])
    lic = dict(files)["LICENSE.txt"].decode("utf-8", "replace").strip()
    notices = ("This release contains the Windows embeddable Python %s (in python/), unchanged from python.org.\r\n"
               % L.PY_NAME.split("-")[1] + "\r\n" + "=" * 78 + "\r\nPython\r\n" + "=" * 78 + "\r\n\r\n"
               + lic.replace("\r\n", "\n").replace("\n", "\r\n") + "\r\n")
    os.makedirs(out, exist_ok=True)
    zpath = os.path.join(out, "%s-%s-Windows-x64.zip" % (g["program"].replace(" ", "").replace(":", ""), tag))
    with zipfile.ZipFile(zpath + ".tmp", "w", zipfile.ZIP_DEFLATED) as z:
        for n, b in files:
            z.writestr("python/" + n, b)
        for n in ("ps2launcher.py", "game.json"):
            z.write(os.path.join(HERE, n), n)
        z.writestr("release_tag.txt", tag + "\n")
        z.writestr("recomplauncher.json", shipped)
        z.writestr("THIRD_PARTY_NOTICES.txt", notices)
    os.replace(zpath + ".tmp", zpath)
    print("packed %s (%d bytes)" % (zpath, os.path.getsize(zpath)))


if __name__ == "__main__":
    main(sys.argv[1:])
