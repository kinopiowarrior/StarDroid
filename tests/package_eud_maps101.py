#!/usr/bin/env python3
"""Package unchanged originals and every verified CC0 regression in the catalog."""
from pathlib import Path, PurePosixPath
import argparse, hashlib, json, re, subprocess, tempfile, zipfile

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / 'tests/eud_maps101_sources.json'
REGRESSIONS = ROOT / 'tests/eud_regression_maps101.json'

def sha(data):
    return hashlib.sha256(data).hexdigest()

def prepare_regressions(files):
    catalog=json.loads(REGRESSIONS.read_text())
    retained={row['filename'] for row in json.loads((ROOT/'tests/eud_regression_maps100.json').read_text())}
    retained_hashes={row['filename']:row['sha256'] for row in json.loads((ROOT/'validation/eud-map-pack100.json').read_text())['regressionMaps']}
    if len({row['filename'] for row in catalog})!=len(catalog) or not retained.issubset({row['filename'] for row in catalog}):
        raise ValueError('Missing retained or duplicate regression scene')
    records=[];reports={};sources={REGRESSIONS};generated={}
    with tempfile.TemporaryDirectory(prefix='stardroid-scenes101-') as directory:
        root=Path(directory)
        for item in catalog:
            generator=ROOT/item['generator'];sources.add(generator)
            report_path=ROOT/item['nativeReport'];raw=report_path.read_bytes();report=json.loads(raw)
            if report.get('build')!=101 or not report.get('passed') or not report.get('sourcesUnchangedDuringRun'):
                raise ValueError('Regression native receipt did not pass: '+str(report_path))
            for key,value in report.items():
                if 'unchanged' in key.lower() and isinstance(value,bool) and not value:
                    raise ValueError('Unstable regression evidence: '+key)
            for group in ('sourceSha256','inputSha256','generatedInputSha256'):
                for name,digest in report.get(group,{}).items():
                    if sha((ROOT/Path(name)).read_bytes())!=digest:
                        raise ValueError('Regression native source/input changed: '+name)
            if report['sourceSha256'].get(item['generator'])!=sha(generator.read_bytes()):
                raise ValueError('Regression generator is not included in its native source receipt')
            recipe=item['recipe'];steps=report.get('steps',[])+report.get('results',[])
            commands=[step['command'] for step in steps if 'command' in step]+report.get('commands',[])
            command=next(cmd for cmd in commands if len(cmd)>1 and Path(cmd[1]).resolve()==generator.resolve())
            if recipe in ('directory','directory-positional'):
                fixture_dir=Path(command[command.index('--output-dir')+1] if recipe=='directory' else command[-1]);fixture=fixture_dir/item['filename']
                native=next(step for step in steps if step['name']==item['nativeStep'])
                if str(fixture_dir) not in native['command'] and str(fixture) not in native['command']:
                    raise ValueError('Native regression did not use the generated fixture directory')
                if sha(Path(native['command'][0]).read_bytes())!=report['binarySha256']:
                    raise ValueError('Regression native binary changed')
                native_log=Path(native['command'][0]).parent/native['log']
                fixture_step=next(step for step in steps if step['command']==command)
                producer_log=Path(fixture_step['log'])
                if not producer_log.is_absolute():producer_log=Path(native['command'][0]).parent/producer_log
                if sha(producer_log.read_bytes())!=fixture_step['logSha256']:
                    raise ValueError('Regression producer log changed')
                witnessed=[]
                for line in producer_log.read_text().splitlines():
                    if line.startswith(('{','[')):
                        value=json.loads(line);witnessed.extend(value if isinstance(value,list) else [value])
                candidates=[row['sha256'] for row in witnessed if row.get('file')==item['filename'] and 'sha256' in row]
                candidates += [row['sha256'] for row in report.get('fixtures',[]) if row.get('file')==item['filename']]
                for group in ('fixtureSha256','inputSha256','generatedInputSha256'):
                    hashes=report.get(group,{})
                    if isinstance(hashes,dict):candidates += [digest for path,digest in hashes.items() if Path(path).resolve()==fixture.resolve()]
                if report.get('fixture') and Path(report['fixture']).resolve()==fixture.resolve() and isinstance(report.get('fixtureSha256'),str):
                    candidates.append(report['fixtureSha256'])
                if not candidates or len(set(candidates))!=1:raise ValueError('Missing or inconsistent generated fixture hash evidence: '+item['filename'])
                expected=candidates[0]
            elif recipe=='file':
                fixture=Path(command[-1]);expected=report['artifactSha256'][item['filename']]
                if sha((fixture.parent/'current').read_bytes())!=report['artifactSha256']['current']:
                    raise ValueError('Color regression native binary changed')
                native=next(step for step in report['results'] if step['name']==item['nativeStep'])
                if not any(cmd and Path(cmd[0])==fixture.parent/'current' and str(fixture) in cmd for cmd in report['commands']):
                    raise ValueError('Native color regression did not use the generated fixture')
                native_log=Path(native['log'])
            elif recipe in ('single','codec'):
                fixture=Path(command[-1])
                if recipe=='single':
                    expected=report['fixtureSha256']
                    if fixture!=Path(report['fixture']):raise ValueError('Generated fixture path differs')
                else:
                    expected=report['regressionMap']['sha256']
                    if fixture!=Path(report['regressionMap']['path']):raise ValueError('Generated codec fixture path differs')
                native=next(step for step in report.get('steps',[])+report.get('results',[]) if step['name']==item['nativeStep'])
                if str(fixture) not in native['command']:raise ValueError('Native step did not use exact generated fixture')
                if sha(Path(native['command'][0]).read_bytes())!=report['binarySha256']:raise ValueError('Native regression binary changed')
                native_log=Path(native['log'])
                if not native_log.is_absolute():native_log=Path(native['command'][0]).parent/native_log
            else:raise ValueError('Unknown regression recipe')
            if not native.get('passed',native.get('exitCode')==0) or native.get('exitCode',0)!=0 or sha(native_log.read_bytes())!=native['logSha256']:
                raise ValueError('Regression native run/log changed')
            data=fixture.read_bytes()
            if sha(data)!=expected:raise ValueError('Regression fixture differs from its tested producer: '+item['filename'])
            if item['filename'] in retained_hashes and sha(data)!=retained_hashes[item['filename']]:
                raise ValueError('Retained regression map bytes differ from completed test100: '+item['filename'])
            key=item['generator']
            if key not in generated:
                destination=root/generator.stem;destination.mkdir()
                args=['python3',str(generator),'--output-dir',str(destination)] if recipe=='directory' else (['python3',str(generator),str(destination)] if recipe=='directory-positional' else ['python3',str(generator),str(destination/item['filename'])])
                subprocess.run(args,check=True,capture_output=True,text=True);generated[key]=destination
            if (generated[key]/item['filename']).read_bytes()!=data:
                raise ValueError('Regression fixture does not regenerate byte-for-byte')
            packed=item['packPath'];clean=PurePosixPath(packed)
            if clean.is_absolute() or '..' in clean.parts or '\\' in packed or clean.suffix!='.scx' or packed in files:
                raise ValueError('Unsafe or duplicate regression filename')
            archive_report='Regression evidence/'+report_path.name
            files[archive_report]=raw;files[packed]=data
            reports[item['nativeReport']]=dict(path=item['nativeReport'],sha256=sha(raw),archivePath=archive_report)
            records.append(dict(item,sha256=sha(data),size=len(data),license='CC0-1.0',original=True,
                generatorSha256=sha(generator.read_bytes()),nativeReportSha256=sha(raw),archiveReportPath=archive_report,bundledInGame=False))
    files['REGRESSION-TESTS.json']=(json.dumps(records,indent=2)+'\n').encode()
    return records,list(reports.values()),sorted(sources)

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--maps', type=Path, required=True)
    parser.add_argument('--output', type=Path, required=True)

    parser.add_argument('--corpus-report', type=Path, required=True)
    parser.add_argument('--zombie-solo-diagnosis', type=Path)
    parser.add_argument('--additional-corpus-report', type=Path, help='Explicit Modern EUD subset using the same frozen native binary')
    parser.add_argument('--report', type=Path, default=ROOT/'validation/eud-map-pack101.json')
    parser.add_argument('--javac', default='javac')
    parser.add_argument('--java', default='java')
    args = parser.parse_args()
    originals = json.loads(MANIFEST.read_text())
    if len(originals) != 28:
        raise ValueError('The downloadable pack must contain all 28 pinned corpus originals')
    corpus = json.loads(args.corpus_report.read_text()) if args.corpus_report else None
    if corpus and (corpus.get('build') != 101 or not corpus.get('complete')):
        raise ValueError('Final pack requires a complete test101 corpus report')
    if corpus and (not corpus.get('sourcesUnchangedDuringRuns') or not corpus.get('originalInputsUnchangedDuringRuns')
                   or not corpus.get('diagnosticEvidenceUnchangedDuringRuns')
                   or len(corpus.get('maps',[])) != 28):
        raise ValueError('Final corpus must verify stable sources and all 28 unchanged original inputs')
    results = {item['sha256']:item for item in corpus['maps']} if corpus else {}
    if corpus and (corpus.get('timingProfile') != 'classic' or corpus.get('timingProfileId') != 1):
        raise ValueError('Primary report must use the explicit Classic profile')
    additional_bytes = args.additional_corpus_report.read_bytes() if args.additional_corpus_report else None
    additional = json.loads(additional_bytes) if additional_bytes else None
    if additional:
        if (not corpus or additional.get('build') != 101 or not additional.get('complete')
                or additional.get('timingProfile') != 'modern' or additional.get('timingProfileId') != 2
                or not all(additional.get(key) for key in ('sourcesUnchangedDuringRuns','originalInputsUnchangedDuringRuns','diagnosticEvidenceUnchangedDuringRuns'))
                or additional.get('binarySha256') != corpus.get('binarySha256')
                or additional.get('sourceSha256') != corpus.get('sourceSha256')):
            raise ValueError('Additional profile needs explicit Modern settings and the same stable frozen source/binary')
        if len({item['sha256'] for item in additional['maps']}) != len(additional['maps']):
            raise ValueError('Duplicate additional-profile map')
        if not {item['sha256'] for item in additional['maps']}.issubset(results):
            raise ValueError('Additional-profile map is absent from the main original corpus')
    additional_results = {item['sha256']:item for item in additional['maps']} if additional else {}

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
            record.update(testedBuild=101, profilePassed=result['profilePassed'], status=result['status'],
                          testProfile=result.get('profile',{}), blocker=result.get('blocker'),
                          timingProfile=corpus['timingProfile'],providerTurnsPerSecond=corpus['providerTurnsPerSecond'])
            if 'Normal movement command did not move an authored co-op unit' in result.get('blocker',{}).get('detail',''):
                record['coverageLimitation']='The generic movement order did not move the selected unit. Authored controls have not been demonstrated by this harness, so this is unverified control coverage rather than proof that the map is broken. The declared gameplay profile remains failed.'
            if item['sha256'] in additional_results:
                extra=additional_results[item['sha256']]
                record['additionalTimingProfile']=dict(timingProfile=additional['timingProfile'],
                    providerTurnsPerSecond=additional['providerTurnsPerSecond'],profilePassed=extra['profilePassed'],
                    status=extra['status'],testProfile=extra.get('profile',{}),blocker=extra.get('blocker'),
                    verifiedComponents=[dict(mode=run['mode'],summary=run['summaries'][-1]) for run in extra['runs'] if run.get('passed') and run.get('requiredEvidenceSatisfied')])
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
            record.update(testedBuild=98, profilePassed=item['baselineProfilePassed'],
                          status=item['baselineStatus'], test101Status='Pending final test101 validation')
        records.append(record)
    regressions,regression_reports,regression_sources=prepare_regressions(files)
    build = 101 if corpus else 98
    lines = ['StarDroid EUD test maps', '======================', '',
             f'{len(originals)} unchanged community/caller originals plus {len(regressions)} original CC0 regression scenes.',
             'This is a separate map download. None of these maps is added to the APK or source ZIP.', '',
             'IMPORT', f"Select this ZIP using StarDroid's map import. The importer reads all {len(originals)+len(regressions)} .scx files",
             'under Maps/ and Regression tests/. You can also import individual map files.',
             'The English filenames are for browsing; the map title, languages, credits, sounds',
             'and compiled triggers inside each original file are unchanged.', '',
             'TEST STATUS', f'Results below describe test{build}. The primary 28-map run uses Classic timing.',
             'Modern EUD is tested only for maps with an explicit additional result below.',
             'Select the timing profile in the game lobby before starting an EUD map.',
             'Passing means bounded initial gameplay,',
             'save continuation and exact replay checks; it does not mean a completed winning',
             'playthrough, all custom controls, or physical Android/two-phone testing.',
             *([] if corpus else ['Test101 validation is still pending in this preliminary package.']), '',
             'Cute Larva Dodge and Unknown Person Maze: keep the authored controller in human',
             'slot 1 and play the civilian role in slot 2. Their solo mode was not credited.',
             'EUD Survive 1.2 explicitly requires multiplayer and defeats a lone player.', '',
             'MAPS AND SOURCES']
    if corpus:
        c=corpus['counts'];position=lines.index('MAPS AND SOURCES')
        lines[position:position]=[
            'Final test101 totals: %d of 28 maps passed their full declared bounded profiles.' % c['boundedGameplayProfilePasses'],
            '%d passing mode runs, %d human viewpoints, %s exact replay frames.' % (
                c['profileRunsPassed'],c['humanViewpointsChecked'],format(c['exactReplayFramesChecked'],',')),
            'Zombie also passed its multiplayer components; its tested P1-only solo loss remains',
            'a failed profile and is explained in its entry below.',''] if diagnosis else [
            'Final test101 totals: %d of 28 maps passed their full declared bounded profiles.' % c['boundedGameplayProfilePasses'],
            '%d passing mode runs, %d human viewpoints, %s exact replay frames.' % (
                c['profileRunsPassed'],c['humanViewpointsChecked'],format(c['exactReplayFramesChecked'],',')),'']
    if corpus and additional:
        distinct={digest for digest,row in results.items() if row['profilePassed']}|{digest for digest,row in additional_results.items() if row['profilePassed']}
        position=lines.index('MAPS AND SOURCES')
        lines[position:position]=['Across the explicitly tested Classic and Modern settings, %d of 28 originals passed at least one full declared profile.' % len(distinct), '']
    for index, item in enumerate(records, 1):
        lines += ['', f'{index:02d}. {item["displayName"]}', 'File: ' + item['packPath'],
                  'Classic result: ' + ('authored controls not verified' if item.get('coverageLimitation') else item['status'])]
        if item.get('additionalTimingProfile'):
            extra=item['additionalTimingProfile'];lines.append('Modern EUD result: '+extra['status'])
            if extra.get('blocker'):
                lines.append('Modern remaining issue: '+extra['blocker'].get('detail',extra['blocker'].get('kind','See test report')))
            components=[]
            for component in extra['verifiedComponents']:
                mode=component['mode'];summary=component['summary']
                if mode=='viewpoints':components.append('%d human viewpoints matched for %d frames each' % (summary['humanViewpoints'],summary['viewpointFrames']))
                else:components.append('%s movement/save/replay passed for %d frames' % ('Multiplayer' if mode=='smoke' else 'Solo',summary['frames']))
            if components:
                lines.append('Modern verified components: '+'; '.join(components)+'.'+(' The full declared profile remains failed.' if not extra['profilePassed'] else ''))
        if item.get('blocker') and not item.get('soloDiagnosis'):
            lines.append('Remaining issue: ' + ('authored controls not demonstrated by this harness' if item.get('coverageLimitation') else item['blocker'].get('kind', item['blocker'].get('detail','See test report'))))
            detail=item['blocker'].get('diagnosis',item['blocker'].get('detail'))
            if detail and detail!=item['blocker'].get('kind'): lines.append(detail)
        if item.get('coverageLimitation'):
            lines.append('Coverage: '+item['coverageLimitation'])
        if item.get('additionalVerifiedScope'):
            lines.append('Verified components: '+item['additionalVerifiedScope'])
        if item.get('authoredModeNotes'):
            lines.append('Mode: ' + item['authoredModeNotes'])
        if item.get('authorCredit'):
            lines.append('Authored credit: ' + item['authorCredit'])
        lines.append('Source: ' + item.get('sourceUrl', ('User-supplied file: '+item['suppliedFile']) if item.get('suppliedFile') else 'User-supplied archive: '+item.get('archive','unknown')))
        if item.get('originalMapDescription'):
            lines.append('Original map description / credits:\n' + item['originalMapDescription'].replace('\r\n','\n'))
    lines += ['', 'REGRESSION SCENES', f'{len(regressions)} original CC0 scenes are separate from the {len(originals)}-map community totals.',
              'They are test scenes, not completed community games. Some checks require the native harness.']
    for scene in regressions:
        lines += ['', scene['packPath'], 'Authored in the map: '+scene['authoredBehavior'],
                  'Native harness only: '+scene['harnessBehavior'], 'Mode: '+scene['modeNotes'],
                  'Generator: '+scene['generator'], 'Evidence: '+scene['archiveReportPath']]
    lines += ['', 'Original author credits and content are preserved. See SOURCES.json for original',
              'filenames, repository commits, source links and SHA256 digests. SHA256SUMS.txt lists',
              'the exact map bytes in this ZIP. StarDroid did not create these community maps.', '']
    sums = ''.join(item['sha256'] + '  ' + item['packPath'] + '\n' for item in records+regressions)
    files['README.txt'] = '\n'.join(lines).encode('utf-8')
    files['SOURCES.json'] = (json.dumps(records,indent=2,ensure_ascii=False)+'\n').encode('utf-8')
    files['SHA256SUMS.txt'] = sums.encode('utf-8')
    if corpus:
        files['TEST-RESULTS.json'] = args.corpus_report.read_bytes()
    if additional:
        files['TEST-RESULTS-MODERN.json'] = additional_bytes
    if diagnosis:
        if sum('soloDiagnosis' in item for item in records)!=1:
            raise ValueError('Role diagnosis did not match exactly one original map')
        files['ZOMBIE-SOLO-DIAGNOSIS.json'] = diagnosis_bytes
    args.output.parent.mkdir(parents=True, exist_ok=True)
    with zipfile.ZipFile(args.output,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as archive:
        for name, content in files.items():
            info = zipfile.ZipInfo(name, (2026,10,31,0,0,0)); info.compress_type = zipfile.ZIP_DEFLATED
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
                    ROOT/'tests/MapPack101Test.java']
    with tempfile.TemporaryDirectory(prefix='stardroid-map-pack101-') as directory:
        scratch = Path(directory); sums_path = scratch/'SHA256SUMS.txt'; sums_path.write_text(sums)
        subprocess.run([args.javac,'-encoding','UTF-8','-d',str(scratch),*map(str,java_sources)],check=True)
        run = subprocess.run([args.java,'-cp',str(scratch),'org.openbw.androidtest.MapPack101Test',
                              str(args.output.resolve()),str(sums_path),str(len(originals)+len(regressions))],check=True,capture_output=True,text=True)
        match = re.search(r'PASS checks=(\d+) maps=%d imports=%d exactOriginalBytes=true deduplicated=true' % (len(originals)+len(regressions),2*(len(originals)+len(regressions))),run.stdout)
        if not match:
            raise AssertionError('Actual Java importer did not verify all original maps')
    report = dict(build=101,complete=True,passed=True,mapCount=len(originals)+len(regressions),communityMapCount=len(originals),regressionMapCount=len(regressions),verifiedMapImports=2*(len(originals)+len(regressions)),
                  testedGameplayBuild=build,finalTest101ResultsIncluded=bool(corpus),
                  boundedProfilePasses=sum(item['profilePassed'] for item in records),
                  distinctBoundedProfilePasses=len({item['sha256'] for item in records if item['profilePassed']}|{digest for digest,row in additional_results.items() if row['profilePassed']}),
                  additionalMultiplayerComponentPasses=sum('additionalVerifiedScope' in item for item in records),
                  primaryTimingProfile='classic',additionalTimingProfile='modern' if additional else None,
                  additionalTimingProfileMapCount=len(additional_results),
                  additionalTimingProfilePasses=sum(item['profilePassed'] for item in additional_results.values()),
                  additionallyPassingOriginalMaps=sum(extra['profilePassed'] and not results[digest]['profilePassed'] for digest,extra in additional_results.items()),
                  additionalCorpusReportSha256=sha(additional_bytes) if additional else None,
                  verifiedModeRuns=corpus['counts']['profileRunsPassed'] if corpus else None,
                  humanViewpoints=corpus['counts']['humanViewpointsChecked'] if corpus else None,
                  exactReplayFrames=corpus['counts']['exactReplayFramesChecked'] if corpus else None,
                  pythonChecks=checks,javaChecks=int(match[1]),javaOutput=run.stdout.strip(),
                  zipBytes=args.output.stat().st_size,zipSha256=sha(args.output.read_bytes()),
                  manifestSha256=sha(MANIFEST.read_bytes()),
                  corpusReportSha256=sha(args.corpus_report.read_bytes()) if corpus else None,
                  zombieSoloDiagnosisSha256=sha(diagnosis_bytes) if diagnosis_bytes else None,
                  sourceSha256={str(p.relative_to(ROOT)):sha(p.read_bytes()) for p in java_sources+[Path(__file__),*regression_sources]},
                  regressionMaps=regressions,regressionReports=regression_reports,regressionCatalogSha256=sha(REGRESSIONS.read_bytes()),
                  maps=[dict(path=item['packPath'],originalFilename=item['filename'],sha256=item['sha256'],bytes=item['size']) for item in records],
                  limits=['Java validator checks original file digests, not native map admission or gameplay.',
                          'Gameplay status comes only from the named corpus build; the ZIP test does not upgrade compatibility claims.'])
    args.report.parent.mkdir(parents=True,exist_ok=True)
    args.report.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    print(json.dumps({k:report[k] for k in ('passed','mapCount','verifiedMapImports','testedGameplayBuild','javaChecks','zipBytes','zipSha256')}))

if __name__ == '__main__':
    main()
