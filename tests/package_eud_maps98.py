#!/usr/bin/env python3
"""Package the exact 19 original EUD corpus maps separately from APK/source."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, re, subprocess, tempfile, zipfile

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / 'tests/eud_maps98_sources.json'

def sha(data):
    return hashlib.sha256(data).hexdigest()

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--maps', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)
    parser.add_argument('--corpus-report', type=Path)
    parser.add_argument('--zombie-solo-diagnosis', type=Path)
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-map-pack98.json')
    parser.add_argument('--javac', default='javac')
    parser.add_argument('--java', default='java')
    args = parser.parse_args()
    originals = json.loads(MANIFEST.read_text())
    if len(originals) != 19:
        raise ValueError('The downloadable pack must contain all 19 pinned corpus originals')
    corpus = json.loads(args.corpus_report.read_text()) if args.corpus_report else None
    if corpus and (corpus.get('build') != 98 or not corpus.get('complete')):
        raise ValueError('Final pack requires a complete test98 corpus report')
    if corpus and (not corpus.get('sourcesUnchangedDuringRuns') or not corpus.get('originalInputsUnchangedDuringRuns')
                   or not corpus.get('diagnosticEvidenceUnchangedDuringRuns')
                   or len(corpus.get('maps',[])) != 19):
        raise ValueError('Final corpus must verify stable sources and all 19 unchanged original inputs')
    results = {item['sha256']:item for item in corpus['maps']} if corpus else {}
    diagnosis_bytes = args.zombie_solo_diagnosis.read_bytes() if args.zombie_solo_diagnosis else None
    diagnosis = json.loads(diagnosis_bytes) if diagnosis_bytes else None
    if diagnosis and (not corpus or not diagnosis.get('analysisVerified') or diagnosis.get('blanketSoloBanProven')
                      or diagnosis.get('alternateSoloRolesTested') or diagnosis.get('mapCompatibilityPassed')):
        raise ValueError('Role diagnosis must retain its exact failed P1-only scope alongside final corpus evidence')
    files = {}; records = []; checks = 0
    for item in originals:
        path = args.maps / item['filename']
        content = path.read_bytes(); checks += 1
        if sha(content) != item['sha256'] or len(content) != item['size']:
            raise ValueError('Original map differs: ' + str(path))
        packed = item['packPath']; clean = PurePosixPath(packed)
        if clean.is_absolute() or '..' in clean.parts or '\\' in packed or clean.suffix != '.scx' or packed in files:
            raise ValueError('Unsafe or duplicate pack filename: ' + packed)
        files[packed] = content
        record = dict(item, includedInSeparateMapDownload=True, bundledInGame=False)
        if corpus:
            result = results.get(item['sha256'])
            if not result or result['filename'] != item['filename']:
                raise ValueError('Final corpus does not cover original ' + item['filename'])
            record.update(testedBuild=98, profilePassed=result['profilePassed'], status=result['status'],
                          testProfile=result.get('profile',{}), blocker=result.get('blocker'))
            if diagnosis and item['sha256']==diagnosis['sourceSha256']:
                modes={run['mode']:run for run in result['runs']}
                solo=modes.get('solo',{});smoke=modes.get('smoke',{});views=modes.get('viewpoints',{})
                if (result.get('profilePassed') or solo.get('passed') or solo.get('logSha256')!=diagnosis['logSha256']
                        or solo.get('failureFrame')!=diagnosis['observedFailureFrame']
                        or not all(run.get('passed') and run.get('requiredEvidenceSatisfied') for run in (smoke,views))):
                    raise ValueError('Role diagnosis does not match the final failed solo log and passing multiplayer components')
                summary=smoke['summaries'][-1];view_summary=views['summaries'][-1]
                record['additionalVerifiedScope']='Multiplayer movement/save/replay passed for %d frames; all %d human viewpoints matched for %d frames. The tested P1-only solo session closes P8, triggering the original P8 objective-loss defeat at frame %d. Other solo roles were not tested. The full declared profile remains failed.' % (
                    summary['frames'],view_summary['humanViewpoints'],view_summary['viewpointFrames'],diagnosis['observedFailureFrame'])
                record['soloDiagnosis']=dict(path='ZOMBIE-SOLO-DIAGNOSIS.json',sha256=sha(diagnosis_bytes),fullDeclaredProfilePassed=False)
        else:
            record.update(testedBuild=97, profilePassed=item['baselineProfilePassed'],
                          status=item['baselineStatus'], test98Status='Pending final test98 validation')
        records.append(record)
    build = 98 if corpus else 97
    lines = ['StarDroid EUD test maps', '======================', '',
             '19 unchanged original maps used for compatibility testing.',
             'This is a separate map download. None of these maps is added to the APK or source ZIP.', '',
             'IMPORT', 'Select this ZIP using StarDroid\'s map import. The importer reads all 19 .scx files',
             'under Maps/ and ignores these notes. You can also extract and import individual maps.',
             'The English filenames are for browsing; the map title, languages, credits, sounds',
             'and compiled triggers inside each original file are unchanged.', '',
             'TEST STATUS', f'Results below describe test{build}. Passing means bounded initial gameplay,',
             'save continuation and exact replay checks; it does not mean a completed winning',
             'playthrough, all custom controls, or physical Android/two-phone testing.',
             *([] if corpus else ['Test98 validation is still pending in this preliminary package.']), '',
             'Cute Larva Dodge and Unknown Person Maze: keep the authored controller in human',
             'slot 1 and play the civilian role in slot 2. Their solo mode was not credited.',
             'EUD Survive 1.2 explicitly requires multiplayer and defeats a lone player.', '',
             'MAPS AND SOURCES']
    if corpus:
        c=corpus['counts'];position=lines.index('MAPS AND SOURCES')
        lines[position:position]=[
            'Final test98 totals: %d of 19 maps passed their full declared bounded profiles.' % c['boundedGameplayProfilePasses'],
            '%d passing mode runs, %d human viewpoints, %s exact replay frames.' % (
                c['profileRunsPassed'],c['humanViewpointsChecked'],format(c['exactReplayFramesChecked'],',')),
            'Zombie also passed its multiplayer components; its tested P1-only solo loss remains',
            'a failed profile and is explained in its entry below.',''] if diagnosis else [
            'Final test98 totals: %d of 19 maps passed their full declared bounded profiles.' % c['boundedGameplayProfilePasses'],
            '%d passing mode runs, %d human viewpoints, %s exact replay frames.' % (
                c['profileRunsPassed'],c['humanViewpointsChecked'],format(c['exactReplayFramesChecked'],',')),'']
    for index, item in enumerate(records, 1):
        lines += ['', f'{index:02d}. {item["displayName"]}', 'File: ' + item['packPath'],
                  'Result: ' + item['status']]
        if item.get('blocker') and not item.get('soloDiagnosis'):
            lines.append('Remaining issue: ' + item['blocker'].get('kind', item['blocker'].get('detail','See test report')))
            detail=item['blocker'].get('diagnosis',item['blocker'].get('detail'))
            if detail and detail!=item['blocker'].get('kind'): lines.append(detail)
        if item.get('additionalVerifiedScope'):
            lines.append('Verified components: '+item['additionalVerifiedScope'])
        if item.get('authoredModeNotes'):
            lines.append('Mode: ' + item['authoredModeNotes'])
        if item.get('authorCredit'):
            lines.append('Authored credit: ' + item['authorCredit'])
        lines.append('Source: ' + item.get('sourceUrl', 'User-supplied archive: ' + item.get('archive','unknown')))
        if item.get('originalMapDescription'):
            lines.append('Original map description / credits:\n' + item['originalMapDescription'].replace('\r\n','\n'))
    lines += ['', 'Original author credits and content are preserved. See SOURCES.json for original',
              'filenames, repository commits, source links and SHA256 digests. SHA256SUMS.txt lists',
              'the exact map bytes in this ZIP. StarDroid did not create these community maps.', '']
    sums = ''.join(item['sha256'] + '  ' + item['packPath'] + '\n' for item in records)
    files['README.txt'] = '\n'.join(lines).encode('utf-8')
    files['SOURCES.json'] = (json.dumps(records,indent=2,ensure_ascii=False)+'\n').encode('utf-8')
    files['SHA256SUMS.txt'] = sums.encode('utf-8')
    if corpus:
        files['TEST-RESULTS.json'] = args.corpus_report.read_bytes()
    if diagnosis:
        if sum('soloDiagnosis' in item for item in records)!=1:
            raise ValueError('Role diagnosis did not match exactly one original map')
        files['ZOMBIE-SOLO-DIAGNOSIS.json'] = diagnosis_bytes
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for name, content in files.items():
            info = zipfile.ZipInfo(name, (2026,10,30,0,0,0)); info.compress_type = zipfile.ZIP_DEFLATED
            info.external_attr = 0o100644 << 16
            archive.writestr(info, content)
    with zipfile.ZipFile(args.output) as archive:
        if archive.testzip() is not None:
            raise AssertionError('ZIP CRC check failed')
        if set(archive.namelist()) != set(files):
            raise AssertionError('ZIP file list differs')
        for name, content in files.items():
            checks += 1
            if archive.read(name) != content:
                raise AssertionError('ZIP altered ' + name)
    # Exercise the exact production Java staging/install path with these bytes.
    java_sources = [ROOT/'app/src/main/java/org/openbw/androidtest/NativeMaps.java',
                    ROOT/'tests/MapPack98Test.java']
    with tempfile.TemporaryDirectory(prefix='stardroid-map-pack98-') as directory:
        scratch = Path(directory); sums_path = scratch/'SHA256SUMS.txt'; sums_path.write_text(sums)
        subprocess.run([args.javac,'-encoding','UTF-8','-d',str(scratch),*map(str,java_sources)],check=True)
        run = subprocess.run([args.java,'-cp',str(scratch),'org.openbw.androidtest.MapPack98Test',
                              str(args.output.resolve()),str(sums_path)],check=True,capture_output=True,text=True)
        match = re.search(r'PASS checks=(\d+) maps=19 imports=38 exactOriginalBytes=true deduplicated=true',run.stdout)
        if not match:
            raise AssertionError('Actual Java importer did not verify all original maps')
    report = dict(build=98,complete=True,passed=True,mapCount=19,verifiedMapImports=38,
                  testedGameplayBuild=build,finalTest98ResultsIncluded=bool(corpus),
                  boundedProfilePasses=sum(item['profilePassed'] for item in records),
                  additionalMultiplayerComponentPasses=sum('additionalVerifiedScope' in item for item in records),
                  verifiedModeRuns=corpus['counts']['profileRunsPassed'] if corpus else None,
                  humanViewpoints=corpus['counts']['humanViewpointsChecked'] if corpus else None,
                  exactReplayFrames=corpus['counts']['exactReplayFramesChecked'] if corpus else None,
                  pythonChecks=checks,javaChecks=int(match[1]),javaOutput=run.stdout.strip(),
                  zipBytes=args.output.stat().st_size,zipSha256=sha(args.output.read_bytes()),
                  manifestSha256=sha(MANIFEST.read_bytes()),
                  corpusReportSha256=sha(args.corpus_report.read_bytes()) if corpus else None,
                  zombieSoloDiagnosisSha256=sha(diagnosis_bytes) if diagnosis_bytes else None,
                  sourceSha256={str(p.relative_to(ROOT)):sha(p.read_bytes()) for p in java_sources+[Path(__file__)]},
                  maps=[dict(path=item['packPath'],originalFilename=item['filename'],sha256=item['sha256'],bytes=item['size']) for item in records],
                  limits=['Java validator checks original file digests, not native map admission or gameplay.',
                          'Gameplay status comes only from the named corpus build; the ZIP test does not upgrade compatibility claims.'])
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','mapCount','verifiedMapImports','testedGameplayBuild','javaChecks','zipBytes','zipSha256')}))

if __name__ == '__main__':
    main()
