#include "sceneparser.h"
#include "scenefilereader.h"
#include <glm/gtx/transform.hpp>

#include <chrono>
#include <iostream>

//recursive helper for traversing the scene graph
static void traverse(SceneNode* node, glm::mat4 ctm, RenderData& renderData){
    for (SceneTransformation* t : node->transformations){
        switch (t->type) {
        case TransformationType::TRANSFORMATION_TRANSLATE:
            ctm = ctm * glm::translate(t->translate);
            break;
        case TransformationType::TRANSFORMATION_SCALE:
            ctm = ctm * glm::scale(t->scale);
            break;
        case TransformationType::TRANSFORMATION_ROTATE:
            ctm = ctm * glm::rotate(t->angle, t->rotate);
            break;
        case TransformationType::TRANSFORMATION_MATRIX:
            ctm = ctm * t->matrix;
            break;
        }
    }
    for (ScenePrimitive* prim : node->primitives) {
        renderData.shapes.push_back(RenderShapeData{*prim, ctm});
    }

    for (SceneLight* light : node->lights) {
        SceneLightData ld;
        ld.id = light->id;
        ld.type = light->type;
        ld.color = light->color;
        ld.function = light->function;
        ld.penumbra = light->penumbra;
        ld.angle = light->angle;
        ld.width = light->width;
        ld.height = light->height;
        ld.pos = ctm * glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
        ld.dir = ctm * glm::vec4(glm::vec3(light->dir), 0.0f);
        renderData.lights.push_back(ld);
    }

    for (SceneNode* child : node->children) {
        traverse(child, ctm, renderData);
    }
}

bool SceneParser::parse(std::string filepath, RenderData &renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    // TODO: Use your Lab 5 code here
    renderData.globalData = fileReader.getGlobalData();
    renderData.cameraData = fileReader.getCameraData();
    renderData.shapes.clear();
    renderData.lights.clear();

    SceneNode* root = fileReader.getRootNode();
    traverse(root, glm::mat4(1.0f), renderData);

    // sarah
    renderData.waterData = fileReader.getWaterData();

    return true;
}
