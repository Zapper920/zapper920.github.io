cmake -S . -B build/native -G "Visual Studio 18 2026" -A x64
cmake --build build/native --config Release
emcmake cmake -S . -B build/wasm -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build/wasm


https://stackoverflow.com/questions/3723846/convert-from-hex-color-to-rgb-struct-in-c
https://stackoverflow.com/questions/14733761/printf-formatting-for-hexadecimal
https://www.geeksforgeeks.org/c/c-program-to-copy-all-the-elements-of-one-array-to-another-array/
https://www.geeksforgeeks.org/c/c-define-preprocessor/
https://www.geeksforgeeks.org/c/static-variables-in-c/
https://www.geeksforgeeks.org/c/constants-in-c/
https://www.learn-c.org/
https://cmake.org/cmake/help/latest/guide/tutorial/index.html
https://wiki.libsdl.org/SDL3/FrontPage
https://github.com/libsdl-org/SDL/blob/main/examples/renderer/05-rectangles/rectangles.c
https://www.w3schools.com/c/c_structs.php
https://en.wikipedia.org/wiki/8-bit_color
https://en.wikipedia.org/wiki/Xterm
https://www.geeksforgeeks.org/c/enumeration-enum-c/
https://stackoverflow.com/questions/14375156/how-to-convert-a-rgb-color-value-to-an-hexadecimal-value-in-c
https://github.com/libretro/glsl-shaders/blob/master/crt/shaders/fakelottes-geom-mini.glsl
https://docs.libretro.com/shader/crt/
https://wikis.khronos.org/opengl/Shader_Compilation
https://moderncprogramming.com/loading-a-glsl-shader-from-file-in-opengl-using-pure-c/
https://registry.khronos.org/OpenGL-Refpages/gl4/html/indexflat.php
https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html#interacting-with-code-direct-function-calls
https://retrocomputing.stackexchange.com/questions/25485/what-was-the-original-unix-font
https://github.com/fritzm/vt52/tree/master
https://www.geeksforgeeks.org/c/c-program-list-files-sub-directories-directory/
https://stackoverflow.com/questions/4204666/how-to-list-files-in-a-directory-in-a-c-program