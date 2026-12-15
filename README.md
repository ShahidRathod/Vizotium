# Vizotium

I want to build something valuable. I also want to learn how things actually work instead of only learning which function to call. Vizotium is my attempt at doing both together.

It is a gradient descent visualizer. There is a 3D loss surface, and you can drop optimizers on it and watch them travel down. Plain GD, Momentum, RMSProp, AdaGrad and Adam are supported. Instead of reading the update rules and imagining them in your head, you get to see the difference on screen.

## Why build it from scratch

The easy way is to take a plotting library, pass some data, and be done. You get a graph, sure, but you learn the library, not the subject. So I decided to do it from scratch only. OpenGL setup, shaders, buffers, surface generation, optimizer updates, text rendering, the UI, all of it written here. It is slower, and it breaks more often, but that is exactly where the learning is. Every time something fails you have to understand why, and that understanding stays with you.

That is the whole point of the project. The tool should be useful, but for me the bigger value is what building it teaches.

## What is inside

- A 200 x 200 loss surface with a coordinate grid.
- Optimizers that start at a point and move down the surface.
- Plain GD, Momentum, RMSProp, AdaGrad and Adam, so you can compare them.
- A free-fly camera to look at the landscape from any angle.
- A UI that is also built here: frames and borders, text with FreeType, labels, buttons, text inputs, sliders and editable numeric fields.

Third-party libraries are kept to the basics: GLFW, GLAD, GLM and FreeType. Everything else is written in the repo.

## Controls

| Input | Action |
|---|---|
| `W` / `A` / `S` / `D` | Move camera |
| `Left Alt` / `Space` | Move camera down / up |
| Mouse | Look around |
| `Up` / `Down` | Zoom |
| `M` | Toggle UI mode |
| `Left Shift` | Add an optimizer at the cursor |
| `Right Shift` | Remove all optimizers |
| `Enter` | Generate a new random field |
| `Left Arrow` | Reset the scene |
| `Backspace` | Pause / resume optimization |
| `Right Alt` | Step optimization once |
| `End` | Quit |

## Building

Windows with Visual Studio:

1. Install the **Desktop development with C++** workload.
2. Make sure **GLFW**, **GLAD** and **GLM** are available on the include and library path.
3. Restore **FreeType** from the included `vcpkg.json`.
4. Open `Vizotium.vcxproj` and build `Debug | x64` (or `Release | x64`).

FreeType and its dependencies come through vcpkg. The rest is linked by the Visual Studio project.

## Status

This is still a work in progress. Some parts are rough and some things are being reworked, especially the UI. But it runs, and I understand how it runs. That matters more to me than having a polished demo.
