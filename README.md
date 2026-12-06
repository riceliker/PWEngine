# PWEngine
Welcome to use PWEngine. It is Lite, No-black-box and freedom.  
PWEngine is a libraries group(Like LLVM). It's mean it have so many sub-program.
1. PWEngine-Library 
2. PWEngine-Runtime
3. PWEngine-Editor
4. PWEngine-Server

## PWEngine-Library 
PWEngine-Library is not only a graphic library. 
It's include render, audio, web, database etc.
PWEngine-Library have two level API. Backend and Frontend.
Backend: Use gpu.hpp, audio.hpp and other. Explicit and underlying.
Frontend: Use app.hpp, to design the Simple 2D Game. Or use engine.hpp to design 3D Game.
PWEngine also support machine learning now!

## PWEngine-Runtime
PWEngine-Runtime will hide the C++ API. Developers just only use MuJS to developing game.
The developing style like Web. Design UI in XML and write JS code.

## PWEngine-Editor
PWEngine-Editor is a visual editor. It help new developer design game faster.
You can view the result or editor scene database instead of coding.

## PWEngine-Server
PWEngine-Server is a C++ server framework. Basic on oak++. 
You can use it to write simple C++ server program. It's enough for simple server.

## Platform
PWEngine love desktop. It's freedom and a good place to play game.  
PWEngine reject all DRM Prison:   
1. PWEngine is **never** support for mobile device.  
Such as Android and iOS.  
Android is not open! see [https://keepandroidopen.org](https://keepandroidopen.org).  
2. PWEngine is **never** support for Game Terminal.  
Such as Xbox, PlayStation and Switch.  
Table about platform:  
| platform | Windows | macOS | Linux | FreeBSD |
|:---:|:---:|:---:|:---:|:---: |
| API | Vulkan | Vulkan(MoltenVK) | Vulkan | Planning |
| Arch | amd64,arm64 | arm64 | amd64,arm64 | Planning |
| ENV | MinGW | Native | Native | Planning |

## License
Simply Mean:
Use header file in include folder to create game. -> Allow Close Source;
Modify engine or create plug-in. -> Should Open Source.

PWEngine use LGPL3.0 + GPL3.0 license.  

You can allocate you code freely in that cases:  
1. Include only **public** header file and link the dynamic library.  
2. Include only **public** header file and link the static library with object file list. 

You should make you program as GPL3.0 too.
1. Include the **private** header file. The all file `_xxx.hpp` is private header file.  
2. Modify the engine source code. Write the engine plug-in.  

## Enjoy
Coding by yourselves is an enjoyable thing. If you love too, welcome to join us.  
Enjoying the coding. 
