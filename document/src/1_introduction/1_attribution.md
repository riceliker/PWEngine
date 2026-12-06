# Attribution List

## Platform 
1. Windows (amd64, arm64)
2. MacOS (arm64)
3. Linux (amd64, arm64)

## Library Backend
1. GPU Compute and Render.
2. Audio 
3. Web 
4. Database
5. File
6. Preload Pipeline 

## Library Frontend 
1. Engine Instance

## Runtime
1. XML scene descriptor.
2. MuJS script.
3. Json config.

## Window (GLFW)
1. Window resizable
2. Full screen
3. Modify window size and position
4. Hide and show mouse
5. Modify mouse image
6. Modify window icon and name

## Input (GLFW) 
1. keyboard
2. mouse
3. gamepad (only one)

## Network
1. UDP
2. TCP
3. HTTP

## Other
1. C++ 23
PWEngine use C++ 23. And PWEngine is just only support two compilers: 
`gcc` and `clang`. If your platform is Windows, try to use `MinGW`.
2. Other Link Library
PWEngine should dynamic link that library:
`Vulkan` `GLFW3` `OpenAL soft` `Shaderc`
