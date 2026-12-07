#ifndef SETTINGS_H
#define SETTINGS_H

#include <string>

struct Settings {
    std::string sceneFilePath;
    int shapeParameter1 = 1;
    int shapeParameter2 = 1;
    float nearPlane = 1;
    float farPlane = 1;
    bool perPixelFilter = false;
    bool kernelBasedFilter = false;
    // shadow controls
    bool  shadowsEnabled = true;
    int   pcfRadius = 2;        // 0 = hard shadows
    int   shadowMapSize = 2048;
    float shadowBias = 0.002f;
    // how wide the soft edge is, in world units
    float shadowSoftness = 0.15f;

    bool hdr = true;          // tone mapping on/off
    bool bloom = true;        // bloom on/off
    float exposure = 1.0f;    //default exposure

    bool instancing = true;   // instanced rendering on/off
    int lanternCount = 0;

    // Depth buffer view (Ke)
    bool showDepth = false;

    // Fog (Ke)
    bool fogEnabled = false;
    int fogMode = 1;               // 0 = linear, 1 = exp, 2 = exp^2
    float fogDensity = 0.02f;      // tuned for the lantern scene (lanterns up to ~60 units away)
    float fogStart = 5.f;
    float fogEnd = 40.f;
    float fogColor[3] = {0.01f, 0.015f, 0.035f};   // night blue (dark: it gets brightened by tone mapping + gamma)

    // Depth of field (Ke)
    bool dofEnabled = false;
    bool showCoC = false;
    float focusDist = 10.f;        // eye-space distance in focus
    float aperture = 0.3f;         // blur growth away from the focal plane (0 = everything sharp)
    float maxBlur = 8.f;           // max blur radius, pixels
    float dofSampleStep = 1.f;     // spiral spacing; smaller = more samples

    // Camera path (Ke)
    bool pathLoop = true;          // closed spline + wrap-around playback
    bool pathConstantSpeed = true; // arc-length parameterization
    bool pathAutoFocus = false;    // DoF focus distance = distance to the path's look target
    float pathDuration = 15.f;     // seconds for one pass over the whole path

    // sarah
    // Normal mapping, bump mapping, scrolling textures
    bool useNormalMapping = false;
    bool useBumpMapping = false;
    float bumpStrength = 0.07f; // hardcoded
    bool useSimpleScroll = false;
    bool useComplexScroll = false;
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
