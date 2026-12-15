#!/usr/bin/env python3
"""Run the imported-pose overlap check in a headless EGL context on a connected Android device."""
import argparse
import json
from pathlib import Path
import subprocess
import time
import uuid

ROOT = Path(__file__).resolve().parents[1]


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument("--adb", default="adb")
    p.add_argument("--ndk", required=True, type=Path)
    p.add_argument("--assets", required=True, type=Path)
    p.add_argument("--work", required=True, type=Path)
    p.add_argument("--images", default="0,2,3,747,893", help="comma-separated imported image IDs")
    p.add_argument("--binary", type=Path, help="use a previously built test binary for the selected device")
    p.add_argument("--report", type=Path)
    args = p.parse_args()
    args.work.mkdir(parents=True, exist_ok=True)

    def adb(*argv):
        return subprocess.check_output([args.adb, *map(str,argv)], text=True).strip()

    abi = adb("shell", "getprop ro.product.cpu.abi")
    api = int(adb("shell", "getprop ro.build.version.sdk"))
    triple = {"x86_64":"x86_64-linux-android", "arm64-v8a":"aarch64-linux-android",
              "armeabi-v7a":"armv7a-linux-androideabi", "x86":"i686-linux-android"}[abi]
    binary = args.binary or args.work / ("lighting-"+abi)
    if not args.binary:
        compiler = next((args.ndk/"toolchains/llvm/prebuilt").glob("*/bin/"+triple+"24-clang++"))
        subprocess.run([compiler, "-std=c++17", "-O2", "-static-libstdc++",
                        ROOT/"tests/native_compositing203.cpp", ROOT/"native/gpu_renderer.cpp",
                        "-lEGL", "-lGLESv3", "-llog", "-landroid", "-o", binary], check=True)
    images = sorted(set(int(i) for i in args.images.split(",")))
    remote = "/data/local/tmp/stardroid-lighting-"+uuid.uuid4().hex
    adb("shell", f"mkdir -p {remote}/pack")
    try:
        adb("push", binary.resolve(), remote+"/check")
        for i in images:
            name = f"main_{i:03}.anim"
            adb("push", (args.assets/name).resolve(), f"{remote}/pack/{name}")
        adb("shell", f"cd {remote} && chmod 700 check && (nice -n 10 ./check ./pack >log 2>&1; echo $? >done) </dev/null >/dev/null 2>&1 &")
        stop = time.monotonic()+600
        while not adb("shell", f"if [ -f {remote}/done ]; then cat {remote}/done; fi"):
            if time.monotonic()>stop:
                raise TimeoutError("Android EGL render did not finish within 10 minutes")
            time.sleep(3)
        log = adb("shell", f"cat {remote}/log")
        (args.work/"android.log").write_text(log+"\n")
        if adb("shell", f"cat {remote}/done") != "0":
            raise RuntimeError(log[-2500:])
        result = next(json.loads(x.removeprefix("RESULT ")) for x in log.splitlines() if x.startswith("RESULT "))
        assert result["passed"]
        report = dict(api=api, abi=abi, images=images,
                      renderer=next(x.removeprefix("RENDERER ") for x in log.splitlines() if x.startswith("RENDERER ")),
                      results=result)
        if args.report:
            args.report.write_text(json.dumps(report,indent=2)+"\n")
        print(json.dumps(report))
    finally:
        adb("shell", f"rm -rf {remote}")


if __name__ == "__main__":
    main()
