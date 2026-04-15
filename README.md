# Snake Game (C++ + UI)

A C++ Snake game with a native Windows UI (Win32 + GDI).

## Controls
- Arrow keys or W/A/S/D: Move
- R: Restart after game over
- Esc: Exit

## Build

### Option A: If g++ is already in PATH
```powershell
cmake -S . -B build -G Ninja
cmake --build build -j 4
```

### Option B: Explicitly use MSYS2 compiler path
```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe
cmake --build build -j 4
```

## Run
```powershell
.\build\snake_game.exe
```
