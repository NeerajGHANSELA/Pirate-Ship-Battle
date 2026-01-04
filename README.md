# Pirate Ship Battle

A 2D pirate ship combat game built with OpenGL and C++. Control your ship, fire cannonballs, and destroy enemy pirates. Features collision detection, sprite rendering, and explosion effects.

## Features

- Real-time 2D sprite rendering with OpenGL
- Player-controlled pirate ship with WASD movement
- Cannonball firing mechanics
- Enemy ships
- Collision detection system
- Explosion effects and animations
- ImGui-based debug interface

## Prerequisites

Before building this project, ensure you have the following installed:

### Required Software

1. **CMake** (version 3.15.0 or higher)

   - Download from: https://cmake.org/download/
   - Or install via package manager:
     - macOS: `brew install cmake`
     - Ubuntu/Debian: `sudo apt-get install cmake`
     - Windows: Download installer from CMake website

2. **C++ Compiler** with C++20 support:

   - macOS: Xcode Command Line Tools (`xcode-select --install`)
   - Linux: GCC 10+ or Clang 10+ (`sudo apt-get install build-essential`)
   - Windows: Visual Studio 2019 or later (with C++ Desktop Development)

3. **OpenGL** (usually comes pre-installed):
   - macOS: Pre-installed with Xcode
   - Linux: `sudo apt-get install libgl1-mesa-dev libglu1-mesa-dev`
   - Windows: Included with graphics drivers

## Libraries Included

All dependencies are included in the `thirdparty/` directory - **no additional installation required**:

- **GLFW 3.4** - Window and input management
- **GLAD** - OpenGL loader (3.3 Core Profile)
- **GLM 0.9.9.7** - OpenGL Mathematics library
- **ImGui 1.92.3** - Immediate mode GUI for debugging
- **fmt 11.2.0** - Modern C++ formatting library
- **stb 2.26** - Image loading (stb_image)
- **vivid 2.2.1** - Color manipulation library
- **argh 1.3.1** - Command-line argument parsing

## Build Instructions

### macOS / Linux

```bash
# Navigate to project directory
cd "Pirate Ship battle"

# Create build directory
mkdir build
cd build

# Generate build files
cmake ..

# Build the project
cmake --build .

# Run the game
./453-skeleton
```

### Windows (Visual Studio)

```bash
# Navigate to project directory
cd "Pirate Ship battle"

# Create build directory
mkdir build
cd build

# Generate Visual Studio solution
cmake ..

# Build the project
cmake --build . --config Release

# Run the game
Release\453-skeleton.exe
```

### Windows (MinGW)

```bash
# Navigate to project directory
cd "Pirate Ship battle"

# Create build directory
mkdir build
cd build

# Generate MinGW makefiles
cmake .. -G "MinGW Makefiles"

# Build the project
cmake --build .

# Run the game
453-skeleton.exe
```

## How to Play

### Controls

- **W** - Move ship forward
- **A** - Rotate ship left
- **S** - Move ship backward
- **D** - Rotate ship right
- **SPACE** - Fire cannonball
- **ESC** - Exit game

### Objective

Navigate your pirate ship through the waters, engage enemy pirate ships, and destroy them with your cannons while avoiding their attacks!
