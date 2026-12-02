# Pookie Car Racer

An interactive 2D OpenGL/GLUT C++ arcade racing game where you steer a bow-topped pink car along a three-lane perspective road, collect gold coins, dodge black coins, and handle increasing speed after 15 gold coins.

## Features
- *Perspective Road & Environment:* Tapering three-lane road with scrolling roadside trees.
- *Progressive Speed Boost:* Normal speed up to 15 gold coins; each gold coin collected after 15 adds +0.1 to the speed boost.
- *Risk & Lives System:*
  - Touching a *black coin* triggers immediate *Game Over*.
  - Missing *3 gold coins* triggers *Game Over*.
- *Pause & Restart:* Stop/resume anytime and restart cleanly after Game Over.

## Controls
- *Move Left:* Left Arrow or (
- *Move Right:* Right Arrow or )
- *Stop / Resume:* Space
- *Restart:* R
- *Quit:* Esc

## Build & Run (OpenGL / FreeGLUT)
Example using g++ (adjust library flags for your OS/environment):

```bash
g++ pink_car_game.cpp -o pink_car_game -lGL -lGLU -lglut
./pink_car_game

On Windows (MinGW), link -lopengl32 -lglu32 -lfreeglut as configured in your IDE or compiler setup.
