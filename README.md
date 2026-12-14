# OpenGL PBR Rendering Demo

This project is a C++/OpenGL demonstration of a physically based rendering
(PBR) pipeline. It renders a textured cottage scene using deferred rendering,
image-based lighting, shadow mapping, and a G-buffer lighting pass.

## Rendering pipeline

The main frame is rendered in the following stages:

1. **Shadow pass** - renders depth information from the active point light
   into a depth cubemap for omnidirectional shadows.
2. **Geometry pass** - renders scene geometry into multiple G-buffer targets
   containing position, normal, base color/AO, and material parameters.
3. **Environment pass** - renders the HDR-derived environment cubemap as the
   scene background.
4. **Lighting pass** - draws a full-screen quad and evaluates the PBR lighting
   equation using the G-buffer, shadow cubemap, irradiance map, prefiltered
   environment map, and BRDF lookup texture.
5. **Text overlay** - displays camera, time, and frame-rate information.

The project also contains the supporting precomputation steps for irradiance,
prefiltered environment lighting, and the BRDF integration lookup texture.

## Techniques demonstrated

- OpenGL 4.x rendering
- Deferred shading and multiple render targets
- Metallic-roughness PBR materials
- Tangent-space normal mapping
- Height/parallax mapping support
- Image-based lighting (IBL)
- Diffuse irradiance lighting
- Prefiltered specular environment lighting
- BRDF integration LUT
- Point-light shadow mapping with a depth cubemap
- HDR environment-map conversion
- Model loading with Assimp
- FreeType text rendering
- CPU/GPU pass timing with OpenGL timer queries

## Third-party assets

The project uses three external asset groups. Their original files are not
intended to be redistributed through this public source repository. Download
them from their official sources and follow the instructions in the matching
directory:

- `data/45-cottage_free_other/README.md` - Cottage model and textures from
  Free3D. The included author documentation permits use except resale.
- `data/HdrOutdoorFieldBaseballDayClear001/README.md` - Poliigon HDR
  environment texture and its usage restrictions.
- `data/Poliigon_GrassPatchyGround_4585/README.md` - Poliigon grass texture
  set and its usage restrictions.

See [THIRD_PARTY_ASSET_LICENSES.md](THIRD_PARTY_ASSET_LICENSES.md) for the
combined attribution and license notice. The actual asset files are excluded
by `.gitignore` and must be obtained separately.

## Arial font

The application requests the font by the family name `Arial`. It does not
redistribute an Arial font file. On Windows, install or otherwise use a
legally licensed copy of Arial, and ensure that FreeType can find it through
the configured font path used by the application.

If Arial is unavailable, replace the font name passed to `TextRender` with an
installed font that you are allowed to use and distribute. Do not copy a
proprietary Arial font file into this repository unless you have the necessary
redistribution rights.

## Prerequisites

The current CMake configuration targets Windows and expects:

- Windows 10 or later
- Visual Studio with the MSVC C/C++ toolchain
- CMake 3.20 or later
- Ninja
- OpenGL development files
- GLFW 3
- FreeType
- Assimp
- OpenEXR and Imath

The external dependency paths are CMake cache variables. The defaults reflect
the original development machine and should be overridden for another
installation with `-DOUTSIDEOPENGLHEAD=...`, `-DOUTSIDEOPENGLLIB=...`,
`-DOPENEXR_ROOT=...`, and `-DImath_DIR=...`.

## Configure and build a Release version

Run these commands from a Visual Studio Developer PowerShell or Developer
Command Prompt:

```powershell
cmake --preset x64-release `
  -DOUTSIDEOPENGLHEAD=C:/path/to/OpenGL/include `
  -DOUTSIDEOPENGLLIB=C:/path/to/OpenGL/lib `
  -DOPENEXR_ROOT=C:/path/to/OpenEXR `
  -DImath_DIR=C:/path/to/Imath/lib/cmake/Imath
cmake --build out/build/x64-release --config Release
```

If the build preset is not available in a particular CMake installation, use:

```powershell
cmake -S . -B out/build/x64-release -G Ninja `
  -DCMAKE_BUILD_TYPE=Release `
  -DOUTSIDEOPENGLHEAD=C:/path/to/OpenGL/include `
  -DOUTSIDEOPENGLLIB=C:/path/to/OpenGL/lib `
  -DOPENEXR_ROOT=C:/path/to/OpenEXR `
  -DImath_DIR=C:/path/to/Imath/lib/cmake/Imath
cmake --build out/build/x64-release --config Release
```

The executable is written to:

```text
bin/app.exe
```

Run it from the project root so that the relative asset paths resolve:

```powershell
bin\app.exe
```

Before running, download the assets and place them at the paths documented in
the three asset README files. A build can succeed without the assets, but the
application will not render the intended scene until the required files are
present.

## Repository layout

```text
include/     C++ headers
src/         C++ sources and GLSL shaders
data/        Asset instructions and locally acquired assets
bin/         Release executable output
lib/         Library output
out/         CMake build output
```

## License

No license for the project's own source code is asserted by this README.
Third-party assets and libraries remain subject to their own licenses. See
[THIRD_PARTY_ASSET_LICENSES.md](THIRD_PARTY_ASSET_LICENSES.md) before using or
redistributing this project.

