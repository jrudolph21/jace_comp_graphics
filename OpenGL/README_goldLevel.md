# Computer Graphics Gold Level Project — Interactive Football Kicking Game

An interactive C++/OpenGL stadium featuring multiple-lights, Blinn-Phong shading, shadow mapping, textured materials, a free-moving camera, and a launching football :)

## Build

Clone this GitHub repo: https://github.com/jrudolph21/jace_comp_graphics.git

From the `starterCode/buildVCPkg` directory, using Git Bash:

```bash
cmake --build .
```


## Run

Make sure you move these files into you build `buildVCPkg` folder:

`gitHub_shaderFiles/test_fragmentShader_bp_texture.glsl`
`gitHub_shaderFiles/test_fragmentShader_depth.glsl`
`gitHub_shaderFiles/test_vertexShader_PrepForPerFragmentTexture.glsl`
`gitHub_shaderFiles/test_vertexShader_depth.glsl`

Then run:
```bash
./OpenGL/Debug/goldLevel.exe --input ../sceneData/footballScene.json
```

Replace the example scene path with the actual final stadium JSON path in the repository. 

## Controls

| Input | Action |
| --- | --- |
| W / S | Move forward / backward |
| A / D | Strafe left / right |
| Space | Move upward |
| Left Shift | Move downward |
| Mouse | Rotate camera while captured |
| Right mouse button | Release the cursor |
| Left mouse button inside the focused window | Capture the cursor again |
| F | Launch the football using the current aiming angle (also prints FPS in the reviewed code) |
| B | Reset the football |
| R / T | Start / stop configured orbital animation, if present |
| Escape | Close the window |

