# Tutorials

## Compiler PWEngine
PWEngine also use PWMake to build it. However, you can use other C++ build system.
Find file name is `pwmake.cpp`.
Use `gcc` or `clang` to compiler it.
``` sh
g++ -std=c++17 pwmake.cpp -o pwmake
clang++ -std=c++17 pwmake.cpp -o pwmake
```
And then, run it.
``` sh
pwmake
```
You will get a file call ninja.build. So you should install ninja.
``` sh
# Windows MSYS2/MinGW
pacman -S ninja
# MacOS homebrew
brew install ninja
# ArchLinux 
sudo pacman -S ninja
# Debian
sudo apt install ninja
```
run ninja to build it.
``` sh
ninja
```
And you can get two file
A PWEngine library and A PWEngine Runtime.