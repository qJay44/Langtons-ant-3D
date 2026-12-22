## Description

C implementation of **[Langton's ant](https://en.wikipedia.org/wiki/Langton%27s_ant)** rendered in 3D with DDA ray cast using OpenGL and Vulkan

 <div align="center">
   <!-- "60e1b52b0c731add9b7b8a424e374e6d67624c34" commit <video src="https://github.com/user-attachments/assets/03aa873d-d03d-45cd-8f49-07fda4857315" width="100%"></video> -->
 <video src="https://github.com/user-attachments/assets/3fe131bd-e57a-4d44-b0cf-4736cdad98c1" width="100%"></video>
 <video src="https://github.com/user-attachments/assets/355b4d2b-dbec-466d-b124-daf71a022251" width="100%"></video>
</div>

---

### Prerequisites
* CMake 3.21
* C99 compiler (GCC / Clang)
* OpenGL (4.5+, Core)
* Vulkan 1.2+

---

### Launch
`debug.sh` &nbsp;&nbsp;&nbsp; - Debug  build \
`release.sh` - Relase build

`--opengl` - Launch with OpenGL backend \
`--vulkan` - Launch with Vulkan backend

Examples:

```bash
./debug.sh --vulkan
./release.sh --opengl
```

---

### Dependencies & Paths

#### System libs (configured via CMake)
| Library | Description |
| :--- | :--- |
| **GLFW3**    | Window creation and input handling |
| **Freetype** | Font rendering engine |
| **Vulkan**   | Vulkan |
| **glslang**  | GLSL compiling tools |

#### Manual libs (configured via `.env.cmake`)
| Library | Description | Path |
| :--- | :--- | :--- |
| 📦 **[GLAD](https://github.com/dav1dde/glad)** | OpenGL Loader Generator | `$ENV{HOME}/Libs/glad` |
| 📦 **[cglm v0.9.6](https://github.com/recp/cglm)** | Optimized 3D Math Library for C | `$ENV{HOME}/Libs/cglm-0.9.6` |
| 📦 **[stb_ds.h & stb_image.h](https://github.com/nothings/stb)** | Simple hashmap and image loading | `$ENV{HOME}/Libs/stb` |

---

### Assets & Credits

These runtime assets are located in the `res/` directory.

#### Fonts
* **[Minecraft Font](https://github.com/IdreesInc/Minecraft-Font/blob/main/Minecraft.otf)** — Used for HUD text elements. (License: OFL-1.1)

#### Textures
* **[Skyboxes](https://screamingbrainstudios.itch.io/cloudy-skyboxes-pack)** -- (License: Public Domain (CC0))

