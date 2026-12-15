#!/usr/bin/env python3
"""Generate a tiny HD menu and installed-language fixture for a disposable device.

Write the pack into the existing test installation's files/hd2-unit-sprites.
Set the current pointer to either classic or hd2, then a newline, pack-probe206,
a newline and remastered (without a trailing newline). The same installation
therefore exercises both presentations. The pack has no battlefield sprites.
"""
import argparse
import json
from pathlib import Path
import subprocess

from run_title200 import dds


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("directory", type=Path, help="new pack-probe206 directory")
    args = parser.parse_args()
    pack = args.directory
    pack.mkdir(parents=True, exist_ok=False)

    def write(path, data):
        target = pack / path
        target.parent.mkdir(parents=True, exist_ok=True)
        target.write_bytes(data)

    write("stardroid-import-revision.txt", b"StarDroid asset import 1\n2\ngraphics\n")
    write("hd2/glue/title/title.dds", dds("13925e"))
    write("hd2/glue/palmm/backgnd.dds", dds("3a2865"))
    locale = "locales/enus/assets/rez/"
    write(locale + "stat_txt.json", json.dumps([
        {"Key": "FIRST_UNIT_STRING", "Value": "Probe unit"}
    ]).encode("utf-8"))
    write(locale + "rc3.json", json.dumps([
        {"Key": "fixture_menu_key", "Value": "Probe menu text"}
    ]).encode("utf-8"))
    write("locale-info149.json", json.dumps({
        "schema": 149, "preferredText": "en", "preferredAudio": "en"
    }).encode("utf-8"))

    movie = pack / "hd2/glue/mainmenu/single.webm"
    movie.parent.mkdir(parents=True)
    subprocess.run(["ffmpeg", "-hide_banner", "-loglevel", "error",
                    "-f", "lavfi", "-i", "color=c=blue:s=16x16:r=10:d=0.5",
                    "-codec:v", "libvpx-vp9", "-threads", "1", "-an", str(movie)],
                   check=True)


if __name__ == "__main__":
    main()
