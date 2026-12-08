# openGL_art

C++ OpenGL animations: pointillist sketches, real-time rendering, and deterministic video export. The first piece is a bouquet of **lycoris** (spider lilies) blooming on a black background, shifting from white to red with film grain.

Visual reference: `spiderlilies.gif` (dense compositions, dark red tones, animated grain).

## Prerequisites

- Windows 10/11, OpenGL 4.6 compatible GPU (tested on an AMD RX 7800 XT).
- Visual Studio 2022 or 2026 with the "Desktop development with C++" workload.
- CMake >= 3.25 (or the one bundled with Visual Studio), Ninja (bundled with VS).
- `ffmpeg` in your `PATH` for MP4 encoding (only needed for video export).
- Python 3 with `numpy` + `Pillow` for `scripts/inspect_frames.py` (optional).

All C++ dependencies (GLFW 3.4, GLM 1.0.1, Dear ImGui 1.91.8-docking, nlohmann/json 3.11.3) are fetched automatically on the first configure. GLAD (OpenGL 4.6 core) and `stb_image_write` are vendored in `third_party/`.

## Quick Start

```powershell
# 1. Configure (fetches dependencies, takes ~1-3 min the first time)
powershell -ExecutionPolicy Bypass -File scripts\bootstrap.ps1 -Preset windows-relwithdebinfo

# 2. Build
powershell -ExecutionPolicy Bypass -File scripts\build.ps1 -Preset windows-relwithdebinfo

# 3. Run the real-time animation
powershell -ExecutionPolicy Bypass -File scripts\run.ps1 -Preset windows-relwithdebinfo
```

Available presets: `windows-debug`, `windows-relwithdebinfo`, `windows-release`.
Each preset outputs to `build/<preset>/` and places the executable in `build/<preset>/bin/`.

### VS Code

- `Ctrl+Shift+B`: release build.
- Tasks: `configure`, `build: debug`, `build: release`, `run: animation_01`, `export: animation_01 (1080p60)`.
- `F5`: MSVC debugging (`cppvsdbg`).

## Usage

Shortcuts in the real-time window:

| Key | Action |
| --- | --- |
| `Space` | pause / play |
| `R` | restart loop |
| `H` | toggle ImGui interface |
| `F12` | save PNG screenshot to `apps/animation_01/screenshots/` |
| `Esc` | quit |

The ImGui panel lets you tweak density, petal width, colors, wind, camera, bloom, grain, and vignette, as well as save/reload `params.json`.

Shaders hot-reload automatically whenever a `.vert` or `.frag` file changes (polled every 0.4 s). If a shader fails to compile, the previous program stays active and the error message shows up in the UI.

## Video Export

```powershell
# Final 1080p60 export to export/animation_01.mp4
powershell -ExecutionPolicy Bypass -File scripts\export.ps1 -Preset windows-release

# Custom settings
... -Resolution 3840x2160 -Fps 60 -Duration 20 -Output export/lycoris_4k.mp4
... -KeepFrames          # keep export/animation_01/frames/*.png
```

Exports run **off-screen and deterministically**: the window stays hidden, the timeline steps frame by frame, and both grain and wind depend strictly on timeline time. Frames are read back from an RGBA8 FBO and piped into `ffmpeg` (`libx264`, `yuv420p`, `crf 16`).

Direct CLI flags for the executable:

```
--out <file.mp4|dir>          output path (directory = PNG frames only)
--width <px> --height <px>    resolution (rounded to an even number)
--fps <n>                     frames per second (1-240)
--duration <s>                export duration in seconds
--keep-frames                 keep PNGs after encoding
--smoke                       render 3 diagnostic frames at t = 6/10/14 s
--times 2,4,8,12              render only these timestamps (PNG frames)
```

Examples:

```powershell
$exe = "build\windows-relwithdebinfo\bin\animation_01.exe"
& $exe --smoke --out build\smoke --width 960 --height 540
& $exe --times 3,7,13 --out build\stills --width 1920 --height 1080
```

`scripts/inspect_frames.py` prints frame stats and an ASCII map (luminance / redness / coverage) so you can verify a render without opening the files:

```powershell
python scripts\inspect_frames.py build\stills\frames
```

## Project Structure

```
engine/                  "artkit" static library
  include/artkit/        application (GLFW + ImGui), shader (hot reload + #include),
                         framebuffer, point cloud, post-process, timeline, recorder
  src/
apps/animation_01/       lycoris: procedural geometry + shaders + parameters
  src/lycoris.{hpp,cpp}  stem/flower layout and point cloud generation
  src/main.cpp           main loop, ImGui UI, rendering, export
  shaders/               lycoris.vert / lycoris.frag
  params.json            parameters saved from the UI
apps/animation_02/       work in progress (see its README)
scripts/                 bootstrap / build / run / export / inspection
third_party/             glad (GL 4.6 core), stb_image_write
```

### How It Renders

Each flower is an additive-blended point cloud (`GL_POINTS`, size <= 12 px) rendered into an RGBA16F HDR target: petals are sampled along a Bézier spine that morphs from bud to bloom, paired with yellow stamens/anthers and dotted stems. The post-processing pipeline handles bright-pass, multi-scale bloom, exposure, ACES tone mapping, saturation, vignette, and film grain. Red pigmentation spreads from the petal tips toward the center as the flower blooms. The loop runs for 20 seconds and fades to black at the end.

## Troubleshooting

- **`vcvars64.bat` not found**: install the C++ workload in Visual Studio or pass the path explicitly to `Import-VcVars`.
- **`gladLoadGL() failed`**: your GPU or driver does not support OpenGL 4.6 core.
- **`ffmpeg` not found during export**: add it to your `PATH` (or install ImageMagick, which bundles it). Rendered frames are kept in `frames/` if encoding fails.
- **Red shader warning in the UI**: the exact compiler error is shown in the panel while the previous shader keeps running. Fix the file and save to reload.
- **Slow first configure**: CMake is cloning dependencies into `build/_deps`.