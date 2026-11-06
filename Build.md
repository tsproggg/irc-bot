
# IRC tracker bot

## Build and run

Requires CMake 4.2 or newer and a C++23 compiler.

From the project directory, run:

```sh
cmake -S . -B build
cmake --build build
```

Then start the executable:

- Windows: `build\Debug\hw7.exe` (or `build\hw7.exe`, depending on the generator)
- Linux/macOS: `./build/hw7`


## Logs

The logs are published in the `logs` directory located in the execution directory. All connections are marked with timestamps.