# Plots Library

A high-performance C++ plotting library based on Qt 6 and OpenGL, capable of rendering large datasets (100k+ points) with interactive features.

## Features

- **Multi-line Plots:** Support for multiple curves with custom names, colors, and styles.
- **Interpolation:** C2 Continuous Cubic Splines.
- **Line Styles:** Solid, Dotted Line, Dotted Points.
- **Point Symbols:** Circle, Square, Cross, None.
- **Interactivity:** Pan (Drag background), Zoom (Scroll Wheel), Select Point (Click), Move Point (Drag Point).
- **Performance:** OpenGL-based rendering for smooth interaction with large datasets.
- **Export:** Modified data can be retrieved via `getCurves()`.

## Prerequisites

- CMake 3.16+
- Qt 6 (Core, Gui, Widgets, OpenGL, OpenGLWidgets)
- C++20 Compiler

## Build Instructions

```bash
mkdir build
cd build
cmake .. -DCMAKE_PREFIX_PATH="<path_to_qt6>" 
cmake --build .
```

Example for Windows (PowerShell):
```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:\Qt\6.9.0\msvc2022_64"
cmake --build build
```

## Running the Test App

Run the executable generated in `build/PlotTest/Debug/PlotTest.exe`.

Controls:
- **Left Click & Drag (Background):** Pan the view.
- **Scroll Wheel:** Zoom in/out at cursor position.
- **Left Click (Point):** Select a point (displays value).
- **Left Click & Drag (Point):** Move a data point (recalculates spline).
- **Control Panel:** Reset View, Load 100k Points.
