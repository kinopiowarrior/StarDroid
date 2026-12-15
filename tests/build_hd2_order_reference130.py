#!/usr/bin/env python3
"""Old renderer with only a private contiguous-pool address oracle for depth ties."""
from pathlib import Path
import argparse, hashlib, json, shutil, subprocess
ROOT=Path(__file__).resolve().parents[1]
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def main():
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('--baseline-snapshot',type=Path,required=True);p.add_argument('--output',type=Path,required=True);args=p.parse_args()
 baseline=args.baseline_snapshot.resolve();out=args.output.resolve();assert not out.is_relative_to(ROOT);out.mkdir(parents=True,exist_ok=True);stage=out/'source';build=out/'build';build.mkdir(exist_ok=True)
 if stage.exists():shutil.rmtree(stage)
 shutil.copytree(baseline/'source',stage)
 before={str(f.relative_to(stage)):sha(f) for f in stage.rglob('*') if f.is_file()}
 path=stage/'native-engine/ui/ui.h';source=path.read_text();needle='std::sort(sorted_sprites.begin(),sorted_sprites.end());';assert source.count(needle)==1
 # Build inverse logical addresses using the original pool's index_for. The
 # new production comparator and offset_for do not participate in this oracle.
 oracle='''// Test-only oracle: original pair sorting against one contiguous pool.
        using oracle_pool130=decltype(st.sprites_container);
        static const std::array<uint8_t,oracle_pool130::maximum_size> contiguous_tokens130{};
        static const auto contiguous_addresses130=[] {
            std::array<const uint8_t*,oracle_pool130::maximum_size> addresses{};
            for(size_t offset=0;offset<oracle_pool130::maximum_size;++offset)
                addresses[oracle_pool130::index_for(offset)]=contiguous_tokens130.data()+offset;
            return addresses;
        }();
        std::sort(sorted_sprites.begin(),sorted_sprites.end(),[](const auto& a,const auto& b) {
            return std::make_pair(a.first,contiguous_addresses130[a.second->index]) <
                   std::make_pair(b.first,contiguous_addresses130[b.second->index]);
        });'''
 path.write_text(source.replace(needle,oracle))
 after={str(f.relative_to(stage)):sha(f) for f in stage.rglob('*') if f.is_file()}
 changed=[name for name in before if before[name]!=after[name]];assert changed==['native-engine/ui/ui.h'],changed
 meta=json.loads((baseline/'build.json').read_text());flags=[str(value).replace(str(baseline/'source'),str(stage)) for value in meta['flags']]
 command=['g++',*flags,stage/'tests/native_hd2_regression130.cpp',stage/'native/generated/wasm_backend.cpp',baseline/'build/smacker.o','-o',build/'renderer130']
 result=subprocess.run(list(map(str,command)),capture_output=True,text=True,timeout=900);(build/'compile.log').write_text(result.stdout+result.stderr)
 if result.returncode:raise RuntimeError((result.stdout+result.stderr)[-5000:])
 meta.update(label='1.6.3-contiguous-pool-raster-reference',flags=flags,executableSha256=sha(build/'renderer130'),referenceMechanism='Only equal-depth tie ordering changes: original pair<depth,pointer> comparison uses contiguous byte-token addresses assigned by original index_for iteration. No new production comparator or offset_for call, and no new renderer/cache/decoder/compositor behavior is used.',referenceChangedFiles=changed,referenceOnly=True,oracleHelperSha256=sha(Path(__file__)),baselineInstrumentedSourceSha256=before,referenceInstrumentedSourceSha256=after)
 meta.pop('compileSeconds',None)  # Baseline compile timing does not describe this reference build.
 meta['instrumentedSourceSha256']['native-engine/ui/ui.h']=after['native-engine/ui/ui.h']
 (out/'build.json').write_text(json.dumps(meta,indent=2)+'\n');print(json.dumps({'built':True,'referenceOnly':True,'changedFiles':changed,'executableSha256':meta['executableSha256']}))
if __name__=='__main__':main()
