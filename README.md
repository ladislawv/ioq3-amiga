# ioq3
ioquake3 for Amiga OS3

A cool attempt to bring Quake3 to the Amiga Classic Platform.

## About this repository

This is **Cowcat's port of ioquake3 to AmigaOS 3 (68k)** (also WarpOS), with
changes for the PiStorm (Raspberry Pi with Emu68) and its V3D GPU. Cowcat's
port is not on GitHub; the code here is his work plus the changes below, and
the credit for the port is his.

Changes in this version (build 296, October 2026):

- **A minigl.library client build** (`build_ioq3_minigllib_wsl.sh`,
  `build_ioq3_minigllib_win.ps1`): the game linked against PiStorm3D's shared
  minigl.library 29.1 (`USE_MINIGL_LIBRARY`, `code/amiga/minigl_library_compat.h`)
  instead of a static MiniGL.
- **Paula sound fixes** (build 294): the mixer wrote stereo interleaved while
  Paula plays the buffer as two halves (wrong pitch, buzz), and buffers were
  cleared to 0x80 on a signed device (thumps) — `client/snd_mix.c`,
  `client/snd_local.h` (`dma.splitchannels`), `client/snd_dma.c`,
  `code/amiga/amiga_snd.c`.
- **An AHI sound backend** with Paula as the automatic fallback (builds
  295-296): `code/amiga/amiga_snd_ahi.c`, the `s_driver` cvar (`ahi`, the
  default, or `paula`), init logging with `s_ahilog 1`.
- Further fixes noted in the sources with their dates (renderer depth state,
  menu surfaces, polygon offset, bots at `-O0` for `be_ai_char.c`).

## The OpenGL ES build (ogles3)

