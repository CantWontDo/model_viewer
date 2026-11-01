# model_viewer
# Project Name

Visualizes a .obj 3D model efficiently and lets you look at it at different angles.

## The Problem

I am interested in game development, so there are times when I want to preview 3D models that I pull from the internet. However, my laptop has very low specs, and it is a pain to have to pay the performance cost of using a full 3D tool like Blender when all I want to do is see how the model might look in-game.

## How It Works

I read in the model data from a .obj file specified through the command line and render it using a graphics api like DirectX or OpenGL. Then, I enter a user loop that constantly polls for mouse inputs to rotate the model. 
<img width="712" height="657" alt="flowchart" src="https://github.com/user-attachments/assets/49e3739b-8e12-4b33-8b0a-87d049b1f8e3" />

## Tech Stack

- **Language:** C/C++
- **Libraries:** DirectX, HandmadeMath

## Setup

```bash
git clone https://github.com/CantWontDo/model-viewer
cd src
./build.sh   
```

## Usage

Takes one argument of a .obj file that will be rendered.

```bash
model-viewer *.obj
```

## Roadmap

- [ ] Skeletal animation
- [ ] Custom textures
- [ ] Multiple views (ex: Wireframe)
- [ ] Cross platform (not just Windows)

## Author

Rahul Pardeshi
