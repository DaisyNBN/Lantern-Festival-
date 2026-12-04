## Project 6: Final Project Gear Up

The project handout can be found [here](https://cs1230.graphics/projects/final/gear-up).
**Features:** HDR, Bloom, Instanced Rendering
**Scene:** `scenefiles/final/lantern_festival.json` · **Images:** `student_outputs/final/` · **Video:** [link]

### Test Cases

1. HDR
The scene is drawn into a float FBO (`GL_RGBA16F`), so values above 1.0 are kept. Then exposure tone mapping, `1 - exp(-color * exposure)`, and gamma 2.2. 
The guide introduces two method and I prefer using exposure (adjustable) instead of Reinhard because it works better for dark background with bright objects (our final project scene)
 
| Exposure 0.5 | Exposure 1.0 | Exposure 2.0 |
|---|---|---|
| ![](student_outputs/final/lantern_festival_HDR_ON_exposure0.5.png) | ![](student_outputs/final/lantern_festival_HDR__ON_exposure1.png) | ![](student_outputs/final/lantern_festival_HDR_ON_exposure2.0.png) |
| ![](student_outputs/final/chess_HDR_ON_exposure0.5.png) | ![](student_outputs/final/chess_default.png) | ![](student_outputs/final/chess_HDR_ON_exposure2.0.png) |
2. Bloom
I followed the guide's two-pass (horizontal then vertical) Gaussian blur, because splitting the blur into two directions is much cheaper than a full 2D blur. I used 20 passes instead of 10 to get a softer, wider glow around the lanterns.
 
| Bloom OFF | Bloom ON | Bloom ON, tone mapping OFF |
|---|---|---|
| ![](student_outputs/final/lantern_festival_HDR__ON_exposure1.png) | ![](student_outputs/final/lantern_festival_HDR_Bloom_ON_exposure1.0.png) | ![](student_outputs/final/lantern_festival_HDR_OFF_Bloom_ON.png) |

 
**Edge case:** a scene with nothing brighter than 1.0 gets no bloom at all, which is correct. Bloom is applied when I make the spot lights brighter, about 5× each

| Before (OG spot_light_2.json) | After (updated spot_light_2.json)|
|---|---|
| ![](student_outputs/final/spot_light_2_updated_default.png) | ![](student_outputs/final/spot_light_2_updated_HDR_Bloom_ON.png) | 

 
 
3. Instanced Rendering
The guide shows uniform arrays and instanced arrays. I picked **uniform arrays + `gl_InstanceID`** because it's simpler: it needs no extra VBO or vertex attributes, and shapes with the same type and material are drawn in one call. My Mac only allows 250 matrices per uniform array, so bigger batches are drawn in chunks of 250.

| Lanterns | Instancing ON | Instancing OFF |
|---|---|---|
| 0 | ![](student_outputs/final/lantern_festival_Instancing_default_ON.png) | ![](student_outputs/final/lantern_festival_Instancing_default_OFF.png) |
| 500 | ![](student_outputs/final/lantern_festival_Instancing_500_ON.png) | ![](student_outputs/final/lantern_festival_Instancing_500_OFF.png) |
| 3000 | ![](student_outputs/final/lantern_festival_Instancing_3000_ON.png) | ![](student_outputs/final/lantern_festival_Instancing_3000_OFF.png) |
 
Both ON vs OFF look similar, render time just faster. Average render time (ms per frame, averaged over 120 frames):
 
| Lanterns (default is 42 lanterns) | Shapes (each lantern is cylinder + sphere) | ON | OFF |
|---|---|---|---|---|
| 0 | 86 | 2.6 | 4.2 |
| 100 | 286 | 3.3 | 7.5 |
| 500 | 1086 | 6.0 | 16.2 |
| 3000 | 6086 | 23.6 | 35.0 |


### Design Choices

Developed from Project 5 and Lab 11

proj6-daisynbn/
├── CMakeLists.txt                  
├── src/
│   ├── main.cpp
│   ├── mainwindow.h/.cpp           
│   ├── settings.h/.cpp            
│   │
│   ├── realtime.h                  ★ all members (P5 + FBO + bloom + instancing + timing)
│   ├── realtime.cpp                ★Project 5 core: init, paintGL, renderScene, camera, uniforms
│   ├── realtime_hdrbloom.cpp       ★ makeFBO, blurBrightParts, paintTexture
│   ├── realtime_instancing.cpp     ★ buildBatches, renderBatches, addGeneratedLanterns
│   ├── realtime_timing.cpp         ★ timedRenderScene (ms per frame, avg of 120)
│   │
│   ├── fbo.h/.cpp                  ★ FBO class (float, 2 color attachments) + FullscreenQuad (Lab 11)
│   ├── glmesh.h/.cpp                 ★ added drawInstanced
│   ├── shapes.h/.cpp                
│   ├── camera.h/.cpp                 
│   ├── texture.h/.cpp               ★ load image → GL texture (Project 5 texture mapping)
│   └── utils/                       
│
├── resources/shaders/
│   ├── default.vert                ★ + instanceModels[250], gl_InstanceID
│   ├── default.frag                ★ Phong, no clamp, + brightColor output (bloom)
│   ├── texture.vert                ★ fullscreen quad
│   ├── texture.frag                ★ final pass: + bloom, tone map, gamma
│   └── blur.frag                   ★ Gaussian blur (one direction per pass)
│
├── scenefiles/
│   ├── final/lantern_festival.json ★ final project scene
│   └── textures/lantern_wish.png   ★ my handwritten wish texture
└── student_outputs/final/          ★ saved images

### Collaboration/References
LearnOpenGL: HDR, Bloom, Instancing
Lab 11 (FBOs, fullscreen quad, texture slots)
My Project 5 (camera, shapes, Phong lighting, texture mapping)

### Known Bugs

### Extra Credit