Besides the MiniGL build, this tree builds Quake III with **ioquake3's
modern renderer, `renderergl2`**, on [ogles3.library](https://github.com/ladislawv/ogles3)
(OpenGL ES 3.1 on the PiStorm's V3D): per-pixel shaders, and at 640x480 about
47% faster than MiniGL (timedemo `four`, A1200 with a Pi 4: about 90 against
61.3 fps); 73 fps at 1920x1080 (67.7 with Paula sound, 64.4 with AHI).

**Download:** [`Quake3-GLES3-299.lha`](https://github.com/ladislawv/ioq3-amiga/releases/tag/build-299)
from the Releases page (the game, ogles3.library, its shader compiler and
the compiled shaders; the Quake III Arena data is not included).

- `code/renderergl2/`, `code/renderercommon/`, `code/qcommon/json.h`: upstream
  ioquake3 at commit `83a7762`, with changes in `renderergl2`: normal and
  specular mapping off by default (Quake III's data has no such maps), a
  progress bar while shaders compile on the Amiga, and the speed-ups for the
  V3D below ("Faster at 1920x1080").
- `code/amiga-gl2/`: the glimp (`amiga_glimp_gl2.c`: the OpenGL ES context,
  the 32-bit RTG screen modes, the mouse pointer), the adapter between the
  engine's and upstream's renderer interfaces (`ioq3_gl2_ref.c`), a
  compatibility header, the GL headers (types and constants only), the
  generator of the glue over the library's dispatch table (`gen_glue.py`),
  and the package's ReadMe (`ReadMe-GLES3.txt`), start script
  (`Quake3-GLES3`), and launcher with its icon (`Quake III Arena`,
  `Quake III Arena.info`: an original picture, drawn by `make_icon.py`;
  GlowIcon images for Workbench 3.2 and ARGB images for PeterK's
  icon.library).
- `build_ioq3_ogles3_wsl.sh`: builds `build_ogles3/quake3-gl2` and the three
  game modules. Needs bebbo's amiga-gcc 6.5 with clib2 and the ogles3 SDK
  (`OGLES3_SDK`, from ogles3's releases). ogles3 keeps ogles2's API names
  (`OGLES2_` tags, `ogles2_dispatch.h`), which the code uses; the script maps
  the rest with a small shim and runs `build_ioq3_ogles2_wsl.sh`.
- `package_ioq3_ogles3_wsl.sh`: makes the user package `Quake3-GLES3-<build>.lha`
  (the game, `libs/ogles3.library`, the shader compiler `libs/v3dglslc3`, the
  renderer's compiled shaders in `shaders/`, ReadMe, licences). With `dist`
  it also copies it into `release/`.

The same sources still build on [ogles2.library](https://github.com/ladislawv/ogles2)
(OpenGL ES 2.0), where this renderer started:
`OGLES2_SDK=/path/to/SDK bash build_ioq3_ogles2_wsl.sh` into `build_ogles2/`.
ogles3's development compares the two libraries with the two builds (ogles3's
`docs/GLES3_PLAN.md` §1, `tools/perf/q3cmp.sh`).

### Faster at 1920x1080 (December 2026)

Timedemo `four` on an A1200 with a Pi 4, ogles3.library 1.1, the whole demo,
sound off: **1920x1080 from 44.8 to 72.2 fps**, 640x480 from 88.3 to about 90
(there the CPU is the limit). Screenshots at frames 400 and 700 match the earlier
build.

| Change | 1920x1080 |
|---|---|
| Before | 44.8 fps |
| Dynamic lights without `discard` (`r_dlightMulti`) | 45.8 |
| Alpha test only in the stages that have one | 67.4 |
| The last frame's colour not read back (`r_discardColor`) | 72.2 |

- **Alpha test only where a stage has one.** The generic and lightall
  shaders get a `USE_ALPHA_TEST` variant, and `tr_shade.c` uses it only for
  a stage that alpha-tests. A shader that can `discard` turns the V3D's early
  depth test off for its draws, so with the test in every program every
  hidden pixel was shaded. The renderer now has 213 programs instead of 123
  (the progress bar expects 213, `amiga_glimp_gl2.c`).
- **`r_discardColor` (default 1).** A world view over the whole window
  discards the colour before it draws (`GL_EXT_discard_framebuffer`,
  `tr_backend.c`), so the GPU does not read the last frame's 8 MB back into
  its tiles. ogles3's `es32` branch (commit `6c2206a`) does this itself after
  every `aglSwapBuffers`, as phone drivers do (`EGL_BUFFER_DESTROYED`): there
  the same build makes 71.8 fps with `r_discardColor 0` (67.3 with the
  library told to keep the colour, `ENV:OGLES3/SwapPreserve 1`), and the cvar
  only matters with older libraries.
- **`r_dlightMulti` (default 1).** Dynamic light passes by a shader without
  `discard`, up to 4 lights in a pass when they never reach the same pixel
  (`tr_shade.c`, `glsl/dlight_*.glsl`). 0 draws the original pass.

### Cheaper sound mixing (December 2026, build 298)

Timedemo `four` at 1920x1080 on the same A1200: with Paula sound **from 57.9
to 67.7 fps**, with AHI from about 61 to 64.4 (73.0 with sound off).

- **Mixed three frames ahead, not ten** (`S_Update_` in `client/snd_dma.c`).
  Every frame mixes again from 50 ms ahead of the playing position
  (`s_mixPreStep`), so a new sound starts in time; the end of that window
  was about ten frame times further (the formula added a raw 0.05 and
  `sane * speed * 0.01`), so each frame mixed and wrote ten frames' worth of
  sound when one is new. It now ends three frame times past the start.
- **Silence ahead** (`S_ClearDMARange`, `client/snd_mix.c`): the DMA buffer
  is cleared up to `s_mixahead` past the mixed part, a frame's worth each
  frame, so a frame slower than the margin plays a short gap rather than
  the sound left in the buffer one length (0.74 s with Paula) earlier.
- **Paula's Chip RAM written a longword at a time** (`S_TransferSplit8`):
  four frames per write in each half of the buffer instead of a byte each;
  over the PiStorm every Chip RAM write is a bus cycle.
- The paint buffer is cleared only as far as it is mixed, not all 32 KB.

### Emu68 1.1 beta2 (December 2026)

Build 298 on the same A1200 with the Emu68 1.1 beta2 kernel, timedemo `four`
at 1920x1080, one run each:

| Sound | Emu68 1.1 beta2 | Earlier Emu68 kernel |
|---|---|---|
| Off | **75.6 fps** | 73.0 |
| Paula | **71.2** | 67.7 |
| AHI | **69.7** | 64.4 |

The slowest frame also dropped, to 45 to 53 ms from 65 to 80 ms.

### Menus

Settings that only the console reached, in the menus (`code/q3_ui`, so the
MiniGL build has them too):

- **Setup > System > Graphics: Vertical Sync** (`r_swapInterval`, applied
  with Accept, which restarts the video; full screen only).
- **Setup > System > Graphics: Screen Buffers** (`r_screenBuffers`: Single,
  Double or Triple; since build 299, with Accept too, full screen only; the
  ogles3 build alone has the row). Double and Triple draw into a hidden
  buffer that is shown at the display's refresh: no tearing, with Vertical
  Sync on or off, and at most the display's rate. They need ogles3.library
  1.2 (ogles3 release 1.0.3; older ones ignore them), which the game asks for
  (`OGLES3OpenVersion`, `gen_glue.py`), and, for flips that do not keep the
  CPU busy, VideoCore.card 2.0. Until it is changed, `r_screenBuffers` is 0:
  the library's own setting (`ENV:OGLES3/Buffers`, else one). Timedemo
  `four` at 1920x1080 on a 60 Hz display, sound off, one run each:

  | Screen Buffers | Vertical Sync off | on |
  |---|---|---|
  | Single | 71.2 fps (can tear) | 55.3 |
  | Double | 46.7 | |
  | Triple | 57.1 | 57.4 |
- **Setup > Advanced** (a new page): Show FPS (`cg_drawFPS`), Show Timer
  (`cg_drawTimer`), Lagometer (`cg_lagometer`), Show HUD (`cg_draw2D`), 3D
  HUD Icons (`cg_draw3dIcons`), Draw Gun (`cg_drawGun`), Field of View
  (`cg_fov`, 80 to 120), Shadows (`cg_shadows`, off or blob), Max FPS
  (`com_maxfps`: 30, 60, 85, 125 or unlimited) and Sound Output (`s_driver`,
  AHI or Paula, restarting the sound).
- **`com_maxfps` defaults to 0, no cap** (it was 85). A saved
  `q3config.cfg` keeps its value; Max FPS changes it.

Settings are written to `q3config.cfg` when the game quits.

**Download: [build 299 on the Releases page](https://github.com/ladislawv/ioq3-amiga/releases/tag/build-299)**
(`Quake3-GLES3-299.lha`). The same archive is in [`release/`](release/), with
`SHA256SUMS`, refreshed only when a new build is released. Build 299
(December 2026) holds the game and its modules, ogles3.library 1.2 from
ogles3 release 1.0.3 (781,800 bytes: the screen buffers), v3dglslc3 unchanged
since ogles3 release 1.0.1 (compiler id `2CD22AC8`), and the
213 programs compiled by that compiler for 640x480 and 1920x1080 (1,274
files in `shaders/`): build 298 with Screen Buffers in the menu and the
library for it. From its own drawer on the A1200, with ogles3.library 1.1
installed in `LIBS:`, build 299 took its own 1.2 and loaded all 213 programs
from `shaders/`; timedemo `four` with sound off ran at 70.7 fps at 1920x1080,
with three buffers at 57.2. While another program has 1.1 open, the game runs
with that one, and Screen Buffers does nothing (69.0 fps with Triple set). Build 298 at 1920x1080: 73.0 fps
with sound off, 67.7 with Paula sound, 64.4 with AHI (build 297: 72.0, 57.9,
61.2). Build 296, the last package on
ogles2.library (October 2026), is in the history (`Quake3-GLES2-296.lha`).

The renderer compiles its GLSL programs (109 in build 296, 213 in the current
sources); their compiled form depends on the screen size. The package ships
them for 640x480 and 1920x1080; other modes compile once at their first start
(about 90 to 110 s for build 296's programs) with the compiler in `libs/`,
into `OGLES3Cache:` when that assign exists.

## Building

The build scripts expect GCC 6.5.0b (bebbo's amiga-gcc) with clib2 and the
PiStorm3D MiniGL SDK; their paths (`D:\v3d_driver\...`, `/mnt/d/...`) are the
original build machine's and need adjusting. Every file that includes
`client/snd_local.h` must be recompiled after a change to `dma_t`.

The game needs the Quake III Arena data (`baseq3/pak*.pk3`) from a retail copy;
none is included.

## Also used by

[ogles2](https://github.com/ladislawv/ogles2) (OpenGL ES 2.0 for AmigaOS 3 on
the PiStorm's V3D) builds this engine with gl4es (`ports/ioq3`) and with
ioquake3's renderergl2 (`ports/ioq3-gl2`); ogles3 uses the renderergl2 build
to compare its library with ogles2's.

## Licence

GPL v2 or later, as id Software's Quake III Arena source and ioquake3
(`COPYING.txt`). Quake III Arena is a trademark of id Software; this project is
not affiliated with or endorsed by id Software or ZeniMax.
