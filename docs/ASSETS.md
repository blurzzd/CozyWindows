# Art and effects pipeline

## What ships

The executable uses resource IDs built by scripts/resources.ps1. The UI decodes PNG or JPEG with Windows Imaging Component and draws through Direct2D. Resources are embedded for offline use. The folder icons and a selected wallpaper are materialized only for Windows Shell use. A matching local original in the Wallpapers data directory takes priority when applying wallpaper.

| IDs | Source | Use |
| --- | --- | --- |
| 100–110 | assets/effects | Weather tiles and home preview. Heavy snow shares the snow illustration. |
| 120–122 | assets/wallpapers | Three large gallery previews, 2560 × 1440. |
| 123–129 | assets/gallery | Christmas Eve at 1120 × 630, remaining six at 960 × 540. |
| 140–145 | assets/folders | Six 240 × 240 transparent icons. |
| 150 | assets/snowcat.png | Generated snowplough with alpha. |
| 160–165 | build/*.ico | Lossless Windows icon containers generated from the folder PNGs. |

The effect tiles, folder illustrations and ten wallpaper images are public display assets from the [CozyMac showcase](https://cozymac.app/). Their source URLs follow https://cozymac.app/media/ plus the relative path under assets. They remain third-party art. Confirm redistribution rights or replace them before a public release. The snowcat was generated from the [snowplough poster](https://cozymac.app/media/film/plough.jpg). [The generation record](art-prompt.md) includes the complete prompt. The supplied MP4, external soundtrack and website videos are excluded from the build.

## Replacing or adding content

- **Wallpaper** — Replace the matching JPEG with a licensed high-resolution source. Keep a 16 by 9 master where available. To add a scene, extend the walls table, manifest resource sequence and thumbnail grid in TrayUI. Update the selection limits and resolution labels. Rebuild and inspect page-5.png. For a private local override, put a same-title JPEG in the application data Wallpapers directory.
- **Folder** — Use square, transparent 240 × 240 RGBA PNGs. Keep each design inside the canvas. Resource generation wraps the PNG in a Vista-compatible ICO directory. Keep the themes array, folder list and mix count in sync. Check restoration using temporary folders, including a folder with an existing IconResource entry.
- **Weather** — Append a Weather value and label in Core.h. Update the settings clamp, resource list, tile layout and selector mapping. Specify spawning, motion, contact behavior, density, colors and audio in ParticleEngine.h, Atmosphere.h and Audio.h. Add a forecast rule only if the condition can actually be inferred. Add offline dispatch and rendering checks.
- **Characters** — Draw articulated parts with local transforms in Characters.h. Place state transitions, timers, click targets and physics in Toys.h. Always restore the previous canvas transform. Keep the simulation independent of paint frequency. Add menu actions in TrayUI.h and Application.h, then deterministic tests in tests/Checks.h.
- **Sound** — Audio.h synthesizes mono PCM at 24 kHz. Keep channel storage alive for the lifetime of the XAudio2 buffer. Envelope short sounds at the endpoints and route loops through the appropriate volume control. Peak readings from the default Windows output are only used by reactive lights.

## Source map

Main.cpp hosts startup, test entry points and the single-instance lock. Application.h owns the event pump, display surfaces, transparent overlay windows and separate interaction regions. WindowTracker.h projects DWM rectangles and Explorer shell icon positions onto monitor-local coordinates. ParticleEngine.h holds banks, collision bins, accumulation and falling debris. Graphics.h wraps Direct3D 11, DirectComposition, Direct2D, DirectWrite and WIC. Accessibility.h exposes the current control list to MSAA. Services.h handles forecasts, wallpaper assignment, startup and reversible folder changes.
