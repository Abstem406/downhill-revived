# 167: Optional image effects: FXAA, colour, debanding, bloom, sun rays and speed vignette

Status: current
Checked: 2026-11-07

Started from `main` 057e272 on 2026-11-07. Merged in 1398615 (effects), 8890b33 (Spanish
labels), ae37803 (docs) and the 0.7.13 version bump. Released in 0.7.13.

## Goal and acceptance

The owner asked for a first block of optional image effects after the radial motion blur:

1. FXAA (Off / Low / High).
2. Colour grading (Natural / Vivid / Cinematic) plus saturation and contrast.
3. Debanding/dithering.
4. A better bloom.
5. Sun shafts.
6. A soft vignette that grows with the same speed as the radial blur.

Every effect must be optional in the game's own settings, and the rider, HUD and menus must stay
sharp. The effects must run in the present pass so the game logic and the 3D renderer are not
touched.

## Progress

- [x] 2026-11-07: present ABI grew from 64 to 96 bytes (`post[4]`, `post2[4]`); C header,
      `abi.rs`, `present.rs` and the C ABI probe agree.
- [x] 2026-11-07: `native.wgsl` gained FXAA, colour grading, debanding, the two-radius bloom,
      sun shafts and the speed-linked vignette.
- [x] 2026-11-07: `EFFECTS` page now has 11 rows, saved to `dhd.ini` at once.
- [x] 2026-11-07: Linux and Windows builds pass; packages and Spanish docs updated.
- [x] 2026-11-07: version bumped to 0.7.13 (`port/include/version.h`).

## Decisions

- **Present pass only.** All six effects run on the final picture, so the GS renderer, the game
  core and the Z buffer are untouched.
- **Bloom is a shader approximation.** 12 directions × 2 radii, not a real multipass. It is
  cheap and clearly better than the old 16-sample glow; a true multipass is left for a later
  phase.
- **Vignette follows the blur speed.** `effects.z` (the radial blur's source-UV speed) also
  drives the vignette's strength; the base slider is 0 % by default.
- **HUD and rider protection.** The existing left-bar, right-gauge and rider-capsule masks are
  reused by the vignette and the blur, so the HUD and the character stay clean.
- **FXAA is a light edge-aware blend.** The shader compares the luma of the centre and its four
  neighbours and blends only when the edge is strong; High uses a larger mix.
- **Defaults.** FXAA High, debanding On, bloom 30 %, vignette 35 %, sun rays Low, dynamic
  saturation/contrast On and the weather overlay On; colour Natural, saturation/contrast 100 %,
  sharpening Off; motion blur 140 %.

## Surprises

- The extra ABI fields and the larger shader cost little: with the defaults the RTX 3050 at
  2560×1440 and 5× internal resolution stays at 60 fps with ~3.9 ms of GPU; with every effect at
  its highest setting, including the rain overlay, it is still 60 fps at ~4.0 ms.
- The automated `timeout` runs can end with a native-thread SIGSEGV or a glibc heap error during
  process teardown. The same happens with the 0.7.12 binary; it is the existing shutdown race
  between `exit(0)` and the still-running render thread, not an effect regression.

## Result

`DhdrPresentRect` is 112 bytes. `post` carries saturation, contrast, vignette and deband; `post2`
carries FXAA, sun rays and the colour preset; `post3` carries the dynamic flag, the weather kind
and strength and the animation time. `host_service_post` and `host_service_post2` publish the
values and `native_present_draw` fills the uniform. `port/hle/effects_menu.c` is the `EFFECTS` page
under REVIVED SETTINGS > Graphics; every row is optional, has a one-line hint and is saved to
`dhd.ini`. `weather_state` reads the game's `D_004C26C0` weather (rain or snow) so the overlay only
appears on weather tracks; `DHD_WEATHER_TEST=1|2` forces it for tests.

Measured on the RTX 3050 test machine, 2560×1440 window, 5× internal picture, 60 fps cap:

| Setting | GPU ms/frame |
|---|---|
| Defaults (FXAA High, debanding On, bloom 30 %, vignette 35 %, sun rays Low) | ~3.9 |
| All effects at their highest (plus the rain overlay) | ~4.0 |

The release also merges the official v0.7.13 online protocol 4, so `MIN_VERSION` in
`online/server/wrangler.jsonc` is 0.7.13 and a 0.7.13 room is accepted by the official server.
The Windows packages now include `SDL3.dll`, and the nested `lang/lang` copy that earlier packages
carried was removed.
