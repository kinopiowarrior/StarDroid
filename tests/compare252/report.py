"""Create a standalone audit with two rendered WAVs and a case browser."""
import base64,io,json,sys,wave
from pathlib import Path
from record import load, summarize, here, sha

def audio(raw):
    buf=io.BytesIO()
    with wave.open(buf,'wb')as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(48000)
        wav.writeframes(base64.b64decode(raw,validate=True))
    return 'data:audio/wav;base64,'+base64.b64encode(buf.getvalue()).decode()

def report(source,target):
    if not __debug__:raise RuntimeError('Enable Python assertions')
    archive=source/'observations252.json.gz'
    doc=load(archive)
    checks=load(source/'checks252.json')
    assert checks.pop('archiveSha256')==sha(archive.read_bytes())
    assert checks==summarize(doc)
    checks['tracks']=[audio(doc['tones'][v]) for v in ('251','252')]
    checks['cases']={k:[] for k in checks['cohorts']}
    for row in doc['cases']:
        audit=row['audit']
        checks['cases'][row['suite']].append([row['case'],audit['actors'],audit['effects']['images'],
            audit['flights']['records'],row['native'][:12],row['pc'][:12]])
    checks['apk']=load(here.parents[1]/'validation/android-default252.json')['apkSha256']
    template=(here/'viewer.html').read_text()
    assert template.count('%%AUDIT252%%')==1
    payload=json.dumps(checks,separators=(',',':')).replace('<',r'\u003c')
    target.write_text(template.replace('%%AUDIT252%%',payload))
if __name__=='__main__':report(Path(sys.argv[1]),Path(sys.argv[2]))
