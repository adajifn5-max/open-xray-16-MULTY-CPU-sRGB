## Important: Experimental Textures

The included gamedata may contain experimental PBR textures used for testing the modern rendering pipeline:

- AK-74 weapon textures.
- ZIL vehicle textures.

These textures are development samples and are not intended to represent the final visual quality of the project.

If you experience visual artifacts, incorrect materials, or simply prefer the original game appearance, you can disable the experimental textures by moving the corresponding files outside the gamedata directory:

- `gamedata/textures/wpn/wpn_ak74*`
- `gamedata/textures/veh/veh_zil_pbr*`

Keep a backup of these files. If a modernized model or level explicitly requires these textures, restore them to avoid missing textures or rendering errors.

The experimental textures are optional for testing the rendering pipeline, provided that the installed models and levels do not depend on them.

# OpenXRay Modern — S.T.A.L.K.E.R.: Call of Pripyat

## About the project

This project is an independently developed modification of the OpenXRay engine for **S.T.A.L.K.E.R.: Call of Pripyat**.

The main goal is to modernize the original game engine, improve performance and visual quality, expand gameplay capabilities, and provide a foundation for future modifications while preserving the atmosphere and identity of S.T.A.L.K.E.R.

This is not a standalone game. You need an original copy of S.T.A.L.K.E.R.: Call of Pripyat.

## Main features

### Performance and stability

- Modernized multithreaded task processing.
- Improved utilization of modern multi-core processors.
- Engine performance and frame-time improvements.
- Investigation and correction of original engine bugs.
- Modernization of internal engine systems.

### Modern graphics

- DirectX 11 rendering.
- sRGB and linear color rendering pipeline.
- Physically Based Rendering (PBR) support.
- Image-Based Lighting (IBL).
- Improved material and surface rendering.
- Support for modernized high-resolution textures.
- Support for more detailed 3D models.
- Legacy and Modern rendering pipelines.

### Artificial intelligence and A-Life

- Improved NPC combat logic.
- Modernization of mutant behavior.
- Improved tactical decision-making and cover evaluation.
- Improvements to the A-Life simulation.
- Greater variety of interactions within the Zone.

### Game world modernization

- Modernization of existing game locations.
- Replacement of original low-detail environmental models.
- Support for modern materials and textures.
- Selective modification of compiled game levels without full level recompilation, within supported limitations.
- Preservation of the original game world and atmosphere.

## Modding tools

The project also provides tools for modders, 3D artists, and developers:

- Blender add-on for working with X-Ray game assets.
- PBR texture conversion tools.
- Substance 3D Painter workflows.
- Texture and material creation documentation.
- Selective level modernization tools.
- Technical documentation designed for both developers and AI-assisted development.

The tools and documentation are available in the Releases section.

## System requirements

| Component | Requirement |
|---|---|
| Operating system | Windows x64 |
| Game | S.T.A.L.K.E.R.: Call of Pripyat 1.6.02 |
| Graphics API | DirectX 11 |
| Processor | Multi-core CPU |
| Game mode | Single-player |

Multiplayer, OpenGL, and other operating systems are outside the current development scope.

## Download and installation

1. Open the Releases section of this repository.
2. Download the required engine release.
3. Back up your original game files.
4. Extract the engine files into the game installation directory.
5. Install the required gamedata files according to the release instructions.
6. Launch the game.

Always follow the installation instructions provided with the specific release.

## Development status

The project is under active development.

Rendering, performance, artificial intelligence, A-Life, physics, and other engine systems are being progressively investigated and modernized.

Some features are experimental. Compatibility with existing modifications and saved games is not guaranteed.

## Credits

Based on:

- GSC Game World — original X-Ray Engine and S.T.A.L.K.E.R.
- [OpenXRay](https://github.com/OpenXRay/xray-16) — community-driven engine development.
- Independent contributors and the S.T.A.L.K.E.R. modding community.

## Project philosophy

Preserve the Zone. Modernize the engine. Expand the possibilities.
