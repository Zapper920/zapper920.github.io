# WRA 410 Assignment 04

> **Notice of Generative AI Usage**
> Generative AI was used for a select few purposes for this assignment (build environment setup, OpenGL/WebGL troubleshooting, etc.). I explicitly refer within this document where I had used Generative AI. These tools were not used for the editing or writing of code.

This project ([Pixlr - Pixel Art Maker](https://zapper920.github.io/wra410/assignments/deal_04/index.html)) was designed as an in-browser pixel art drawing application, built using WebAssembly. The application was written in C, utilizing SDL for surface rendering, and WebGL for compiling and displaying GLSL surface normal shaders.

## Overview

My underlying goal had been fairly consistent throughout the course of this project. Having worked as a creative generalist at a startup for the past few years, wherein a significant amount of my responsibilities have been frontend development, I've felt comfortable with HTML, CSS, and Javascript as well as frameworks like React, Svelte, and Vue, and many of the major libraries used therein; I wanted to challenge myself to take on a completely unfamiliar component of the web: WebAssembly.

In researching WebAssembly, I was surprised to learn that nearly all LLVM-based languages contain [some level of support](https://github.com/appcypher/awesome-wasm-langs). Originally, I considered C++ as the most useful language to learn for this project, but as the libraries I wanted to use were written in C, I determined that there was little reason to add the overhead of attempting to climb the learning curve of C++. As I am unfamiliar with C as well, having learned the basics of C will hopefully help me if I choose to attempt another project in C++ in the future.

As there was not one set "deliverable" defined by the brief, the final shape of this project evolved over the course of working on the project. I had at first planned to create a "Microsoft Paint" clone for the web, a goal that, after some planning, I had quickly realized was too lofty for my complete unfamiliarity with C as a language. I scaled back my sights to a pixel art editor, defining 4 major functions of the application: drawing, clearing drawings, downloading drawings, and color selection.

Once I had accomplished these goals, although the minimalist interface had some charm, I realized it felt incomplete. Remembering the CRT emulations I had used years ago for emulating retro video games (with the CRT sitting on my desk aiding my memory), I began to research shader emulation on the web. I implemented an OpenGL to WebGL compatibility layer, which translates GLSL compiled shaders from the [RetroArch library](https://github.com/libretro/glsl-shaders/tree/master/crt/shaders) to a WebGL compatible surface normal shader layer.

Finally, I created a minimal, localStorage-persistent settings dialog, primarily to control shader output. I found a great recreation of the [DEC VT52 typeface](https://github.com/fritzm/vt52/tree/master), one of the earliest digital typefaces used within CRT terminals, to aid the application's aesthetics.

Overall, I would say that I have accomplished my original goals of learning WebAssembly and C. Most of the nuances and abstractions of the OpenGL ES3 library are perhaps beyond me at this time, but I still feel that I was able to create a successful implementation of it nonetheless.

## Technical Process

In this section, I will outline at a more technical level the process and methodology behind creating this application.

### 1. Build Environment

As this was my first C-compiled WebAssembly project, I chose to compile via the [MDN-recommended](https://developer.mozilla.org/en-US/docs/WebAssembly/Guides/C_to_Wasm) approach using Emscripten. After getting a "Hello World" setup, I realized that to expand this project to what I had envisioned (without manually writing all the low-level code myself), I would need libraries, and for libraries, I would need a Build System.

This is the main area where I did use Generative AI; as I felt the inner-workings of build systems were outside the scope of both this project and my goals, I used ChatGPT to provide a base `CMakeLists.txt` file, a general directory structure, and build commands.

Once the base was set up, I felt fairly comfortable relying on [CMake's documentation](https://cmake.org/cmake/help/latest/guide/tutorial/index.html) to add the proper libraries, and [Emscripten's documentation](https://emscripten.org/docs/compiling/CMake.html) to configure WebAssembly specific toolchain configurations, such as connections to the virtual filesystem and WebGL flags.

### 2. Simple DirectMedia Layer Base

While going through the [Emscripten Tutorial](https://emscripten.org/docs/getting_started/Tutorial.html), I found the SDL, or Simple DirectMedia Layer, library, a comprehensive library for both processing input events and accessing graphics hardware, which ultimately became the base for this project. From there, using SDL's ['rectangles example'](https://github.com/libsdl-org/SDL/blob/main/examples/renderer/05-rectangles/rectangles.c) as a base, I began to build the program.

For the sake of brevity, I won't outline every single choice I made, but I will list the general outline of how this program works. Essentially, I initialize a 48x48px window (the 48x48 was a choice that I later almost regretted, this led to many restrictions with creating the UI, but I felt it was more interesting to work within these constraints than to refactor around them), and generate initial values like the background image for the UI, palettes, underlying renderers, etc. This starts an "AppIterate" loop, wherein SDL polls the interface at 60hz, with each frame regenerating the image. I then attach "AppEvents", which handle the main user-interactable functions of the applications.

As I had mentioned previously, there are 4 general functions of this application: drawing, clearing drawings, downloading drawings, and color selection. Each of these functions was assigned to a separate region of the UI (created in Photoshop): drawing to the white board, clearing drawings to the "x" button, downloading to the "o" button (I didn't have enough space to create an arrow, given the window is 48x48px), and color selection to the palette.

After assigning these regions to local coordinates, I created the functions for handling each event. Drawing is relatively simple; the application polls at 60fps, so each frame, if the mouse state is down and the cursor is over the white board, it draws a pixel at the cursor's position on the whiteboard with the current color, and appends that pixel to a buffer the size of the board. Clearing drawings was even simpler, only requiring me to clear the buffer if a click occurred within the button. I next implemented downloading image logic, which required recreating the image as a surface from each drawn pixel, and passing this data to the browser using an embedded [Emscripten Javascript function](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html).

Creating the palettes was a little more complicated. I determined, based on my available space, that it would be best to create a 8x32 color palette, equating to 256 colors. I created 3 palette tabs: `XTERM`, `GREYSCALE`, and `RGB_CUBE`, which each had to process unique colors. I created the XTERM palette first: a basic 16-color color palette based on the [XTerm emulator's original colors](https://en.wikipedia.org/wiki/Xterm). Next, I created a greyscale ramp, a simple stepped gradient between `0x000000` and `0xFFFFFF`. Then, I created the RGB Cube palette by generating [8-bit 3-3-2 RGB colors](https://en.wikipedia.org/wiki/8-bit_color). Finally, I added indicators of which color is selected to each of the palettes: an outline on the XTerm palette, a red pixel on the Greyscale palette, a selected color pixel next to the selected row on the RGB Cube palette, and a global selected color indicator next to the palette tabs.

### 3. WebGL Shader Compilation

> For the shader compilation, the overarching process was simple, but the implementation was not. So as not to describe line-by-line what I am doing, I will explain the process here largely in abstracted language. In addition, as this was far outside the scope of what I was originally intending on doing, I do not feel that I am the most well-versed in this area, so I suspect that I may have made many mistakes in both this segment's code and explanation. That being said, my explanation of my process is listed below.

My main goal in the shader compilation process for this application was to take the pre-compiled [GLSL (OpenGL Shading Language)](<https://wikis.khronos.org/opengl/Core_Language_(GLSL)>) shaders utilized by the emulator software "[RetroArch](https://www.retroarch.com/)", and transpile them to a usable format for my application. At a high level, this process was comprised of 4 parts: initialization, pre-processing, compilation, and rendering (as well as cleanup, but that is relatively self explanatory).

For initialization, I had to completely refactor the existing window creation and rendering model. Essentially, SDL only supports OpenGL if it is the sole renderer, so I scrapped the previous sections of rendering code, and replaced them with OpenGL-supported variants. The remaining portions of initialization were fairly simple: to integrate these variants with the rest of the application, and to load the shaders. Within the initialization step I include a call, `init_quad()`, which serves to translate the full window to vertices. This will later be important for the translation of the shaders from 2D to 3D space.

Next, I had to pre-process the GLSL inputs. The primary job of the pre-processing function was to go line-by-line, and, if a line contains code that does not work properly with WebGL, to replace it with a supported alternative. Primarily, this section replaced global changes such as old version declarations with the correct version, or older variables such as `texture2D` with `texture`, but also served to fix issues with RetroArch specific issues, like the libretro-specific `#pragma` directive, or shader-specific issues like undefining the luminance before the saturation for the shader `crt-geom.glsl`. Ultimately I was not able to account for all CRT shaders within the RetroArch library, and only got a selection of 26 shaders working, but I felt that that was adequate for the scope of this project.

For the compilation step, it is important to describe the difference between vertex shaders and fragment shaders. Essentially, the OpenGL shader process converts the 2D space of the SDL surface into a 3D space (via the `init_quad` function mentioned previously), then converts that 3D space back into a 2D space on the screen; within this process, vertex shaders handle the 3D to 2D transformations, and fragment shaders handle the attributes of each fragment, or "pixel", after the rasterization of the vertex shader. The [OpenGL Tutorials](<https://wikis.khronos.org/opengl/Tutorial2:_VAOs,_VBOs,_Vertex_and_Fragment_Shaders*(C_/_SDL)>) describe this more in detail than I can within this document. Importantly, as the OpenGL pipeline requires separate compilation stages, both the vertex and fragment shaders have to be compiled from the same GLSL source.

To render the shaders, once both the vertex and fragment shaders are compiled from the GLSL source, I created a shader program, wherein the vertex and fragment shaders are attached, which gets attached to the application through the `render_shader()` call in the AppIterate loop. I also included a means for the "original" (still via OpenGL, but without the shaders) SDL rendering to be returned, via the `render_direct` function. This is now called whenever the `shader_state` is set to false via the settings panel, covered in the next section.

### 4. Settings + Final Touches

Finally, I built a menu to control configurations of the WebAssembly interface via HTML/CSS/JS.

Although this was likely overkill for this specific project, as my knowledge of class constructors is comparatively lacking, I opted to create all the settings options as instances of classes. I created a pseudo-nested directory, wherein instances of the class PageSettings contain BooleanSettings (checkboxes) or RadioSettings (radio buttons) objects. I then aligned the selected options with localStorage, to persist setting configurations across browser sessions. To finalize the application, I added a preloader that waits on WebAssembly initialization, and added terminal-style CSS for the settings dialog.

## Sources

Below are a non-exhaustive list of sources for what I have not already linked in this page. This is not necessarily all the sources that I had used, but the sources that I had pulled directly from, or used heavily as a reference.

| Source                                                                                                                                                                                          |
| ----------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------------- |
| [Learn C Tutorial](https://www.learn-c.org/)                                                                                                                                                    |
| [Convert from HEX color to RGB struct in C](https://stackoverflow.com/questions/3723846/convert-from-hex-color-to-rgb-struct-in-c)                                                              |
| [printf() formatting for hexadecimal](https://stackoverflow.com/questions/14733761/printf-formatting-for-hexadecimal)                                                                           |
| [C Program to Copy an Array to Another Array](https://www.geeksforgeeks.org/c/c-program-to-copy-all-the-elements-of-one-array-to-another-array/)                                                |
| [#define in C](https://www.geeksforgeeks.org/c/c-define-preprocessor/)                                                                                                                          |
| [Static Variables in C](https://www.geeksforgeeks.org/c/static-variables-in-c/)                                                                                                                 |
| [Constants in C](https://www.geeksforgeeks.org/c/constants-in-c/)                                                                                                                               |
| [C Structures (structs)](https://www.w3schools.com/c/c_structs.php)                                                                                                                             |
| [Enumeration (or enum) in C](https://www.geeksforgeeks.org/c/enumeration-enum-c/)                                                                                                               |
| [Simple DirectMedia Layer 3.0](https://wiki.libsdl.org/SDL3/FrontPage)                                                                                                                          |
| [How to convert a RGB color value to an hexadecimal value in C++?](https://stackoverflow.com/questions/14375156/how-to-convert-a-rgb-color-value-to-an-hexadecimal-value-in-c)                  |
| [Khronos - Shader Compilation](https://wikis.khronos.org/opengl/Shader_Compilation)                                                                                                             |
| [Loading a GLSL Shader from File in OpenGL using Pure C](https://moderncprogramming.com/loading-a-glsl-shader-from-file-in-opengl-using-pure-c/)                                                |
| [Khronos - API and GLSL Index](https://registry.khronos.org/OpenGL-Refpages/gl4/html/indexflat.php)                                                                                             |
| [OpenGL ES 3.0 API Reference Card](https://www.khronos.org/files/opengles3-quick-reference-card.pdf)                                                                                            |
| [Call compiled C/C++ code “directly” from JavaScript](https://emscripten.org/docs/porting/connecting_cpp_and_javascript/Interacting-with-code.html#interacting-with-code-direct-function-calls) |
| [What was the original unix font?](https://retrocomputing.stackexchange.com/questions/25485/what-was-the-original-unix-font)                                                                    |
| [How to list files in a directory in a C program?](https://stackoverflow.com/questions/4204666/how-to-list-files-in-a-directory-in-a-c-program)                                                 |
