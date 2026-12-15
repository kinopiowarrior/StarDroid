#!/usr/bin/env python3
"""Build the pinned, patched UnRAR extraction DLL as a portable static library."""
from pathlib import Path, PurePosixPath
import argparse, concurrent.futures, fcntl, hashlib, json, os, re, shutil, subprocess, tarfile, tempfile
ROOT=Path(__file__).resolve().parents[1]

def sha(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()

def relative(name):
    path=PurePosixPath(name)
    if path.is_absolute() or not path.parts or '..' in path.parts:
        raise RuntimeError('Unsafe UnRAR build path')
    return path

def prepare_source():
    plan_path=ROOT/'third_party/unrar/BUILD.json'
    plan=json.loads(plan_path.read_text()); archive=ROOT/relative(plan['archive'])
    if sha(archive)!=plan['sha256']:raise RuntimeError('Pinned UnRAR archive hash mismatch')
    patches={name:sha(ROOT/relative(name)) for name in plan['patches']}
    inputs={'archive':plan['sha256'],'plan':sha(plan_path),'patches':patches,'script':sha(Path(__file__))}
    identity=hashlib.sha256(json.dumps(inputs,sort_keys=True).encode()).hexdigest()[:24]
    parent=ROOT/'build-native';parent.mkdir(parents=True,exist_ok=True)
    source=parent/('unrar-source-'+identity)
    # Every input generation has an immutable source directory. A second ABI
    # never unpatches files while the first compiler is reading their headers.
    with (parent/'unrar-source.lock').open('a') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX)
        if source.is_dir():
            saved=json.loads((source/'prepared-source.json').read_text())
            actual={str(p.relative_to(source)):sha(p) for p in source.rglob('*') if p.is_file() and p.name!='prepared-source.json'}
            if saved.get('inputs')!=inputs or saved.get('files')!=actual:
                raise RuntimeError('Prepared UnRAR sources changed; remove that generated directory and rebuild')
            return source,plan,saved
        with tempfile.TemporaryDirectory(prefix='.unrar-source-',dir=parent) as temp:
            stage=Path(temp)/'source';stage.mkdir()
            with tarfile.open(archive) as packaged:
                for member in packaged:
                    name=relative(member.name)
                    if name.parts[0]!=plan['source_subdir']:raise RuntimeError('Unexpected UnRAR source root')
                    if len(name.parts)==1:continue
                    target=stage.joinpath(*name.parts[1:])
                    if member.isdir():target.mkdir(parents=True,exist_ok=True)
                    elif member.isfile():
                        target.parent.mkdir(parents=True,exist_ok=True)
                        target.write_bytes(packaged.extractfile(member).read());target.chmod(member.mode&0o777)
                    else:raise RuntimeError('Unexpected link in UnRAR source archive')
            for name in patches:
                result=subprocess.run(['patch','--batch','--forward','--no-backup-if-mismatch','-p1','-i',str(ROOT/name)],cwd=stage,text=True,capture_output=True)
                if result.returncode:raise RuntimeError('UnRAR safety patch failed: '+result.stdout+result.stderr)
            files={str(p.relative_to(stage)):sha(p) for p in stage.rglob('*') if p.is_file()}
            saved={'inputs':inputs,'files':files}
            (stage/'prepared-source.json').write_text(json.dumps(saved,indent=2)+'\n')
            stage.rename(source)
    return source,plan,saved

def build_unrar(abi,tools=None,output=None):
    source,plan,prepared=prepare_source()
    out=Path(output).resolve() if output else ROOT/'build-native/unrar'/abi
    out.mkdir(parents=True,exist_ok=True)
    if abi=='host':
        compiler=shutil.which(os.environ.get('CXX','g++')) or 'g++';ar=shutil.which('ar') or 'ar';nm=shutil.which('nm') or 'nm'
    else:
        triple={'arm64-v8a':'aarch64-linux-android','x86_64':'x86_64-linux-android'}[abi]
        tools=Path(tools or os.environ.get('STARDROID_ANDROID_TOOLS',ROOT/'.tools')).resolve()
        binary=tools/'android-ndk-r27d/toolchains/llvm/prebuilt/linux-x86_64/bin'
        compiler=binary/(triple+'26-clang++');ar=binary/'llvm-ar';nm=binary/'llvm-nm'
    flags=['-std=c++17','-O2','-fPIC','-pthread','-Wno-deprecated-declarations','-I'+str(source),*['-D'+x for x in plan['defines']]]
    inputs={'abi':abi,'sourceInputs':prepared['inputs'],'preparedSourceSha256':prepared['files'],
            'compiler':str(compiler),'compilerVersion':subprocess.check_output([str(compiler),'--version'],text=True).splitlines()[0],
            'flags':flags,'sources':plan['sources']}
    library=out/'libunrar.a';receipt=out/'build-receipt.json'
    with (out/'build.lock').open('a') as lock:
        fcntl.flock(lock,fcntl.LOCK_EX)
        if receipt.is_file() and library.is_file():
            prior=json.loads(receipt.read_text())
            if prior.get('inputs')==inputs and prior.get('sha256')==sha(library):return source,library
        with tempfile.TemporaryDirectory(prefix='.unrar-'+abi+'-',dir=out.parent) as temp:
            stage=Path(temp)
            def compile_file(name):
                path=relative(name)
                if path.suffix!='.cpp':raise RuntimeError('Unexpected UnRAR compilation input')
                obj=stage/(name.replace('/','_')+'.o')
                result=subprocess.run([str(compiler),*flags,'-c',str(source/path),'-o',str(obj)],text=True,capture_output=True)
                if result.returncode:raise RuntimeError(name+' failed:\n'+result.stdout+result.stderr)
                return obj,result.stdout+result.stderr
            with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
                objects=list(pool.map(compile_file,plan['sources']))
            (out/'compile.log').write_text(''.join(log for _,log in objects))
            subprocess.run([str(ar),'rcs',str(stage/'libunrar.a'),*[str(obj) for obj,_ in objects]],check=True)
            symbols=subprocess.check_output([str(nm),'-g','--defined-only',str(stage/'libunrar.a')],text=True)
            required=['RAROpenArchiveEx','RARReadHeaderEx','RARProcessFileW','RARCloseArchive']
            if any(not re.search(r'\b'+name+r'$',symbols,re.M) for name in required) or re.search(r'\bmain$',symbols,re.M):
                raise RuntimeError('UnRAR DLL API missing or CLI entry point unexpectedly included')
            pending=out/'libunrar.a.pending';shutil.copyfile(stage/'libunrar.a',pending);pending.replace(library)
        receipt.write_text(json.dumps({'passed':True,'inputs':inputs,'sha256':sha(library),'bytes':library.stat().st_size,
            'requiredSymbols':required,'cliIncluded':False,'workerThreadsEnabled':False},indent=2)+'\n')
    return source,library

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__);parser.add_argument('abi',choices=['host','arm64-v8a','x86_64']);parser.add_argument('--tools',type=Path);parser.add_argument('--output',type=Path)
    args=parser.parse_args();source,library=build_unrar(args.abi,args.tools,args.output)
    print(json.dumps({'headers':str(source),'library':str(library),'sha256':sha(library)}))
