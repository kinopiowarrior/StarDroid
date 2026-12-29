# StarDroid 1.9.27 source fixes for issues #19 and #20

This patch applies to the published StarDroid 1.9.27 source archive, build 208. Download the [source patch](StarDroid-1.9.27-issues-19-20.patch) and [StarDroid-1.9.27-source.zip](https://github.com/kinopiowarrior/StarDroid/releases/download/v1.9.27/StarDroid-1.9.27-source.zip).

## Apply the patch

From a directory containing the source ZIP and `StarDroid-1.9.27-issues-19-20.patch`, run

```sh
echo '627fc1195e3a6dd046d1f4a596b0387df58c14ca9c00f306369dec199cb8ddcb  StarDroid-1.9.27-source.zip' | sha256sum --check
unzip -q StarDroid-1.9.27-source.zip
cd StarDroid-1.9.27
git apply --whitespace=nowarn --check ../StarDroid-1.9.27-issues-19-20.patch
git apply --whitespace=nowarn ../StarDroid-1.9.27-issues-19-20.patch
python3 scripts/prepare_native.py
```

To build an Android package with these changes, follow `BUILD-1.9.27.txt`, including its native rebuild step.

## Russian campaign loading and mission order

If an imported campaign map reports a missing required section, StarDroid rebuilds its temporary map once. If that fails, it can open the same mission from an intact original or another localized copy bound to that original. If every available copy lacks the required data, the message identifies the mission and missing section. Re-import that mission from an intact installation in that case.

The mission selector now looks up translated titles by their authored IDs, even when a language pack stores the rows in a different order. Campaign progression accepts the stock alternate routes and the Brood War secret mission. It checks the next stage before following a map-supplied mission path.

Tests covered original Russian Protoss missions 6 and 7, an incomplete localized projection of mission 7, a stale temporary map, and an installation with no intact copy. The stock progression suite exercised 442 cases. The issue reporter’s specific installation was unavailable.

## Crowded battles

Short-path searches use an index to look up positions already visited. The same candidates enter the queue in the same order. On GPUs that support coherent framebuffer fetch, the renderer can read the current pixel while it draws unit shadows and other destination-dependent effects. Other GPUs retain the existing copy path. Classic mode also reuses the uploaded shadow palette across units.

To compare the old and new simulation locally, pass the directory containing your original `StarDat.mpq`, `BrooDat.mpq` and `patch_rt.mpq`. The test runs both engines and checks every frame in six battles and marches.

```sh
python3 tests/run_crowd210.py /path/to/classic-files
```

The GPU test compares the rendered frames from both Classic and HD at 16, 128 and 320 units. It requires a C++17 compiler, EGL and GLES headers, Mesa, the original MPQs and a StarDroid-imported HD sprite pack. Supply a second, unmodified copy of the release for the comparison.

```sh
python3 tests/run_gpu_crowd210.py \
  --mpq-dir /path/to/classic-files \
  --pack /path/to/imported-hd-pack \
  --gles-include /path/to/include \
  --baseline /path/to/clean/StarDroid-1.9.27 \
  --report crowd-render.json
```

At 320 units, testing on Mesa with coherent framebuffer fetch reduced framebuffer copies per frame from 320 to zero in Classic and from 641 to one in HD. The old renderer, the new renderer and the fallback produced identical frame hashes. All 1,420 simulation frames also matched across the six movement scenarios. Actual frame times depend on the device.
