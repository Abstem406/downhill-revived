# 167: The radial motion blur and the speed vignette

Status: current
Checked: 2026-11-07

Started from `main` 057e272 on 2026-11-07. Merged in 1398615 (the first effects block),
e87431e (stronger effects), c761d77 (HUD mask), c7de732 (hints), 3110d18 (short hints) and the
simplification commit that removed the extra effects. Released in 0.7.13.

## Goal and acceptance

The owner asked for optional image effects after the radial motion blur. After trying the first
block (FXAA, colour grading, saturation/contrast, debanding, bloom, sun rays, a weather overlay
and speed-linked colour) the owner found the cost too high and asked to keep **the radial motion blur, a speed-linked
saturation and the vignette**, with smoother changes, 0–200 % sliders and the vignette covering
the HUD.

## Progress

- [x] 2026-11-07: present ABI extended to 112 bytes (`post`, `post2`, `post3`); C header,
      `abi.rs`, `present.rs` and the C ABI probe agree.
- [x] 2026-11-07: `native.wgsl` does the 8-sample radial blur and the speed vignette only.
- [x] 2026-11-07: `EFFECTS` has four rows: motion blur (0–200 %), sharp area (50–150 %),
      saturation (0–200 %) and vignette (0–200 %), each with a one-line hint.
- [x] 2026-11-07: Linux and Windows builds pass; packages and Spanish docs updated.
- [x] 2026-11-07: version 0.7.13 and the official protocol 4 online merge.

## Decisions

- **Three effects.** The extra blocks were removed from the shader and the menu. The present
  pass is the radial blur, the rider/side-HUD masks, the speed-linked saturation and the vignette.
- **The vignette and saturation follow the raw speed.** `post3.w` carries `motion_speed * 0.009`
  before the blur amount; setting the blur to 0 % does not turn them off. The C side smooths that
  speed in time (about 0.17 s, the same at 60 and 144 fps), so neither snaps on or off. The shader
  uses `smoothstep(0.0, 0.03, vignette_speed)`; the saturation is `1 + (slider - 1) * speed01`.
  There is no vignette or extra saturation when the bike is stopped.
- **The blur keeps the HUD sharp; the vignette covers it.** The blur uses the left bar and the
  right gauge as a mask; the top and bottom of the picture blur. The vignette deliberately applies to the
  whole picture, HUD included, so no part of the screen is skipped.
- **The blur is 8 samples.** Twelve samples cost more for a small visual gain; eight keeps the
  motion blur smooth at 60 fps.
- **Defaults.** Motion blur 140 %, sharp area 100 %, vignette 70 %.

## Surprises

- The first block cost little on the RTX 3050 (about 0.1–0.2 ms over the blur) but the owner's
  machine felt it; the simplified pass is back to the blur's own cost.
- The ABI can keep `post2`/`post3` for future use; only `post.z` and `post3.w` are read now.

## Result

`DhdrPresentRect` is 112 bytes. `post.x` is the saturation, `post.z` the vignette strength and `post3.w` the
smoothed speed they follow. `host_service_post2(vignette_speed)` publishes it and `native_present_draw`
fills the uniform. `port/hle/effects_menu.c` has the four rows under REVIVED SETTINGS >
Graphics; each is optional, has a hint and is saved to `dhd.ini`.

Measured on the RTX 3050 test machine, 2560×1440 window, 5× internal picture, 60 fps cap:

| Setting | GPU ms/frame |
|---|---|
| Motion blur 140 %, saturation 100 %, vignette 70 % | ~3.7 |

The release also merges the official v0.7.13 online protocol 4, so `MIN_VERSION` in
`online/server/wrangler.jsonc` is 0.7.13 and a 0.7.13 room is accepted by the official server.
The Windows packages now include `SDL3.dll`, and the nested `lang/lang` copy that earlier
packages carried was removed.
