#!/usr/bin/env python3
"""Reproduce native engine input from the pinned source and reviewed campaign patch."""
import hashlib, json, pathlib, re, subprocess, tarfile, tempfile, shutil
ROOT = pathlib.Path(__file__).resolve().parents[1]

def extract_source_archive(archive, destination):
    """Extract only ordinary source files into a newly created directory.

    Avoid tarfile's realpath-based data filter: some managed Windows hosts
    allow reading/writing a new directory but deny querying its final path.
    Reject links and unsafe path components before creating anything instead.
    The source archive's pinned SHA-256 is also verified before this runs.
    """
    reserved = {'CON', 'PRN', 'AUX', 'NUL', 'CONIN$', 'CONOUT$'}
    reserved.update('COM' + digit for digit in '123456789')
    reserved.update('LPT' + digit for digit in '123456789')
    with tarfile.open(archive) as source:
        for member in source:
            name = member.name
            path = pathlib.PurePosixPath(name)
            if (path.is_absolute() or '\\' in name or '\0' in name
                    or any(part == '..' for part in path.parts)):
                raise ValueError('Unsafe source archive path: ' + repr(name))
            for part in path.parts:
                if (':' in part or part.endswith(('.', ' '))
                        or part.split('.')[0].upper() in reserved):
                    raise ValueError('Unsafe source archive component: ' + repr(name))
            if not path.parts:
                if member.isdir():
                    continue
                raise ValueError('Empty source archive file path')
            if not (member.isdir() or member.isfile()):
                raise ValueError('Unsupported source archive entry: ' + repr(name))
            target = destination.joinpath(*path.parts)
            if member.isdir():
                target.mkdir(parents=True, exist_ok=True)
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            with source.extractfile(member) as incoming, target.open('xb') as outgoing:
                shutil.copyfileobj(incoming, outgoing)
            target.chmod((member.mode & 0o755) | 0o600)
def normalized_patch_counts(text):
    """Repair historical hand-edited hunk counts for Git's stricter parser."""
    lines = text.splitlines(keepends=True)
    for index, line in enumerate(lines):
        match = re.match(r'^@@ -(\d+)(?:,\d+)? \+(\d+)(?:,\d+)? @@(.*?)(?:\r?\n)?$', line)
        if not match:
            continue
        old_count = new_count = 0
        for offset in range(index + 1, len(lines)):
            following = lines[offset]
            if following.startswith(('@@ ', 'diff ')):
                break
            if (following.startswith('--- ') and offset + 1 < len(lines)
                    and lines[offset + 1].startswith('+++ ')):
                break
            if following.startswith((' ', '-')):
                old_count += 1
            if following.startswith((' ', '+')):
                new_count += 1
        lines[index] = ('@@ -%s,%d +%s,%d @@%s\n'
                        % (match[1], old_count, match[2], new_count, match[3]))
    return ''.join(lines)

