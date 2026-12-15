#!/usr/bin/env python3
"""Build an isolated diagnostic copy; run original maps without modifying them.

Requires a C/C++ compiler and caller-provided retail game data. No uploaded
Windows executable is run. The instrumented executable is diagnostic only.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import subprocess

MAPS = ('God Tower Defense.scx', '갓타워디펜스5V0.10.scx',
        'gbgt7z7p-Personal Wall Defense VT5.scx')


def replace_once(text, old, new):
    if text.count(old) != 1:
        raise ValueError('Instrumentation anchor changed: ' + old[:60])
    return text.replace(old, new, 1)


def instrument(path):
    text = path.read_text()
    text = replace_once(text, '[[noreturn]] void eud95_fault', '''struct trace98rec {
    uint32_t address=0,cp=0,flags=0; int passed=-1;
    uint32_t read=0,value=0,amount=0,mask=0,comparison=0;
};
mutable std::array<trace98rec,8192> trace98ring{};
mutable uint64_t trace98count=0;
[[noreturn]] void eud95_fault''')
    text = replace_once(text, 'char text[240];snprintf(text,sizeof text,', '''fprintf(stderr,"TRACE98 total %llu\\n",(unsigned long long)trace98count);
    for(uint64_t i=trace98count>8192?trace98count-8192:0;i<trace98count;++i){
        auto& r=trace98ring[i%8192];
        fprintf(stderr,"TRACE98 %llu %08x cp %08x flags %08x pass %d read %08x value %08x amount %08x mask %08x cmp %u\\n",(unsigned long long)i,r.address,r.cp,r.flags,r.passed,r.read,r.value,r.amount,r.mask,r.comparison);
    }
    char text[240];snprintf(text,sizeof text,''')
    text = replace_once(text, 'uint32_t flags=eud95_read_bytes(address+2376,4);', '''uint32_t flags=eud95_read_bytes(address+2376,4);
        auto& trace98=trace98ring[trace98count++%8192];trace98={address,e.cp,flags,-1};''')
    text = replace_once(text, 'if(okay){\n                ++e.executed;', '''trace98.passed=okay?1:0;
            if(okay){
                ++e.executed;''')
    text = replace_once(text, 'uint32_t value=eud95_read(eud95_address(c.group,c.unit_id,owner));', '''auto& tr=trace98ring[(trace98count-1)%8192];
    tr.read=eud95_address(c.group,c.unit_id,owner);tr.amount=c.count_n;
    tr.mask=c.unk==0x4353?uint32_t(c.location):0xffffffffu;tr.comparison=c.num_n;
    uint32_t value=eud95_read(tr.read);tr.value=value;''')
    text = replace_once(text, 'running_trigger rt{};rt.flags=', '''if(a.type==9){auto text=eud96_live_text96(a.string_index);
                            fprintf(stderr,"DISPLAY98 at %08x cp %08x index %u hex ",address,e.cp,a.string_index);
                            for(unsigned char c:text)fprintf(stderr,"%02x",c);fprintf(stderr,"\\n");}
                        running_trigger rt{};rt.flags=''')
    text = replace_once(text, 'void eud95_write(uint32_t address,uint32_t value,uint32_t mask=0xffffffffu) {', '''void eud95_write(uint32_t address,uint32_t value,uint32_t mask=0xffffffffu) {
    if((address>=0x19d861d8u&&address<0x19d861ecu)||
       (address>=0x19ac8d54u&&address<0x19ac8d68u)||
       (address>=0x19421608u&&address<0x1942161cu))
        fprintf(stderr,"WATCH98 %08x value %08x mask %08x from %08x\\n",address,value,mask,st.eud95.current);''')
    path.write_text(text)


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--project', type=Path, default=Path(__file__).resolve().parents[1])
    parser.add_argument('--maps', type=Path, required=True)
    parser.add_argument('--data', type=Path, required=True)
    parser.add_argument('--work', type=Path, required=True)
    args = parser.parse_args()
    project, work = args.project.resolve(), args.work.resolve()
    if work == project or project in work.parents:
        raise ValueError('Diagnostic copy must be outside the production project')
    work.mkdir(parents=True, exist_ok=True)
    source = work / 'source'
    if source.exists():
        raise ValueError('Use a fresh --work directory to preserve trace provenance')
    source.mkdir()
    inputs = {}
    for directory in ('native-engine', 'native', 'tests', 'vendor'):
        shutil.copytree(project / directory, source / directory)
        for path in sorted((source / directory).rglob('*')):
            if path.is_file():
                inputs[str(path.relative_to(source))] = sha(path)
    instrument(source / 'native-engine/web/eud_runtime95.h')
    with (work / 'build.log').open('w') as log:
        subprocess.run(['gcc', '-O1', '-c', str(source / 'vendor/libsmacker/smacker.c'),
                        '-o', str(work / 'smacker.o')], stdout=log, stderr=subprocess.STDOUT, check=True)
        command = ['g++', '-std=c++17', '-O1', '-g1', '-rdynamic', '-pthread',
                   '-DOPENBW_ENABLE_UI', '-DOPENBW_NO_SDL_IMAGE', '-DOPENBW_NO_SDL_MIXER',
                   *[f'-I{source}/native-engine/{d}' for d in ('', 'ui', 'web')],
                   str(source / 'tests/native_eud_maps98.cpp'),
                   str(source / 'native/generated/wasm_backend.cpp'), str(work / 'smacker.o'),
                   '-o', str(work / 'trace98')]
        subprocess.run(command, stdout=log, stderr=subprocess.STDOUT, check=True)
    results = []
    for index, filename in enumerate(MAPS):
        path = args.maps.resolve() / filename
        prefix = work / f'map{index}'
        env = dict(os.environ, STARDROID_EUD_DUMP96=str(prefix))
        logfile = work / f'map{index}.trace.log'
        with logfile.open('w') as log:
            run = subprocess.run([str(work / 'trace98'), str(args.data.resolve()), str(path),
                                  'probe', '2'], env=env, stdout=log, stderr=subprocess.STDOUT, timeout=300)
        results.append(dict(filename=filename, mapSha256=sha(path), exitCode=run.returncode,
                            log=logfile.name, logSha256=sha(logfile)))
        print(json.dumps(results[-1], ensure_ascii=False), flush=True)
    report = dict(diagnosticOnly=True, uploadedExecutableRun=False, sourceInputs=inputs,
                  binarySha256=sha(work / 'trace98'), command=command, maps=results)
    (work / 'trace-build.json').write_text(json.dumps(report, indent=2, ensure_ascii=False) + '\n')


if __name__ == '__main__':
    main()
