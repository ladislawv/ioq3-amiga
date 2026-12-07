Quake III Arena with ioquake3's renderergl2 on OpenGL ES 3, for AmigaOS 3
=========================================================================

Quake III Arena for 68k AmigaOS 3 on a PiStorm, drawn by the Raspberry Pi
4's GPU through ogles3.library (OpenGL ES 3.1): ioquake3's modern renderer
(renderergl2) with per-pixel shaders, in place of MiniGL. Timedemo "four"
on an A1200 with a Pi 4 and ogles3.library 1.1, sound off: 90 fps at
640 x 480 (the MiniGL build: 61.3) and 73 fps at 1920 x 1080 (68 with
Paula sound, 64 with AHI). With the Emu68 1.1 beta2 kernel, 1920 x 1080:
75.6 fps with sound off, 71.2 with Paula sound, 69.7 with AHI.

The engine is Cowcat's AmigaOS 3 port of ioquake3 with the PiStorm changes;
see github.com/ladislawv/ioq3-amiga.

Needs
-----
- An Amiga with a PiStorm and a Raspberry Pi 4B or CM4, Emu68
- AmigaOS 3.x with Picasso96 or CyberGraphX, a 32-bit RTG screen mode
- Quake III Arena's data from a retail copy (baseq3/pak0.pk3 to pak8.pk3,
  with the point release). None is included.

Installing
----------
Copy everything in this drawer into your Quake III Arena directory (the one
that holds baseq3/), so that quake3-gl2, libs/ and shaders/ are beside
baseq3/ and the three .dll files land in baseq3/.

Nothing else needs installing: ogles3.library and its shader compiler
(v3dglslc3) are in libs/ here, and the renderer's shaders come compiled in
shaders/ for 640 x 480 and 1920 x 1080. If ogles3.library 1.2 or newer is
installed in LIBS:, that one is used; an older one there is passed over for
the one in libs/ (unless another program is using it at that moment).

Playing
-------
Double-click the Quake III Arena icon. The game starts full screen in the
screen mode set in the menus (640 x 480 at the first start).

From a Shell, in the Quake III Arena directory:

  quake3-gl2 +set r_fullscreen 1 +set r_mode 3

or start the Quake3-GLES3 script there (Execute Quake3-GLES3). The video
menu offers every 32-bit RTG mode of 640 x 480 or more; 1920 x 1080 works.

Settings in the menus:
- Setup > System > Graphics > Vertical Sync: no tearing, the frame rate
  held to the screen's refresh (full screen only; Accept restarts the video).
- Setup > System > Graphics > Screen Buffers: Single, Double or Triple (full
  screen only; Accept restarts the video). Double and Triple: no tearing, at
  most the screen's refresh rate. Triple is the faster of the two: 57 fps at
  1920 x 1080 on a 60 Hz screen, Double 47, Single 71 but it can tear.
  Vertical Sync makes no difference with them. They need ogles3.library 1.2
  (in libs/ here); if they do nothing, another program is using an older one:
  quit it and start the game again. VideoCore.card 2.0 is recommended.
- Setup > Advanced: Show FPS, Show Timer, Lagometer, Show HUD, 3D HUD
  Icons, Draw Gun, Field of View, Shadows, Max FPS and Sound Output (AHI or
  Paula).
The frame rate has no cap unless Max FPS sets one. Settings are saved in
baseq3/q3config.cfg when the game quits.

Other screen modes: the renderer's shaders depend on the screen size, so a
mode other than the two shipped ones compiles its shaders once at its first
start (with a progress bar), using the compiler in libs/.
They are kept in OGLES3Cache: when that assign exists (ogles3's installer
offers to make it), otherwise in T: until the next reboot.

Normal and specular mapping are off by default (Quake III's data has no
such maps, so they only cost); the menu can turn them on.

Licences
--------
Quake III Arena's engine and this renderer: GPL v2 or later (COPYING.txt);
the complete source is at github.com/ladislawv/ioq3-amiga.
ogles3.library: Hyperion MiniGL Open Source License; the shader compiler
(libs/v3dglslc3) is Mesa, MIT; see licences/ and github.com/ladislawv/ogles3.
Quake III Arena is a trademark of id Software; this project is not
affiliated with or endorsed by id Software or ZeniMax.
