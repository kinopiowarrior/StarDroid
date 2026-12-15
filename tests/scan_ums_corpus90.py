#!/usr/bin/env python3
"""Download pinned, hash-checked UMS tests and inventory their actual CHK features.

The archived maps are test inputs only. This script never stages them into an
APK or source distribution. A feature's presence is not a playability result.
"""
from pathlib import Path
import argparse, collections, concurrent.futures, hashlib, json, re, struct, subprocess, urllib.request

ROOT = Path(__file__).resolve().parents[1]

def digest(data):
    return hashlib.sha256(data).hexdigest()

def sections(data):
    result = collections.defaultdict(list)
    p, visited = 0, set()
    while p + 8 <= len(data) and p not in visited:
        if len(visited) >= 262144:
            raise ValueError('Too many sections')
        visited.add(p)
        tag = data[p:p+4].decode('ascii', 'replace')
        size = struct.unpack_from('<i', data, p+4)[0]
        end = p + 8 + size
        if not 0 <= end <= len(data):
            break
        if size >= 0:
            result[tag].append(data[p+8:end])
        p = end
    return result

def strings(sec):
    wide = bool(sec.get('STRx')) and (not sec.get('STR ') or struct.unpack_from('<H', sec.get('VER ', [b'\0\0'])[-1])[0] >= 206)
    table = sec.get('STRx' if wide else 'STR ', [b''])[-1]
    word, fmt = (4, '<I') if wide else (2, '<H')
    if len(table) < word:
        return ['']
    n = min(struct.unpack_from(fmt, table)[0], len(table)//word-1)
    result = ['']
    for i in range(n):
        p = struct.unpack_from(fmt, table, (i+1)*word)[0]
        end = table.find(b'\0', p) if p < len(table) else -1
        raw = table[p:end if end >= 0 else len(table)]
        try:
            text = raw.decode('utf-8')
        except UnicodeDecodeError:
            text = raw.decode('windows-1252', 'replace')
        result.append(text)
    return result

def inspect(data):
    sec = sections(data)
    text = strings(sec)
    clean = lambda s: ''.join(c for c in s if c >= ' ' or c in '\n\t')
    used = lambda index: clean(text[index]) if index < len(text) else ''
    conditions, actions, scripts = collections.Counter(), collections.Counter(), collections.Counter()
    display, refresh, vision_off, vision_on = 0, 0, 0, 0
    trigger_count, active = 0, 0
    for block in sec['TRIG']:
        if len(block) % 2400:
            raise ValueError('Truncated trigger record')
        for p in range(0, len(block), 2400):
            t = block[p:p+2400]
            trigger_count += 1
            if struct.unpack_from('<I', t, 2368)[0] & 8 or not any(t[2372:2400]):
                continue
            active += 1
            for i in range(16):
                c = t[20*i:20*i+20]
                if c[15] and not c[17] & 2:
                    conditions[c[15]] += 1
            preserve = any(t[320+32*i+26] == 3 and not t[320+32*i+28] & 2 for i in range(64))
            for i in range(64):
                a = t[320+32*i:352+32*i]
                if not a[26] or a[28] & 2:
                    continue
                actions[a[26]] += 1
                if a[26] == 9:
                    display += 1
                    refresh += int(preserve)
                if a[26] in (15, 16):
                    script = a[20:24].decode('ascii', 'replace')
                    scripts[script] += 1
                    vision_on += int(bool(re.fullmatch(r'\+Vi[0-7]', script)))
                    vision_off += int(bool(re.fullmatch(r'-Vi[0-7]', script)))
    names = []
    unit_settings = sec.get('UNIx', sec.get('UNIS', [b'']))[-1]
    if len(unit_settings) >= 3648:
        for unit in range(228):
            index = struct.unpack_from('<H', unit_settings, 3192+2*unit)[0]
            if unit_settings[unit] == 0 and index:
                names.append({'unitId': unit, 'name': used(index)})
    placed = collections.Counter()
    for block in sec['UNIT']:
        for p in range(0, len(block)-35, 36):
            placed[struct.unpack_from('<H', block, p+8)[0]] += 1
    sprp = sec.get('SPRP', [b'\0\0\0\0'])[-1]
    title = used(struct.unpack_from('<H', sprp)[0]) if len(sprp)>=2 else ''
    credits = [clean(s)[:400] for s in text if re.search(r'(created|made|map) by|author:|original map by', clean(s), re.I)]
    return {'title':title, 'triggerCount':trigger_count, 'activeTriggerCount':active,
            'conditions':dict(sorted(conditions.items())), 'actions':dict(sorted(actions.items())),
            'aiScripts':dict(sorted(scripts.items())), 'visionOnActions':vision_on,
            'visionOffActions':vision_off, 'displayTextActions':display,
            'preservedDisplayTextActions':refresh, 'customUnitNameCount':len(names),
            'customUnitNames':names, 'placedCarriers':placed[72]+placed[82],
            'placedInterceptors':placed[73], 'mapCreditStrings':credits[:8],
            'featurePresenceOnly':True}

def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--download', action='store_true', help='Fetch pinned missing map archives')
    parser.add_argument('--corpus-dir', type=Path, default=ROOT/'build-native/ums90-maps')
    args = parser.parse_args()
    manifest = json.loads((ROOT/'tests/ums_corpus90_sources.json').read_text())
    base = args.corpus_dir.resolve()
    (base/'maps').mkdir(parents=True, exist_ok=True)
    (base/'chk').mkdir(exist_ok=True)
    extractor = base/'extract-map'
    if not extractor.exists():
        subprocess.run(['g++','-std=c++17','-O1','-I',str(ROOT/'native-engine'),
                        str(ROOT/'tests/native_mission_extract.cpp'),'-o',str(extractor)],check=True)
    def read(item):
        path=base/'maps'/item['filename']
        if not path.exists():
            if not args.download:
                raise FileNotFoundError(str(path)+' (use --download)')
            with urllib.request.urlopen(item['downloadUrl'], timeout=60) as response:
                data=response.read(64*1024*1024+1)
            if digest(data)!=item['sha256']:
                raise ValueError('Downloaded checksum mismatch: '+item['filename'])
            path.write_bytes(data)
        archive=path.read_bytes()
        if digest(archive)!=item['sha256']:
            raise ValueError('Archive checksum mismatch: '+item['filename'])
        blob=hashlib.sha1(b'blob '+str(len(archive)).encode()+b'\0'+archive).hexdigest()
        if blob!=item['gitBlobSha']:
            raise ValueError('Pinned Git blob mismatch: '+item['filename'])
        target=base/'chk'/(item['filename']+'.chk')
        subprocess.run([str(extractor),str(path),'staredit/scenario.chk',str(target)],check=True,capture_output=True)
        chk=target.read_bytes()
        return dict(item, chkSha256=digest(chk), chkBytes=len(chk), features=inspect(chk))
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool:
        results=list(pool.map(read,manifest['maps']))
    assert len({x['sha256'] for x in results})==len(results), 'Duplicate map archives'
    report={'mapCount':len(results),'scope':'Unchanged MPQ extraction and actual CHK feature inventory; not a playthrough',
            'repository':manifest['repository'],'revision':manifest['revision'],'maps':results}
    (ROOT/'validation/ums-corpus-features90.json').write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n')
    # Adapter for the existing native corpus runner. Absolute input paths stay local.
    native={'maps':[dict(filename=x['filename'],sha256=x['sha256'],source_url=x['sourceUrl'],
                        local_path=str(base/'maps'/x['filename'])) for x in results]}
    (base/'native-corpus.json').write_text(json.dumps(native,indent=2)+'\n')
    print(json.dumps({'maps':len(results),'withCustomNames':sum(x['features']['customUnitNameCount']>0 for x in results),
                      'withVisionOff':sum(x['features']['visionOffActions']>0 for x in results),
                      'withPreservedText':sum(x['features']['preservedDisplayTextActions']>0 for x in results),
                      'withPlacedCarriers':sum(x['features']['placedCarriers']>0 for x in results)}))

if __name__ == '__main__':
    main()
