FreeGLUT Dependency Folder
==========================

`CMakeLists.txt` automatically looks for FreeGLUT in the following order:

1. `-DFREEGLUT_ROOT=<path>` passed via CMake options (e.g., in CLion or Visual Studio).
2. Local project folder: `libs/freeglut/`
3. Local install path: `D:/Development/Libraries/freeglut-install`

If you do not have FreeGLUT installed elsewhere on your machine, place your FreeGLUT
SDK files inside this `libs/freeglut/` directory so CMake finds them automatically:

  libs/freeglut/
  ├── include/
  │   └── GL/
  │       ├── freeglut.h
  │       ├── freeglut_ext.h
  │       ├── freeglut_std.h
  │       └── glut.h
  ├── lib/
  │   ├── libfreeglut_static.a   (MinGW static, if using CMake package or MinGW)
  │   └── (or x64/freeglut.lib for MSVC)
  └── bin/
      └── (freeglut.dll or libfreeglut.dll, if using shared linking)

Notes:
- When a CMake-built FreeGLUT package (`lib/cmake/FreeGLUT/FreeGLUTConfig.cmake`)
  is present, `CMakeLists.txt` prefers `FreeGLUT::freeglut_static` so the resulting
  `.exe` runs without needing a `.dll` alongside it.
- If shared FreeGLUT (`freeglut.dll` / `libfreeglut.dll`) is used, `CMakeLists.txt`
  automatically copies the DLL to your build output directory post-build.
