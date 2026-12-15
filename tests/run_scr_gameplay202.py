#!/usr/bin/env python3
"""Run a production StarDroid guest against an independent SC4J-SCR desktop host.

Supply the pinned upstream revision and owned game data described by run_scr_upstream201.py.
This test covers live pause and chat, provider turns while the world is paused, normal actions,
and both lobby and in-game departures. It tests pure IPv4 loopback between separate processes.
"""
import argparse
from contextlib import ExitStack
import os
from pathlib import Path
import subprocess
import time
from run_scr_upstream201 import PROJECT, build, SCENARIO
import hashlib

CASES = ('play', 'host-leave-lobby','guest-leave-lobby','host-leave-game','guest-leave-game','three-survive','original-host-exits','race-countdown','slow-start')


def run_case(args, host_classes, guest_classes, port, case):
    java = args.java_home/'bin/java'
    frames = args.frames if case=='play' else 235 if case in ('three-survive','original-host-exits') else 90 if case=='slow-start' else 350
    marker=args.work/(case+'.dns')
    marker.unlink(missing_ok=True)
    host_args=[java,'-Xmx850m',*args.upstream_property,'-cp',str(host_classes)+os.pathsep+args.upstream_classpath,
               'GameplayHost202',case,args.map,args.upstream_data,str(port),'melee',str(frames),'false','default',marker,'no-order-check']
    if case in ('three-survive','original-host-exits'):
        host_args.append('three-peers')
    with ExitStack() as stack:
        def launch(command,role):
            log=stack.enter_context((args.work/(case+'-'+role+'.log')).open('w'))
            proc=subprocess.Popen(command,stdout=log,stderr=subprocess.STDOUT)
            def stop():
                if proc.poll() is None:
                    proc.terminate()
                proc.wait(timeout=5)
            stack.callback(stop)
            return proc
        host=launch(host_args,'host')
        until=time.monotonic()+20
        while host.poll() is None and not marker.is_file() and time.monotonic()<until:
            time.sleep(.05)
        if not marker.is_file():
            raise RuntimeError(case+': missing independent desktop advertisement')
        def wait_for_first_guest():
            # Targeted chat is sent to provider 1. Process start order alone
            # does not establish provider order on busy machines.
            log = args.work / (case + '-guest1.log')
            limit = time.monotonic() + 20
            while time.monotonic() < limit and guests[0].poll() is None:
                if b'STATUS Waiting for PC host' in log.read_bytes():
                    return
                time.sleep(.05)
            raise RuntimeError(case + ' first guest did not enter the lobby')
        guests=[]
        for idx,role in enumerate([case,'three-leaver'] if case=='three-survive' else [case]):
            if idx:
                wait_for_first_guest()
            params=[java,'-Xmx220m','-cp',guest_classes,'org.openbw.androidtest.GameplayGuest202',role,args.native_guest,
                    args.core,args.map,str(port),str(frames-1),'installed',marker]
            guests.append(launch(params,'guest'+str(idx+1)))
        if case=='original-host-exits':
            # The second surviving player runs a separate independent simulation.
            wait_for_first_guest()
            guests.append(launch([java,'-Xmx750m',*args.upstream_property,'-cp',
                          str(host_classes)+os.pathsep+args.upstream_classpath,'IndependentSurvivor202',
                          args.map,args.upstream_data,str(port),marker,str(frames)],'desktop-survivor'))
        end=time.monotonic()+max(frames*.06+47,70 if case=='slow-start' else 50)
        all_jobs=[*guests,host]
        while time.monotonic()<end:
            if any(proc.poll() not in [0,None] for proc in all_jobs):
                raise RuntimeError(case+': at least one peer failed, see its transcript')
            if all(proc.poll()==0 for proc in all_jobs):
                print('PASS',case,flush=True);return
            time.sleep(.1)
        raise TimeoutError(case+': desktop or guest did not finish')


def main():
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('work','java-home','upstream-data','map','core'):
        p.add_argument('--'+name,type=lambda v:Path(v).resolve(),required=True)
    p.add_argument('--upstream-classpath',required=True)
    p.add_argument('--upstream-property',action='append',default=[])
    p.add_argument('--native-guest',type=lambda v:Path(v).resolve())
    p.add_argument('--first-port',type=int,default=37221)
    p.add_argument('--frames',type=int,default=1700)
    p.add_argument('--cases',nargs='+',choices=CASES,default=CASES)
    args=p.parse_args()
    if hashlib.sha256(args.map.read_bytes()).hexdigest()!=SCENARIO:
        p.error('The original four-seat Opposing City States map is required.')
    if not 1100<=args.frames<=3000 or not 1024<=args.first_port<=65536-len(CASES):
        p.error('Use 1,100–3,000 gameplay frames and an available unprivileged port.')
    args.work.mkdir(parents=True,exist_ok=True)
    host,guest=build(args)
    javac=args.java_home/'bin/javac'
    subprocess.run([javac,'-cp',str(host)+os.pathsep+args.upstream_classpath,'-d',host,
                    PROJECT/'tests/pc-lan202/GameplayHost202.java',PROJECT/'tests/pc-lan202/IndependentSurvivor202.java'],check=True)
    subprocess.run([javac,'-cp',guest,'-d',guest,PROJECT/'tests/pc-lan202/GameplayGuest202.java'],check=True)
    for case in args.cases:
        run_case(args,host,guest,args.first_port+CASES.index(case),case)


if __name__=='__main__':
    main()
