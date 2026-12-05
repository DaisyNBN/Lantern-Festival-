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
};


// The global Settings object, will be initialized by MainWindow
extern Settings settings;

#endif // SETTINGS_H
