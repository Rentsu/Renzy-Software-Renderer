# Renzy Software Renderer

A dependency-free C++17 CPU rasterizer, with desktop examples, an Android
JNI viewer and a WebAssembly viewer.

**Build 007 · v0.7.0 · Development**

[Project showcase](https://rentsu.github.io/Renzy-Software-Renderer/)

![CPU-rendered scene](docs/lit.png)

## Features

- Perspective projection, depth buffering and six-plane clipping
- Perspective-correct interpolation, backface culling and OBJ meshes
- PPM textures, flat and Gouraud lighting
- Deterministic parallel rasterization with horizontal strips
- Android JNI viewer and single-worker WebAssembly bridge

## Build and test

Requires a C++17 compiler and CMake 3.16 or newer.

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
./build/renzy_lit assets/cube.obj assets/checker.ppm lit.ppm
```

### Android

Open `android/` in a compatible Gradle/NDK IDE. Requires JDK 17,
Gradle 8.9, Android SDK 35, NDK and CMake 3.22.1.

```sh
cd android
gradle :app:assembleDebug
```

### WebAssembly

With Emscripten activated:

```sh
bash web/build.sh
python3 -m http.server 8000 --directory web/dist
```

Open `http://localhost:8000`. The showcase is a separate JavaScript
preview; the native viewer is built from this repository.

## Source layout

| Directory | Purpose |
| --- | --- |
| `include/renzy/` | Public C++ interfaces |
| `src/` | Rendering core |
| `examples/` | Desktop examples |
| `assets/` | Example model and texture |
| `tests/` | Native regression tests |
| `android/` | Android JNI viewer |
| `web/` | WebAssembly bridge and viewer |

## Development status

Native regression tests and host-side web bridge tests are available through
CTest. Android compilation and device testing remain pending. The browser
build must pass the Emscripten smoke test before it is considered verified.
The Android viewer currently renders synchronously on the UI thread.

**KISSBNTM — Keep It Simple, Stupid, But Not Too Much.**
