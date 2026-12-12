# Desktop simulator

Build from the repository root with CMake 3.16 or newer and a C++17 compiler.

~~~sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
ctest --test-dir build -C Release --output-on-failure
./build/tools/simulator/station_sim tools/simulator/frames
~~~

For Visual Studio use build/tools/simulator/Release/station_sim.exe. For MinGW on Windows add -G "MinGW Makefiles" to the first configure command.

The optional argument selects the output directory. The simulator writes 160 numbered PPM frames at 50 ms intervals and six named stills. Existing files of those names are overwritten. At 700 ms a scripted twist starts. The gyro crosses the default threshold at the end of the 450 ms gesture. The colour comparison samples the same instant three times. The desktop program does not emulate audio, USB or DMA timing.

On Windows, run ./tools/simulator/make_images.ps1 from PowerShell to build and convert the frames to docs/images/demo.gif and the PNGs. ImageMagick 7 must provide the magick command. The demo uses the default phase durations in Config.h. Adjust the still capture times in main.cpp if you change those durations.

The tests cover the two screen sizes, twist threshold, ignored retriggers, phase timing, reproducible frames, theme cycling, partial strips, byte order, 2× scaling and buffer guards.
