#!/usr/bin/env python3
"""Reproduce bounded zero-height raw-GRP-frame evidence without executing retail."""
from pathlib import Path
import argparse,json,struct
from inspect_eud_data99 import Image,EXE_SHA,need,sha

ASSET_SHA='ae49cf1732060339b906226ddf293d45440f963431de3c5316f26b3c2b1d1e5c'
WITNESSES=[(4969903, 'e83cb7fdff', 'Full redraw prepares all sprite image geometry before draw'), (4969943, 'e8d4b6fdff', 'Partial redraw prepares visible sprite image geometry before draw'), (4969966, 'e84db7fdff', 'Sprite draw follows either preparation path'), (4820176, '8bc6e8c9f6ffff', 'Visible-line preparation calls per-sprite geometry updater'), (4817843, 'f6470c017479', 'Per-sprite updater tests Redraw flag only to choose dirty-rect handling'), (4817905, '8bc7e8b8d30300', 'Flagged images call PrepareDrawImage'), (4817970, '8bc7e877d30300', 'Unflagged images also call PrepareDrawImage'), (4820247, 'e894ca03008b400485c075f4', 'Full-redraw preparation calls PrepareDrawImage for every image'), (5068729, '0fb7481a', 'PrepareDrawImage reads unsigned current frame word'), (5068759, '8d4ccf06', 'Raw frame header uses grp+6+frame*8 without declared-count check'), (5068835, '0fb659020fb64903', 'Preparation reads width/height from resident header bytes'), (5068909, '8b75fc', 'Unclipped height is loaded for clipping'), (5068962, '6689702a', 'Zero or clipped-negative height stored in CImage+2A'), (4816111, '668b5e2a6685db7e53', 'DrawImage exits for signed height<=0 before loading frame header or renderer pointer'), (4816178, '0fb7461a8d55f0528d54c1060fbf4e20520fbf5622ff5634', 'Frame-address calculation and renderer call occur only after positive dimensions'), (5068553, '8d44c606', 'Hit test computes same raw frame-header address'), (5066171, '0fb650033bca720433c05ec3', 'Zero height causes unsigned coordinate rejection and false return before pixel pointer'), (5066183, '8b40040fb70c4803c88a01', 'First pixel pointer and row dereference lie after dimension checks'), (4238357, 'ff0dd1ce50000f88dc0000000fb72e83c602', 'Normal blitter also exits zero-height rectangle before first row-table dereference')]

def source_hashes():
    here=Path(__file__).resolve().parent
    return {'tests/'+name:sha((here/name).read_bytes()) for name in
            ['inspect_image_reference105.py','inspect_eud_data99.py']}

def inspect(reference,asset):
    raw=reference.read_bytes();grp=asset.read_bytes()
    need(sha(raw)==EXE_SHA,'Wrong pinned retail reference executable')
    need(sha(grp)==ASSET_SHA,'Wrong pinned image602 HASRoc02 GRP asset')
    image=Image(raw);witnesses=[]
    for address,expected,meaning in WITNESSES:
        actual=image.bytes(address,len(bytes.fromhex(expected))).hex()
        need(actual==expected,'Static witness differs at '+hex(address))
        witnesses.append(dict(address=hex(address),bytes=actual,meaning=meaning))
    need(len(witnesses)==19,'Expected exactly nineteen instruction witnesses')
    need(len(grp)==623,'Pinned asset length differs')
    declared,width,height=struct.unpack_from('<3H',grp)
    requested=1;at=6+requested*8
    need(declared==1 and width==height==128,'Pinned GRP main header differs')
    need(requested>=declared and at+8<=len(grp),'Undeclared frame header is not entirely source-backed')
    x,y,w,h,data=struct.unpack_from('<4BI',grp,at)
    need(grp[at:at+8].hex()=='3a003f0046004f00','Pinned raw frame header differs')
    need((x,y,w,h,data)==(58,0,63,0,5177414),'Pinned frame geometry differs')
    need(h==0 and data>=len(grp),'Expected empty geometry with unavailable pixel pointer')
    return dict(referenceSha256=EXE_SHA,assetSha256=ASSET_SHA,assetBytes=len(grp),
        declaredFrames=declared,grpWidth=width,grpHeight=height,requestedFrame=requested,
        headerOffset=at,headerBytes=grp[at:at+8].hex(),headerEntirelySourceBacked=True,
        offsetX=x,offsetY=y,width=w,height=h,pixelDataWord=data,
        pixelDataDereferenceRequired=False,witnesses=witnesses)

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--reference',type=Path,required=True)
    p.add_argument('--asset',type=Path,required=True)
    p.add_argument('--report',type=Path,required=True)
    p.add_argument('--source-dir',type=Path)
    a=p.parse_args();before=source_hashes()
    inputs={str(f.resolve()):sha(f.read_bytes()) for f in [a.reference,a.asset]}
    report=dict(build=105,testedBuild=105,passed=False,staticOnly=True,
        referenceExecutableRun=False,sourceSha256=before,inputSha256=inputs,
        conclusion='Stock retail rendering prepares geometry for either Redraw-flag state, skips nonpositive-height draw calls, and rejects height0 hit testing before loading the pixel-data pointer.',
        limitations=['Only a complete eight-byte frame header within the imported GRP blob is covered.',
            'Nonempty undeclared frames still require bounded pixel/row validation; external runtime memory is not modeled.',
            'LO-offset and iscript consumers have independent bounds not proved by these rendering witnesses.',
            'Static inspection is not a retail execution or a complete original-map playthrough.'])
    try:
        report.update(inspect(a.reference,a.asset))
        references=[]
        if a.source_dir:
            for filename,expected,needles in [
                ('image.h','ee22d788dfdcd4d6b2743d1946dbe249dcf76e30deb1365464f8537dfce39edf',['uint16_t frameset;','uint16_t frame;']),
                ('image.cpp','198797eb37d94ff7c6f65a5d0dc1c0231bdc22b1416a23a826b137d85100c30f',['void Image::SetFrame(int new_frame)','frame = frameset + direction;']),
                ('iscript.h','1d660d60e9a8c4e9eae2eb1bbf2d979bbfe8bbbf880e435f280c6eaa41f28f49',['using OffsetSize = uint16_t;','uint8_t wait;'])]:
                path=a.source_dir/('teippi-'+filename);body=path.read_bytes();need(sha(body)==expected,'Pinned primary reference changed: '+filename)
                need(all(needle.encode() in body for needle in needles),'Pinned declaration changed: '+filename)
                inputs[str(path.resolve())]=expected
                references.append(dict(url='https://github.com/neivv/teippi/blob/05c006c2f74ad11285c39d37135aed03d1fb8806/src/'+filename,sha256=expected))
        report['primaryReferences']=references
        report['sourcesUnchangedDuringRun']=before==source_hashes()
        report['originalInputsUnchangedDuringRun']=all(sha(Path(f).read_bytes())==h for f,h in inputs.items())
        need(report['sourcesUnchangedDuringRun'] and report['originalInputsUnchangedDuringRun'],'Inputs or inspector sources changed during inspection')
        report['passed']=True
    except (ValueError,IndexError,struct.error) as ex:report['error']=str(ex)
    a.report.parent.mkdir(parents=True,exist_ok=True);a.report.write_text(json.dumps(report,indent=2)+'\n')
    print(json.dumps(dict(passed=report['passed'],witnesses=len(report.get('witnesses',[])),error=report.get('error'))))
    return 0 if report['passed'] else 1
if __name__=='__main__':raise SystemExit(main())
