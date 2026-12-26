# CFMinimal

Minimal Core Foundation implementation in C++, extracted from OpenDL.

## Building

CFMinimal uses CMake on both Linux and Windows:

```sh
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

To use CFMinimal from another CMake project:

```cmake
add_subdirectory(path/to/cfminimal)
target_link_libraries(your_target PRIVATE cfminimal::cfminimal)
```

### Example (`apidemo`)

`examples/apidemo` is a standalone CMake project:

```sh
cmake -S examples/apidemo -B examples/apidemo/build
cmake --build examples/apidemo/build
```
