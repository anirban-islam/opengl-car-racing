# Highway Rush: 2D Car Racing (OpenGL + C++)

Highway Rush is an animated, interactive car racing game for a Computer Graphics assignment.
It is written in C++ using OpenGL, GLU and GLUT (freeglut). Everything you see is drawn
with OpenGL primitives in [main.cpp](main.cpp). The game uses no image files or textures.

## Gameplay video

![Gameplay: level up, coins, night mode and a crash](media/gameplay.gif)

The GIF is a 17-second highlight. The full 34-second video, from the menu to the
game-over screen, is [media/gameplay.webm](media/gameplay.webm).

## Screenshots

![Menu](screenshots/menu.png)

| Day | Night |
|-----|-------|
| ![Day](screenshots/gameplay_day.png) | ![Night](screenshots/gameplay_night.png) |

![Game over](screenshots/game_over.png)

## Features

- A three-lane highway that scrolls, with a curb on each side, lane dashes, oil stains and skid marks.
- A player car (with racing stripes) and traffic: sedans in six colours and three-axle trucks.
- Speed control: accelerate, brake and cruise. Each level makes the traffic faster.
- Coins (+25 points) and fuel cans (+30% fuel). If the fuel tank empties, the game ends.
- Explosion particles, a spinning wreck, camera shake and engine exhaust smoke.
- A night mode (press N). Headlight beams, tail lights and street lamps light up the dark road.
- A HUD with the score, level progress, best score, coins and distance. It also has an
  animated speedometer and a fuel gauge that changes colour.
- Screens for the menu, the 3-2-1 countdown, pause and game over.
- The best score is saved to `highscore.dat`.
- The window keeps the correct shape (letterbox) when you resize it, and F switches to fullscreen.

## Controls

| Key | Action |
|-----|--------|
| UP or W | Accelerate |
| DOWN or S | Brake |
| LEFT or A, RIGHT or D | Steer |
| ENTER or SPACE | Start or race again |
| P | Pause or resume |
| R | Restart |
| M | Main menu (from pause or game over) |
| N | Day or night mode |
| F | Fullscreen |
| ESC | Quit |

## Build and run

### Linux (Ubuntu/Debian)

```bash
sudo apt install g++ make freeglut3-dev
```

```bash
make run
```

You can also compile by hand:

```bash
g++ main.cpp -o highway_rush -lglut -lGLU -lGL
```

### Windows (Code::Blocks + freeglut)

1. Install freeglut for MinGW and copy its `include`, `lib` and `freeglut.dll` files into place.
2. Create an empty C++ project and add `main.cpp` to it.
3. Under Project, Build options, Linker settings, add the libraries `freeglut`, `opengl32` and `glu32`.
4. Build and run. Keep `freeglut.dll` next to the `.exe` file.

From a MinGW terminal:

```bash
g++ main.cpp -o highway_rush.exe -lfreeglut -lopengl32 -lglu32
```

### macOS

```bash
clang++ main.cpp -o highway_rush -framework OpenGL -framework GLUT
```

## Computer graphics concepts used

| Concept | Where it is used (function in `main.cpp`) |
|---------|--------------------------------------------|
| Output primitives (`GL_QUADS`, `GL_TRIANGLES`, `GL_POLYGON`, `GL_LINES`, `GL_QUAD_STRIP`) | `drawRect`, `drawRoad`, `drawSedan`, `drawSpeedometer` |
| Circle generation (parametric: x = r cos t, y = r sin t) | `drawCircle`, `drawArc`, `drawGlow` |
| Translation | Every vehicle is drawn in local coordinates, then moved with `glTranslatef` (`drawSedan`, `drawTruck`) |
| Rotation | The car leans when it steers and spins after a crash. The speedometer needle and the pine trees are also rotated (`glRotatef`) |
| Scaling | The coins spin by scaling the x axis (`drawCoin`). The fuel can pulses, oil stains are drawn as ellipses, and the text is scaled |
| Matrix stack | `glPushMatrix` and `glPopMatrix` keep each object's transform separate from the others |
| Animation | `glutTimerFunc` runs about 60 times per second. Motion uses delta time, so the speed does not depend on the frame rate (`timer`, `update`) |
| Alpha blending | Shadows, glass, translucent panels, gradients and particles |
| Additive blending | The night-mode lights (`drawNightLighting`) and the explosion fire (`drawParticles`) |
| Collision detection | Axis-aligned bounding boxes (AABB) in `updatePlaying` |
| Particle system | `spawnExplosion`, `spawnSparkle`, `updateParticles` |
| Keyboard interaction | `keyboardDown`, `keyboardUp`, `specialDown`, `specialUp` |
| Text rendering | GLUT bitmap fonts (`drawText`) and stroke fonts (`drawStroke`) |
| Viewport and projection | `gluOrtho2D` with a letterboxed `glViewport` (`reshape`) |

## Colour palette

The interface uses dark slate panels, a teal accent and muted, natural colours for the road and trees.

| Role | Hex |
|------|-----|
| Panel / background | `#0F172A`, `#1E293B` |
| Text / muted text | `#F1F5F9`, `#94A3B8` |
| Accent (teal) | `#2DD4BF` |
| Warning / danger | `#F59E0B`, `#EF4444` |
| Asphalt | `#343B46` |
| Grass | `#3D6B4F` |
| Player car | `#0EA5E9` |

## Before you submit

Put your own name and student ID in the two lines near the top of `main.cpp`.
They appear on the main menu:

```cpp
static const char* DEVELOPER_NAME = "Your Name";
static const char* STUDENT_ID     = "ID: 000-000-000";
```
