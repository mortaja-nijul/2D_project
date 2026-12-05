# The Jungle Book — 2D Computer Graphics Project

An interactive 2D animated scene inspired by *The Jungle Book*, written in C++ using OpenGL and GLUT. This project demonstrates foundational rasterization algorithms, 2D affine transformations, and real-time frame animation without relying on external sprite assets.

## Features

### Scene & Animation
* **Characters:** Mowgli walks continuously across the jungle floor with swinging limbs while Baloo the Bear waddles behind him.
* **Dynamic Environment:** Birds flap across the sky, clouds drift overhead, flowers spin in place, and trees gently pulse.
* **Day / Night Cycle:** Toggle between a bright gradient daytime sky with a smiling sun and an indigo night sky featuring a crescent moon, stars, and twinkling fireflies.
* **Weather System:** Toggleable rainfall rendered with diagonal rain streaks.

### Rasterization Algorithms Implemented
* **DDA Line Algorithm (`ddaLine`):** Used for rain streaks, hanging jungle vines, river ripples, and firefly glow halos.
* **Bresenham’s Line Algorithm (`bresenhamLine`):** Used for tree trunks, the ground horizon, sun rays, bird wings, and character limbs.
* **Midpoint Circle Algorithm (`midpointCircle`):** Used for both outline and scanline-filled circles, including the sun, crescent moon, clouds, tree canopies, flower petals, and character heads/bodies.

### 2D Geometric Transformations
* **Translation:** Continuous horizontal movement for Mowgli, Baloo, birds, clouds, and the sun's arc.
* **Rotation:** Continuous spinning animation for the 6-petal jungle flowers.
* **Scaling:** Subtle pulsing effect applied to the trees, plus size variation across the forest.
* **Reflection:** X-axis reflection (`glScalef(1.0f, -1.0f, 1.0f)`) used to render a tree's reflection on the river surface.
* **Shear:** Custom transformation matrix applied along the X-axis to simulate wind swaying the grass blades.

## Controls

| Key | Action |
| :--- | :--- |
| **`R`** | Toggle rain on/off |
| **`N`** | Toggle Day / Night mode |
| **`+`** | Increase animation speed (up to `4.0x`) |
| **`-`** | Decrease animation speed (down to `0.5x`) |
| **`ESC`** | Exit the application |

## Build & Run

### Prerequisites
* A C++ compiler (`g++` or `clang++`)
* OpenGL and GLUT / FreeGLUT development libraries

### macOS
```bash
g++ jungle_book_mac.cpp -o jungle_book -DGL_SILENCE_DEPRECATION -framework OpenGL -framework GLUT -lm
./jungle_book
