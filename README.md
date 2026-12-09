# Lantern-Festival-
CSCI 1230/2230 Final Project

## Final Scene DEMO with Camera Path
https://github.com/user-attachments/assets/fc32a12f-92d8-4441-8898-fd2fda8eddc6


## How to Run
1. Clone the repo and open `CMakeLists.txt` in Qt Creator similar to all the other assignments in this class.
3. Click Upload Scene File and open `scenefiles/final/lantern_festival_with_water_updated(no light).json`. If textures don't load, use `lantern_festival.json` instead.
4. Set Far Plane to 100 so the whole scene is visible.

To see the demo flythrough, load `scenefiles/paths/lantern_flythrough.json` in the Camera Path section, turn on Fog and Depth of Field, tick DoF focuses on path target, and press P.

## Controls
- Drag with the mouse to rotate the camera to look around.
- W, A, S, D to move. Space to go up, Cmd (Mac) or Ctrl (Windows) to go down.
- K adds a camera path keyframe, P plays or pauses the path.
- You will find all the features in the sidebar which scrolls to accommodate all the controls.

## Features

### Water: Normal Mapping, Bump Mapping, Scrolling Textures (Sarah)

The water is its own flat plane with its own shaders. Normal mapping and bump mapping make it react to light like rippling water without moving any vertices, and scrolling textures animate the ripples for more complex movement.

How to verify:
- Switch between normal mapping and bump mapping (only one is on at a time). Both turn the flat water into rippled water; bump mapping builds the ripples from a height map.
- Switch between simple and complex scrolling. Simple slides the ripples in one direction; complex adds a height-based back-and-forth motion.
- Scrolling only affects the water, not other objects.

### HDR, Bloom, Instanced Rendering (Ngan)

The scene renders into a float framebuffer so the lanterns can be brighter than 1.0, then exposure tone mapping and gamma bring it back to the screen. Bloom blurs the brightest parts and adds them back as a glow. Instanced rendering draws all lanterns of the same type and material in one call.

How to verify:
- Exposure: lower is darker, higher is brighter, and bright lanterns stay detailed instead of clipping to white.
- Turn bloom on and off to see the glow around the lanterns. A scene with nothing brighter than 1.0 gets no bloom, which is expected.
- Turn instancing on and off with extra lanterns added. The image looks the same, but the frame time (ms per frame, averaged over 120 frames) drops with instancing on.

### Fog, Depth Buffer, Depth of Field, Camera Path (Ke)

Fog and depth of field both read the depth buffer to know how far away each pixel is. The camera path moves the camera along a smooth spline for the demo.

How to verify, in the Fog / DoF / Camera Path section:
- Visualize Depth Buffer: grayscale depth, near is black and far is white.
- Fog: switch between Linear, Exponential and Exponential² and adjust Density, Start and End. Night Blue is the default color for this scene.
- Depth of Field: adjust Focus, Aperture, Max Blur and Sample Step. Visualize CoC shows blur size, red in front of the focal plane and blue behind it.
- Camera Path: load or save a path, add keyframes with K, and play with P. Loop, Constant speed and Duration change how it plays back.

### Shadow Mapping, Realtime Soft Shadows (Kathleen)

The moon casts shadows from the lanterns onto the water. Each frame renders depth from the moon's point of view into a shadow map, and each pixel checks whether something closer to the moon is blocking it. Soft shadows average nearby shadow tests (PCF) so the edges fade smoothly.

How to verify, in the Shadows section:
- Enable Shadows: turn off and on to see the lantern shadows on the water.
- Shadow Map Size: 256 is blocky, 4096 is sharp.
- PCF Radius: with Softness above 0, raising it from 0 to 5 smooths the edges.
- Softness: how wide the soft edge is. Keep it at or below about 0.18 at PCF 6 to avoid banding.
- Bias: a small margin that stops surfaces from shadowing themselves (it barely shows in our scene because the water, the only big flat surface where acne would appear, is skipped in the shadow pass and can't shadow itself)

Recommended: Map Size 4096, PCF 5, Softness 0.15, Bias 0.0020.

## Existing Code, Libraries and Assets

- No third-party libraries beyond what the CS 1230 stencil provides like Qt, GLM, and GLEW.
- The merged renderer started from Kathleen's Project 6 using her Project 5 realtime implementation. Each of us also reused code from our own Project 5/6 and Lab 11 for our features.
- The water normal map comes from the [three.js repository](https://github.com/mrdoob/three.js/blob/dev/examples/textures/waternormals.jpg). The water height map was generated with GPT using that normal map as a reference.
- The lantern festival scene and the handwritten wish texture were made by Ngan.
- References: LearnOpenGL (HDR, Bloom, Instancing).
- AI use: Sarah used GPT-6 for docstrings, the water parsing code, the height map, and the complex scrolling animation.
  
## Known Bugs
- The shadow map covers the whole scene, so hard shadows look a bit blocky. Soft shadows at 4096 hide most of it.
- High Softness with low PCF Radius shows banded rings around shadows.
- On Mac, a uniform array can only hold 250 matrices, so instanced batches larger than that are drawn in chunks of 250. This isn't a visible bug, just a limit.
