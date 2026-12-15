# Underworks floor materials

**Keep the procedural baselines for further study.** On worn bronze, generated patina breaks into square patches that compete with the orange arrows. On damp masonry, the generated wet patches catch more glare across the charge lane. The procedural stone gives the clearest warnings under [Underworks amber lighting](art-direction.md). Even the original bronze needs a check under bright reflections before use on a combat floor.

This was an offline experiment on 2026-12-15 UTC. No game assets, Unreal materials or combat cues changed. The [asset catalog](assets.md#external-prop-experiments) and [prop workflow](prop-pipeline.md) describe the storage and approval boundary.

## Reading the warnings

Open `Comparison.html` in the external evidence folder below. Compare **50° · floor cues** with the clear floor and then the glare test. The left column uses original fields and the right uses generated fields. Each view spans 4.8 m. The local sketches follow [The Sump](sump.md) with orange rails and arrows, a violet edge and a white timing ring projected at 0.766 depth. They use fixed colors and opacity on an empty floor. Character overlap, motion and player recognition remain untested.

The table shows the **percentage of arrow pixels / violet edge pixels with low contrast**. Smaller is better. For every marked pixel we compared its luminance with the same pixel on the clear floor, using (lighter + 0.05) / (darker + 0.05) in linear light. A ratio below 1.5 flags weak separation for inspection. This diagnostic ignores hue and shape and sets no gameplay pass mark.

| Surface and wear | Neutral | Amber | Neutral glare | Amber glare |
| --- | ---: | ---: | ---: | ---: |
| Bronze, procedural | 41.9 / 75.7 | 15.6 / 66.6 | 23.2 / 19.6 | 62.5 / 18.1 |
| Bronze, generated | 54.4 / 72.9 | 30.3 / 64.2 | 39.1 / 22.1 | 67.8 / 21.7 |
| Masonry, procedural | 0.7 / 41.5 | 0.1 / 3.8 | 16.1 / 67.4 | 9.4 / 29.7 |
| Masonry, generated | 1.6 / 36.2 | 0.6 / 5.5 | 33.1 / 65.6 | 22.3 / 34.2 |

- **Bronze.** The violet circle stays identifiable by hue and the white inner ring, even where its luminance matches the metal. Under amber glare, sections of the orange arrowheads disappear into gold on both surfaces. Generated wear nearly doubles the weak arrow area under ordinary amber. Reject it.
- **Masonry.** Both warnings read clearly in ordinary amber. The generated stone slightly improves the violet edge under neutral light, but the bright wet spots break up the arrows in both glare views. Keep the procedural version and check the violet edge under neutral reflections.

## Tile and light inspection

The local CPU renderer uses a GGX reflection model with fixed exposure, a 47° light elevation for the game view and two azimuths, one near mirror reflection and one offset by 0.55 radians. Switch illuminants in **4 × 4 tiles** to inspect 6.4 m squares. In **Moving light**, play or scrub 24 positions at 26° elevation. Compare opposite directions with **Base color**.

- The same four plates and staggered stone joints repeat every 1.6 m. Large green islands give away the original bronze repeat. The generated bronze adds short vertical streaks across the brushed grain. The generated masonry shows a fine grid in its cloudy patches. Neither candidate conceals the repeat.
- No extra cut appeared at a wrap. Mean absolute base-color steps across the generated tiles' left/right and top/bottom joins were 2.28 and 1.96 byte levels for bronze, 3.16 and 1.39 for stone. Each was below the corresponding 95th percentile of internal line steps. The bronze normal changes sharply at the wrap because it crosses a groove. Its steps of 9.57 and 9.86 match the center groove's 9.71 and 9.74 to within 0.2 levels.
- The lit sides of raised fasteners and recessed edges swap as the light crosses. Neither set showed reversed relief or a fixed directional shadow. Dark seams, oxide and damp stains stay in the base color by design.

## How the tiles were made

All four tiles cover 1.6 × 1.6 m at 512 × 512 texels. The same local recipe fixes 80 cm bronze plates, fasteners and 40 cm stone courses. **Only surface wear was generated.** This isolates its effect at the same physical scale. A single training swatch and sample per material limit the conclusion.

1. `fields.py` makes original periodic noise swatches with seeds 5254 (bronze) and 5255 (masonry). Their linear RGB8 channels store oxide or moisture coverage, surface relief and grain. These two metadata-free PNGs and fresh experiment code were the only uploads. Project art, structural controls and all renders stayed local.
2. `train.py` uses [PSGAN in FAMOS at e6872853](https://github.com/zalandoresearch/famos/tree/e6872853f8f3e599fdca82420a8446b4e72ead68). The [MIT license](https://github.com/zalandoresearch/famos/blob/e6872853f8f3e599fdca82420a8446b4e72ead68/LICENSE) permits adaptation with the notice retained in `source/LICENSE`. We verified the network source hash and used its generator and discriminator with a new training loop. Each model trained from scratch for 1,000 steps on wrapped crops, seeds 711 and 712 respectively. A circular latent border and a 16 px output crop give a repeating sample. No pretrained weights or third-party imagery entered training. Generated work still needs review before use.
3. `maps.py` applies the same conversion to each original and each raw model output. **Base** is sRGB RGB8, mixing worn bronze with green oxide or darkening gray stone with moisture. **Normal** is linear RGB8 tangent space, +X right, +Y down, +Z outward, from wrapped height differences at 3.125 mm per texel. Filtered relief includes the local bevels and fasteners. **Roughness** is linear R8, higher over oxide and lower over damp patches. **Metalness** is linear R8, exposed alloy only, zero on stone.

Each candidate and each baseline costs **2 MiB** for RGB8 + RGB8 + R8 + R8, about 2.67 MiB with a full mip chain, before packing, compression or GPU alignment. These are estimates. Manual cleanup was **0 minutes each**. We assessed the visible defects as delivered. Automated conversion on an M5 Max took 0.054 s for generated bronze and 0.064 s for generated masonry, excluding recipe development and rendering.

## Compute and recovery

One standard Colab T4 ran for 51 seconds from creation request through stop. The displayed rate went from 0 to 1.32 to 0 units/hour. Estimated use was **0.019 units** (51 × 1.32 / 3,600). The immediate balance read 359.61 before and after. Account totals can lag or include concurrent work. No purchase, new grant or Drive mount was needed. The bounded launcher installed its stop trap before creation and selected only its unique session. The session list was empty before and immediately after.

Under the DCC artifact root, restore `underworks-material-study/flo-5254` or the independent SamsungDev copy `Backups/dev/DCC/underworks-material-study/flo-5254-v1`. The SHA-256 of `SHA256SUMS` is `173f52f438c8a577c298f73bfe218605f54f6d036e1fe3d55dabb8dd15a58b7c`. Keep the full folder together. It includes the swatches, raw fields, trained generators, maps, licenses, local wheels, scripts, usage record and review sheet. See `training.json` for model and input hashes and versions, `pack-time.txt` for conversion times and `review/metrics.json` for all measurements.

From a clean copy with Apple silicon macOS 14+, uv and CPython 3.12.12 installed, run offline with SamsungDev mounted.

```bash
shasum -a 256 SHA256SUMS
shasum -a 256 -c SHA256SUMS
export SCR="$(mktemp -d /Volumes/SamsungDev/AgentScratch/DCC/flo5254-restore.XXXXXXXX)"
bash restore.sh
open "$SCR/replay/Comparison.html"
```

On 2026-12-15 UTC a clean restore from the second disk verified all 278 files. Starting with the retained maps, the offline replay matched all 250 checks (16 maps, 232 images, metrics and sheet). A separate rebuild from seeds and raw outputs matched both swatches and all 16 maps. We inspected the restored masonry cue view. Neither check runs training or needs Colab.
