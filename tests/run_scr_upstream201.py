#!/usr/bin/env python3
"""Test the production four-seat PC room against an independent SC4J-SCR LAN host and simulator.

The upstream classpath must contain compiled SC4J-SCR (e7bbdc79) and SC4J (6d9e0e9e)
modules, dependencies, and module resources. Use either a regular Remastered data installation
or a compatible stock-data loader on that classpath. Supply an original map and the three
Classic engine MPQs locally. No game assets are included.
"""
import argparse
from contextlib import ExitStack
import hashlib
import os
import shlex
import subprocess
import time
from pathlib import Path

PROJECT = Path(__file__).resolve().parents[1]
DRIVERS = PROJECT / 'tests/pc-lan201'
SCENARIO = 'de392bcb13f7f88893b9b67931bae4464cdf6b488509e85f2ff084012e443f0c'


def build(args):
    host = args.work / 'upstream-classes'
    guest = args.work / 'guest-classes'
    host.mkdir(exist_ok=True)
    guest.mkdir(exist_ok=True)
    javac = args.java_home / 'bin/javac'
    subprocess.run([javac, '-cp', args.upstream_classpath, '-d', host,
                    DRIVERS / 'UpstreamRoomHost201.java'], check=True)
    subprocess.run([javac, '-sourcepath', PROJECT / 'app/src/main/java', '-d', guest,
                    DRIVERS / 'DiscoverRoom201.java', DRIVERS / 'UpstreamRoomGuest201.java'], check=True)
    if args.native_guest is None:
        compiler = shlex.split(os.environ.get('CXX', 'c++'))
        flags = ['-std=c++17', '-O0', '-pthread', '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE',
                 '-DOPENBW_NO_SDL_MIXER', '-Inative-engine', '-Inative-engine/ui', '-Inative-engine/web']
        smacker = args.work / 'smacker.o'
        backend = args.work / 'backend.o'
        subprocess.run([*shlex.split(os.environ.get('CC', 'cc')), '-O1', '-c',
                        'vendor/libsmacker/smacker.c', '-o', smacker], cwd=PROJECT, check=True)
        subprocess.run([*compiler, *flags, '-c', 'native/generated/wasm_backend.cpp', '-o', backend],
                       cwd=PROJECT, check=True)
        args.native_guest = args.work / 'native-guest'
        subprocess.run([*compiler, *flags, DRIVERS / 'native_guest.cpp', backend, smacker,
                        '-o', args.native_guest], cwd=PROJECT, check=True)
    return host, guest


def run_case(args, classes, port, mode, rate, layout, map_source, frames, three=False):
    host_classes, guest_classes = classes
    java = args.java_home / 'bin/java'
    tag = '-'.join((mode, rate, layout, map_source, str(frames))) + ('-three' if three else '')
    sidecar = args.work / (tag + '.dns')
    sidecar.unlink(missing_ok=True)
    host_cmd = [java, '-Xmx1g', *args.upstream_property, '-cp',
                str(host_classes) + os.pathsep + args.upstream_classpath, 'UpstreamRoomHost201',
                args.map, args.upstream_data, str(port), mode, str(frames),
                str(layout == 'swap').lower(), rate, sidecar]
    if three:
        host_cmd.extend(['-', 'three-peers'])
    guest_cmd = [java, '-Xmx256m', '-cp', guest_classes, 'org.openbw.androidtest.UpstreamRoomGuest201',
                 args.native_guest, args.core, args.map, str(port), str(frames-1), map_source, sidecar]
    with ExitStack() as stack:
        def launch(command, role):
            log = stack.enter_context((args.work / (tag + '-' + role + '.log')).open('w'))
            process = subprocess.Popen(command, stdout=log, stderr=subprocess.STDOUT)
            def stop():
                if process.poll() is None:
                    process.terminate()
                process.wait(timeout=5)
            stack.callback(stop)
            return process

        host = launch(host_cmd, 'host')
        until = time.monotonic() + 16
        while not sidecar.exists() and host.poll() is None and time.monotonic() < until:
            time.sleep(0.05)
        if not sidecar.exists():
            raise RuntimeError(f'{tag}: upstream host did not publish a room')
        guests = [launch(guest_cmd, 'guest')]
        if three:
            time.sleep(0.35)
            guests.append(launch(guest_cmd, 'guest2'))
        for guest in guests:
            if guest.wait(timeout=115):
                raise RuntimeError(f'{tag}: check the Android guest transcripts')
        if host.wait(timeout=7):
            raise RuntimeError(f'{tag}: check the independent desktop host transcript')
    print('PASS', tag, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for name in ('work', 'java-home', 'core', 'map', 'upstream-data'):
        parser.add_argument('--' + name, type=lambda value: Path(value).resolve(), required=True)
    parser.add_argument('--upstream-classpath', required=True)
    parser.add_argument('--upstream-property', action='append', default=[],
                        help='Additional JVM property, e.g. --upstream-property=-Doracle.officialInputs=/data')
    parser.add_argument('--native-guest', type=lambda value: Path(value).resolve())
    parser.add_argument('--first-port', type=int, default=37151)
    parser.add_argument('--frames', type=int, default=80)
    parser.add_argument('--long-frames', type=int, default=1000,
                        help='Long default Melee game with gathering and worker training. Set zero to skip.')
    parser.add_argument('--three-peers', action='store_true', help='Also run two independent guest processes against one host.')
    args = parser.parse_args()
    if (not 55 <= args.frames <= 400 or (args.long_frames != 0 and not 420 <= args.long_frames <= 1200)
        or not 1024 <= args.first_port <= 65531):
        parser.error('Use 55–400 short frames, 420–1200 long frames (or zero), and a free nonprivileged port.')
    if hashlib.sha256(args.map.read_bytes()).hexdigest() != SCENARIO:
        parser.error('Supply the original 77,080-byte Opposing City States map.')
    args.work.mkdir(parents=True, exist_ok=True)
    classes = build(args)
    cases = [('melee', 'default', 'plain', 'download'), ('ffa', '12', 'swap', 'installed'),
             ('tvb', '24', 'plain', 'installed')]
    for offset, case in enumerate(cases):
        run_case(args, classes, args.first_port + offset, *case, args.frames)
    if args.three_peers:
        run_case(args, classes, args.first_port+4, 'melee', '24', 'plain', 'installed', args.frames, three=True)
    if args.long_frames:
        run_case(args, classes, args.first_port + len(cases), *cases[0], args.long_frames)


if __name__ == '__main__':
    main()
