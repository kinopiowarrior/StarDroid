"""Generate original alpha clips and compare the production VP8/VP9 decoder with FFmpeg."""
from pathlib import Path
import json
import os
import subprocess

def execute(root, out, cxx):
    def command(cmd):
        return subprocess.run(list(map(str,cmd)), check=True, capture_output=True)
    headers = root/'build-native/libvpx-source'
    if not (headers/'vpx/vpx_decoder.h').exists(): headers = Path('/usr/include')
    if not (headers/'vpx/vpx_decoder.h').exists():
        raise ValueError('Install libvpx-dev or prepare build-native/libvpx-source')
    import ctypes.util
    lib=ctypes.util.find_library('vpx')
    if not lib: raise ValueError('Host libvpx is required')
    binary=out/'decode'
    for source,executable in [(root/'tests/native_hd2_webm.cpp',binary),(root/'tests/presentation198/video.cpp',out/'packet-index')]:
        command([*cxx,'-std=c++17','-I'+str(headers),source,'-l:'+lib,'-o',executable])
    raw=out/'frames.yuva'
    with raw.open('wb') as f:
        for n in range(4):
            f.write(bytes([64+n*24])*256+bytes([128])*128)
            f.write(bytes((x//4*59+n*13+y//4*3)%256 for y in range(16) for x in range(16)))
    results=[]
    for codec in ['libvpx','libvpx-vp9']:
        clip=out/(codec+'.webm'); oracle=out/(codec+'.bgra'); captured=out/(codec+'.pixels')
        command(['ffmpeg','-v','error','-threads','1','-y','-f','rawvideo','-pix_fmt','yuva420p','-s','16x16','-r','10','-i',raw,
                 '-vf',"settb=1/1000,setpts='if(eq(N,0),0,if(eq(N,1),73,if(eq(N,2),315,401)))'",'-enc_time_base','1:1000','-fps_mode','vfr','-c:v',codec,'-threads','1','-auto-alt-ref','0','-b:v','1M','-crf','4',clip])
        info=json.loads(command(['ffprobe','-v','error','-select_streams','v:0','-show_entries','packet=pts_time','-of','json',clip]).stdout)
        pts=[round(float(p['pts_time'])*1000) for p in info['packets']]
        assert pts==[0,73,315,401],pts
        metadata=[int(v) for v in command([out/'packet-index',clip]).stdout.split()]
        assert metadata[4:]==pts,('JNI scheduler packet index',metadata,pts)
        command(['ffmpeg','-v','error','-threads','1','-y','-c:v',codec,'-i',clip,'-fps_mode','passthrough','-pix_fmt','bgra','-f','rawvideo',oracle])
        times=[0,72,73,314,315,401,400,1,9999,73]
        command([binary,clip,captured,*times])
        data=oracle.read_bytes();tested=captured.read_bytes();size=16*16*4
        assert len(data)==4*size and len(tested)==len(times)*size
        maximum=[0,0]
        for i,t in enumerate(times):
            frame=sum(p<=t for p in pts)-1
            for j in range(size):
                c=int(j%4==3)
                maximum[c]=max(maximum[c],abs(tested[i*size+j]-data[frame*size+j]))
        assert len(set(data[3::4]))>=8 and maximum[0]<=3 and maximum[1]==0,(codec,maximum)
        results.append(dict(codec=codec,packetTimesMs=pts,forwardAndBackwardSeeks=len(times),maximumRgbDifference=maximum[0],maximumAlphaDifference=maximum[1]))
    return results
