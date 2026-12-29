# panlid2

Another 2D game framework. Inspired from [osu!framework](https://github.com/ppy/osu-framework).

## Building

Requires:
- [clang](https://releases.llvm.org)
- [CMake](https://cmake.org)
- [vcpkg](https://github.com/microsoft/vcpkg)
- [slangc](https://vulkan.lunarg.com)

```
git lfs pull
cmake -B build -DCMAKE_TOOLCHAIN_FILE="C:/path/to/vcpkg/scripts/buildsystems/vcpkg.cmake" -G Ninja -DCMAKE_CXX_COMPILER=clang++
cmake --build build
ctest --test-dir build --output-on-failure 
```