def apply_source_patch(directory, name):
    patch_path = ROOT / 'patches' / name
    patch_program = shutil.which('patch')
    if patch_program:
        # Preserve historical backup artifacts while newer reviewed patches
        # touch the same files; they are not new source inputs.
        backup = ['--no-backup-if-mismatch'] if name.endswith(('94.patch', '95.patch', '96.patch', '97.patch', '98.patch', '99.patch', '100.patch', '101.patch', '102.patch', '103.patch', '104.patch', '105.patch', '106.patch', '107.patch', '108.patch', '109.patch', '110.patch', '111.patch', '112.patch', '113.patch', '114.patch', '115.patch', '116.patch', '117.patch', '136.patch', '140.patch', '144.patch', '145.patch', '146.patch', '148.patch', '149.patch', '151.patch', '156.patch', '157.patch', '158.patch', '165.patch', '168.patch', '198.patch', '200.patch', '203.patch')) else []
        result = subprocess.run([patch_program, '--batch', '--forward', *backup, '-p1', '-i', str(patch_path)],
                                cwd=directory, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if result.returncode:
            print(result.stdout, flush=True)
            for rejected in directory.rglob('*.rej'):
                print(rejected.read_text(encoding='utf-8'), flush=True)
            result.check_returncode()
        return
    git_program = shutil.which('git')
    if not git_program:
        raise RuntimeError('Preparing native sources requires GNU patch or Git')
    # GNU patch tolerates two mismatched context lines. Git needs an explicit
    # one-line minimum for the same historical std::min context mismatch.
    data = normalized_patch_counts(patch_path.read_text(encoding='utf-8')).encode('utf-8')
    subprocess.run([git_program, 'apply', '--no-index', '--whitespace=nowarn', '-C1', '-p1', '-'],
                   input=data, cwd=directory, check=True, stdout=subprocess.DEVNULL)

def write(path,text):
    if not path.exists() or path.read_text()!=text:path.write_text(text)
stage = ROOT / 'native-engine'
up = json.loads((ROOT/'UPSTREAM.json').read_text())
assert hashlib.sha256((ROOT/'patches/campaign.patch').read_bytes()).hexdigest() == json.loads((ROOT/'CAMPAIGN-BUILD.json').read_text())['patchSha256']
archive = ROOT/up['source_archive']['file']
assert hashlib.sha256(archive.read_bytes()).hexdigest() == up['source_archive']['sha256']
# Reconstruct the ordered patch stack from pinned input. Later fixes may touch
# earlier patch context, so reverse-dry-run detection is no longer sufficient.
# Promote changed bytes only, keeping incremental builds fast.
from prepare_presentation import prepare as presentation
from prepare_feedback import prepare as feedback
stage.mkdir(exist_ok=True)
with tempfile.TemporaryDirectory(prefix='openbw-native-source-') as temp:
    fresh = pathlib.Path(temp)
    extract_source_archive(archive, fresh)
    for name in ('campaign.patch', 'native-gameplay.patch'):
        apply_source_patch(fresh, name)
    presentation(fresh)
    feedback(fresh)
    for name in ('native-revision.patch', 'native-missions.patch', 'native-polish33.patch', 'native-saves34.patch', 'native-campaign36.patch', 'native-finale37.patch', 'native-controls38.patch', 'native-polish39.patch', 'native-polish40.patch', 'native-polish41.patch', 'native-polish42.patch', 'native-ai43.patch', 'native-polish44.patch', 'native-ai45.patch', 'native-polish46.patch', 'native-polish54.patch', 'native-polish55.patch', 'native-polish56.patch', 'native-polish57.patch', 'native-polish58.patch', 'native-polish59.patch', 'native-upgrades1.patch', 'native-placement68.patch', 'native-scroll69.patch', 'native-polish77.patch', 'native-polish78.patch', 'native-campaign79.patch', 'native-unit-names79.patch', 'native-fog-target79.patch', 'native-ai-abilities79.patch', 'native-controls80.patch', 'native-ai-production80.patch', 'native-supply81.patch', 'native-addon-sound81.patch', 'native-replay82.patch', 'native-map-invincibility11.patch', 'native-score-names11.patch', 'native-bunker-ai11.patch', 'native-nukes11.patch', 'native-wireframes11.patch', 'native-hero-rescue11.patch', 'native-score-slots11.patch', 'native-desktop11.patch', 'native-hotkeys11.patch', 'native-assimilator11.patch', 'native-detectors11.patch', 'native-dunes11.patch', 'native-community85.patch', 'native-queen-lifetime86.patch', 'native-ums-triggers89.patch', 'native-ums-mapdata89.patch', 'native-ums-runtime89.patch', 'native-ums-replay89.patch', 'native-ums-orders89.patch', 'native-ums-save89.patch', 'native-ums-counts89.patch', 'native-ums-transmission89.patch', 'native-ums-clock89.patch', 'native-ums-card90.patch', 'native-ums-vision90.patch', 'native-ums-actions90.patch', 'native-ums-text90.patch', 'native-ums-boundary90.patch', 'native-ums-colors90.patch', 'native-ums-actions91.patch', 'native-ums-loader91.patch', 'native-ums-units92.patch', 'native-cancel-selection92.patch', 'native-ums-flow92.patch', 'native-ums-ai92.patch', 'native-mpq92.patch', 'native-ums-sprites92.patch', 'native-ums-regions92.patch', 'native-capacity93.patch', 'native-ums-ai93.patch', 'native-campaign93.patch'):
        apply_source_patch(fresh, name)
    # Preserve the exact prepared-93 baseline before applying newer fixes.
    # Reconstruct in a fresh tree so added headers and repeated preparation
    # remain deterministic. Promote only the completed tree below.
    f=fresh/'web/sandbox.h'
    write(f,f.read_text().replace('std::min(200,st.supply_available[u->owner][ri].raw_value / 2)', 'std::min<int>(200,st.supply_available[u->owner][ri].raw_value / 2)'))
    # Retry deferred creep cleanup when the engine's bounded recession pool is full.
    # Keep the dead provider alive until its remaining tiles have been queued.
    p=fresh/'bwgame.h';s=p.read_text();s=s.replace('error("update_dead_unit: fixme some creep stuff?");','if (!remove_creep_provider(u)) return;\n\t\t\tu_unset_status_flag(u, unit_t::status_flag_4000);');write(p,s)
    # Native HUD owns a fixed 128px minimap, independently of the source map size.
    p=fresh/'ui/ui.h';s=p.read_text();anchor='\t\tif (minimap_scale > 0 && minimap_scale != 1) {'
    if 'OPENBW_NATIVE_MINIMAP' not in s:s=s.replace(anchor,'\t\t// OPENBW_NATIVE_MINIMAP\n\t\tconst size_t largest = std::max(minimap_width, minimap_height);\n\t\tminimap_width = (minimap_width * 128 + largest / 2) / largest;\n\t\tminimap_height = (minimap_height * 128 + largest / 2) / largest;\n'+anchor,1)
    write(p,s)
    for name in ('native-owners94.patch', 'native-terrain94.patch', 'native-minimap94.patch', 'native-eud95.patch', 'native-eud96.patch', 'native-eud97.patch', 'native-eud98.patch', 'native-eud99.patch', 'native-eud100.patch', 'native-eud101.patch', 'native-eud102.patch', 'native-eud-sight103.patch', 'native-eud-units103.patch', 'native-eud-grp103.patch', 'native-eud-redraw103.patch', 'native-eud-allocation103.patch', 'native-eud-hallucination103.patch', 'native-eud-palette104.patch', 'native-eud-pause104.patch', 'native-eud-movement105.patch', 'native-eud-mouse105.patch', 'native-eud-gameplay105.patch', 'native-eud-repulse105.patch', 'native-eud-unitbytes105.patch', 'native-eud-memory105.patch', 'native-eud-drop105.patch', 'native-eud-noop105.patch', 'native-eud-player105.patch', 'native-eud-unitbytes-lifecycle105.patch', 'native-eud-player-ui105.patch', 'native-eud-queue105.patch', 'native-eud-pendingstatus105.patch', 'native-eud-fighter-queue105.patch', 'native-eud-wait105.patch', 'native-eud-drone105.patch', 'native-eud-queue-reservation105.patch', 'native-eud-deadunit105.patch', 'native-eud-cloak105.patch', 'native-eud-command105.patch', 'native-eud-command-resume105.patch', 'native-eud-deadmovement105.patch', 'native-eud-image105.patch', 'native-eud-image-empty105.patch', 'native-eud-image-save105.patch', 'native-eud-camera105.patch', 'native-eud-selection105.patch', 'native-eud-client105.patch', 'native-eud-client-lan105.patch', 'native-eud-location105.patch', 'native-eud-beacon105.patch', 'native-eud-placement105.patch', 'native-eud-text106.patch', 'native-eud-status108.patch', 'native-eud-commands108.patch', 'native-eud-graphics108.patch', 'native-eud-options109.patch', 'native-eud-repulse-layout109.patch', 'native-eud-wireframe109.patch', 'native-eud-ai109.patch', 'native-eud-ai-debug109.patch', 'native-eud-common109.patch', 'native-eud-shield-rate109.patch', 'native-eud-hotkeys109.patch', 'native-terrain110.patch', 'native-terrain110-fullgate.patch', 'native-terrain110-render-scope.patch', 'native-eud-commands110.patch', 'native-eud-flags110.patch', 'native-ums-bring110.patch', 'native-static-vector110.patch', 'native-ums-buttons111.patch', 'native-ums-powerups111.patch', 'native-ums-ctf111.patch', 'native-ums-ai111.patch', 'native-ums-triggerflow111.patch', 'native-ums-result-input111.patch', 'native-ums-cinematic111.patch', 'native-ums-center111.patch', 'native-ai-difficulty112.patch', 'native-ums-requests112.patch', 'native-ums-regions112.patch', 'native-ums-accounting112.patch', 'native-ums-presentation112.patch', 'native-gameplay113.patch', 'native-prerequisites113.patch', 'native-match-options113.patch', 'native-ui113.patch', 'native-campaign-buttons114.patch', 'native-ai-stall115.patch', 'native-fog115.patch', 'native-cjk116.patch', 'native-score-difficulty117.patch', 'native-transports117.patch', 'native-expansion117.patch', 'native-selection121.patch', 'native-traps122.patch', 'native-medic122.patch', 'native-command-census123.patch', 'native-hd2-bodies.patch', 'native-hd2-compositor.patch', 'native-hd2-expanded.patch', 'native-group-casting125.patch', 'native-training-queue125.patch', 'native-tank-ready125.patch', 'native-hd2-all126.patch', 'native-hd2-terrain126.patch', 'native-terrainambient127.patch', 'native-hd2-lighting127.patch', 'native-hd2-cache130.patch', 'native-hd2-presentation131.patch', 'native-gpu132.patch', 'native-hd2-memory133.patch', 'native-neutral-touch134.patch', 'native-placement136.patch', 'native-unit-status136.patch', 'native-campaign-defence137.patch', 'native-ai140.patch', 'native-vx4ex140.patch', 'native-campaign-portraits144.patch', 'native-selection145.patch', 'native-mpq-single-unit146.patch', 'native-selection-voice148.patch', 'native-content-languages149.patch', 'native-abilities151.patch', 'native-audio151.patch', 'native-diplomacy151.patch', 'native-placement156.patch', 'native-placement157.patch', 'native-stars157.patch', 'native-ai158.patch', 'native-placement158.patch', 'native-stars158.patch', 'native-observer159.patch', 'native-core159.patch', 'native-async159.patch', 'native-replays159.patch', 'native-ai160.patch', 'native-ai161.patch', 'native-stars162.patch', 'native-observer-results163.patch'):
        apply_source_patch(fresh, name)
    apply_source_patch(fresh, 'native-render165.patch')
    apply_source_patch(fresh, 'native-eud168.patch')
    apply_source_patch(fresh, 'native-match-end169.patch')
    apply_source_patch(fresh, 'native-eud169.patch')
    apply_source_patch(fresh, 'native-eud171.patch')
    apply_source_patch(fresh, 'native-classic-gpu169.patch')
    apply_source_patch(fresh, 'native-player-removal174.patch')
    apply_source_patch(fresh, 'native-hd-effects179.patch')
    apply_source_patch(fresh, 'native-webfix180.patch')
    apply_source_patch(fresh, 'native-larva183.patch')
    apply_source_patch(fresh, 'native-spore183.patch')
    apply_source_patch(fresh, 'native-fog-shadow184.patch')
    apply_source_patch(fresh, 'native-burrow-shadow198.patch')
    apply_source_patch(fresh, 'native-gameplay193.patch')
    apply_source_patch(fresh, 'native-gameplay194.patch')
    apply_source_patch(fresh, 'native-backlog195.patch')
    apply_source_patch(fresh, 'native-trigger-opponents196.patch')
    apply_source_patch(fresh, 'native-rules197.patch')
    apply_source_patch(fresh, 'native-movement-scripts197.patch')
    apply_source_patch(fresh, 'native-map-data197.patch')
    apply_source_patch(fresh, 'native-map-strings197.patch')
    apply_source_patch(fresh, 'native-observed-buildings197.patch')
    apply_source_patch(fresh, 'native-compatibility-rules198.patch')
    apply_source_patch(fresh, 'native-eud-context198.patch')
    apply_source_patch(fresh, 'native-status-panel198.patch')
    apply_source_patch(fresh, 'native-hd-upload-slice198.patch')
    apply_source_patch(fresh, 'native-foliage-resources198.patch')
    apply_source_patch(fresh, 'native-fog-level-filter198.patch')
    apply_source_patch(fresh, 'native-landing-orders200.patch')
    apply_source_patch(fresh, 'native-upgrade-audio200.patch')
    apply_source_patch(fresh, 'native-landing-depth200.patch')
    apply_source_patch(fresh, 'native-retail-seed200.patch')
    apply_source_patch(fresh, 'native-chat-color203.patch')
    apply_source_patch(fresh, 'native-retail-morph203.patch')
    apply_source_patch(fresh, 'native-room-observer204.patch')
    apply_source_patch(fresh, 'native-rule-hooks204.patch')
    apply_source_patch(fresh, 'native-ai207.patch')
    apply_source_patch(fresh, 'native-campaign-areas208.patch')
    apply_source_patch(fresh, 'native-melee-starts210.patch')
    apply_source_patch(fresh, 'native-cloak-refraction210.patch')
    apply_source_patch(fresh, 'native-unit-commands210.patch')
    apply_source_patch(fresh, 'native-world-visual210.patch')
    apply_source_patch(fresh, 'native-scripted-cloak210.patch')
    apply_source_patch(fresh, 'native-crowd-path210.patch')
    apply_source_patch(fresh, 'native-morphing-larva214.patch')
    apply_source_patch(fresh, 'native-classic-nexus215.patch')
    apply_source_patch(fresh, 'native-command-cards215.patch')
    apply_source_patch(fresh, 'native-protoss-cards215.patch')
    apply_source_patch(fresh, 'native-terran-cards215.patch')
    apply_source_patch(fresh, 'native-zerg-cards215.patch')
    apply_source_patch(fresh, 'native-area-selection216.patch')
    apply_source_patch(fresh, 'native-doodad-fog216.patch')
    apply_source_patch(fresh, 'native-group-selection216.patch')
    apply_source_patch(fresh, 'native-ai-compat217.patch')
    apply_source_patch(fresh, 'native-terran-ai217.patch')
    apply_source_patch(fresh, 'native-zerg-ai217.patch')
    apply_source_patch(fresh, 'native-hard-campaign217.patch')
    apply_source_patch(fresh, 'native-campaign-voice-mute219.patch')
    apply_source_patch(fresh, 'native-command-cards220.patch')
    apply_source_patch(fresh, 'native-combat-campaign-sound221.patch')
    apply_source_patch(fresh, 'native-retail-parity222.patch')
    apply_source_patch(fresh, 'native-retail-parity223.patch')
    apply_source_patch(fresh, 'native-retail-parity224.patch')
    apply_source_patch(fresh, 'native-retail-parity225.patch')
    apply_source_patch(fresh, 'native-retail-parity226.patch')
    apply_source_patch(fresh, 'native-retail-parity227.patch')
    apply_source_patch(fresh, 'native-retail-parity228.patch')
    apply_source_patch(fresh, 'native-retail-parity229.patch')
    apply_source_patch(fresh, 'native-retail-parity230.patch')
    apply_source_patch(fresh, 'native-retail-parity231.patch')
    apply_source_patch(fresh, 'native-retail-parity232.patch')
    apply_source_patch(fresh, 'native-retail-parity233.patch')
    apply_source_patch(fresh, 'native-retail-parity234.patch')
    apply_source_patch(fresh, 'native-retail-parity235.patch')
    apply_source_patch(fresh, 'native-retail-parity236.patch')
    apply_source_patch(fresh, 'native-retail-parity237.patch')
    apply_source_patch(fresh, 'native-retail-parity238.patch')
    apply_source_patch(fresh, 'native-retail-parity239.patch')
    apply_source_patch(fresh, 'native-retail-parity240.patch')
    apply_source_patch(fresh, 'native-retail-parity241.patch')
    apply_source_patch(fresh, 'native-retail-parity242.patch')
    apply_source_patch(fresh, 'native-retail-parity243.patch')
    apply_source_patch(fresh, 'native-retail-parity244.patch')
    apply_source_patch(fresh, 'native-retail-parity245.patch')
    apply_source_patch(fresh, 'native-retail-parity246.patch')
    apply_source_patch(fresh, 'native-retail-parity247.patch')
    apply_source_patch(fresh, 'native-retail-parity248.patch')
    apply_source_patch(fresh, 'native-retail-parity249.patch')
    apply_source_patch(fresh, 'native-retail-parity250.patch')
    apply_source_patch(fresh, 'native-retail-parity251.patch')
    apply_source_patch(fresh, 'native-presentation252.patch')
    apply_source_patch(fresh, 'native-campaign-attacks253.patch')
    apply_source_patch(fresh, 'native-campaign-orders254.patch')
    apply_source_patch(fresh, 'native-campaign-normal255.patch')
    apply_source_patch(fresh, 'native-campaign-normal256.patch')
    apply_source_patch(fresh, 'native-campaign-transport257.patch')
    apply_source_patch(fresh, 'native-campaign-defence258.patch')
    apply_source_patch(fresh, 'native-scenery-fog260.patch')
    apply_source_patch(fresh, 'native-terrain-edges261.patch')
    apply_source_patch(fresh, 'native-supply-hud262.patch')
    apply_source_patch(fresh, 'native-minimap-sweep.patch')
    for header in (ROOT/'native/rules').glob('*.h'):
        shutil.copyfile(header, fresh/header.name)
    for source in fresh.rglob('*'):
        if not source.is_file(): continue
        target = stage / source.relative_to(fresh)
        if not target.exists() or target.read_bytes() != source.read_bytes():
            target.parent.mkdir(parents=True, exist_ok=True)
            shutil.copyfile(source,target)
# Native builds retain the same entry points but use real pointers and exceptions.
out=ROOT/'native/generated';out.mkdir(parents=True,exist_ok=True)
for name in ['wasm_main.cpp','wasm_backend.cpp']:
    text=(stage/'web'/name).read_text()
    text=re.sub(r'__attribute__\(\(import_module\("env"\), import_name\("[^"]+"\)\)\)', '', text)
    text=text.replace('__attribute__((export_name(#name))) ', '')
    text=text.replace('fprintf(stderr, "openbw fatal: %s\\n", str.c_str()); abort();','throw std::runtime_error(str.c_str());')
    write(out/name,text)
print('Native engine source prepared')
