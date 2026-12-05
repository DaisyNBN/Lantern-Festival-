//compare render time with instancing ON vs OFF
#include "realtime.h"
#include "settings.h"
#include <iostream>

//draw the scene + measure how long it takes, print the average every 120 frames
void Realtime::timedRenderScene() {
    glFinish();                                  // wait for old GPU work first
    QElapsedTimer frameTimer;
    frameTimer.start();

    renderScene();

    glFinish();                                  // wait until the GPU is really done
    m_timeSum += frameTimer.nsecsElapsed() / 1e6;    // ns -> ms
    m_timeFrames++;

    if (m_timeFrames == 120) {                   // ~2 sec at 60 fps
        std::cout << "shapes=" << m_renderData.shapes.size()
                  << " batches=" << m_batches.size()
                  << " instancing=" << (settings.instancing ? "ON" : "OFF")
                  << " avg=" << m_timeSum / m_timeFrames << " ms" << std::endl;
        m_timeSum = 0.0;
        m_timeFrames = 0;
    }
}