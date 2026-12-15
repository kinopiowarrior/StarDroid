#!/usr/bin/env python3
"""Cross-compile the pinned codec and audit baseline ARM64 SIMD dispatch.

This verifies build/configuration and instruction safety, not ARM execution,
image parity on ARM, or device performance. Host pixel tests remain separate.
"""
import argparse, hashlib, importlib.util, json, re, subprocess
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def need(value, message):
    if not value:
        raise RuntimeError(message)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--tools', type=Path, required=True)
    parser.add_argument('--output', type=Path, default=ROOT/'build-native/libvpx')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/vpx-abi131.json')
    args = parser.parse_args()
    source_paths = [ROOT/'scripts/build_vpx.py', ROOT/'third_party/libvpx/BUILD.json',
                    ROOT/'vendor/libvpx-1.15.2.tar.gz', Path(__file__).resolve()]
    def binding():
        return {str(p.relative_to(ROOT)): sha(p) for p in source_paths}
    before = binding()
    spec = importlib.util.spec_from_file_location('build_vpx131', ROOT/'scripts/build_vpx.py')
    build = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(build)
    tc = args.tools.resolve()/'android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin'
    results = {}
    for abi in ('host', 'x86_64', 'arm64-v8a'):
        out = args.output.resolve()/abi
        _, library = build.build_vpx(abi, args.tools.resolve(), out)
        receipt = json.loads((out/'build-receipt.json').read_text())
        nm = tc/'llvm-nm'
        symbols = subprocess.check_output([nm, '-g', '--defined-only', library], text=True)
        features = build.audit_configuration(abi, out, symbols)
        flags = receipt['inputs']['flags']
        need(all(re.search(r' T '+name+r'\b', symbols) for name in ('vpx_codec_vp8_dx','vpx_codec_vp9_dx')), 'Missing codec')
        need('--disable-vp8-encoder' in flags and '--disable-vp9-encoder' in flags, 'Unexpected encoder')
        result = {'passed': True, 'librarySha256':sha(library), 'bytes':library.stat().st_size,
                  'configuration':features, 'buildInputs':receipt['inputs']}
        if abi == 'arm64-v8a':
            headers = subprocess.check_output([tc/'llvm-readelf','-h',library], text=True)
            machines = re.findall(r'^\s*Machine:\s*(.+)$', headers, re.M)
            need(machines and set(machines)=={'AArch64'}, 'Unexpected object architecture')
            make = (out/'libs-arm64-android-gcc.mk').read_text()
            architectures = set(re.findall(r'-march=([^\s]+)', make))
            need(architectures == {'armv8-a'}, 'Optional ARM architecture enabled')
            disassembly = subprocess.check_output([tc/'llvm-objdump','-d',library],text=True)
            optional = [line for line in disassembly.splitlines() if re.search(r'\b(sdot|udot|usdot|smmla|ummla|usmmla|z[0-9]+\.[bhsd]|p[0-9]+\.[bhsd])\b',line)]
            reserved = [line for line in disassembly.splitlines() if re.search(r'\b[wx]18\b',line)]
            need(not optional, 'Optional dotprod/i8mm/SVE instructions present')
            need(not reserved, 'Android-reserved x18 register used')
            neon_exports = re.findall(r' [Tt] (\w+_neon)\b', symbols)
            dispatch = '\n'.join((out/name).read_text() for name in ('vp8_rtcd.h','vp9_rtcd.h','vpx_dsp_rtcd.h'))
            neon_dispatch = re.findall(r'^#define (\w+) (\w+_neon)$', dispatch, re.M)
            need(neon_exports and neon_dispatch, 'Neon present but not dispatched')
            exported = set(neon_exports)
            need(all(target in exported for _,target in neon_dispatch), 'Neon dispatch target missing')
            result.update({'objectCount':len(machines),'neonExportCount':len(neon_exports),
                           'neonDirectDispatchCount':len(neon_dispatch), 'march':sorted(architectures),
                           'optionalInstructionCount':len(optional),'reservedX18UseCount':len(reserved),
                           'configuredDispatch':dict(neon_dispatch)})
        else:
            need('--target=generic-gnu' in flags and not features['neon'], 'Generic codec changed')
        results[abi] = result
    need(before == binding(), 'Source changed during codec audit')
    report = {'passed':True,'sourceSha256':before,'architectures':results,
              'scope':'Pinned VP8/VP9 source cross-compiles for both Android ABIs. ARM64 uses only baseline ARMv8.0 Neon, with direct codec dispatch and no optional instructions or reserved x18 use. Host and x86_64 retain generic C.',
              'limitations':['No Android or AArch64 execution is available here. This gate does not establish ARM pixel parity or phone decoding speed. Host codec pixel and actual-movie scheduling tests are separate.']}
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps({'passed':True,'report':str(args.report),'architectures':{k:v['bytes'] for k,v in results.items()}}))

if __name__ == '__main__':
    main()
