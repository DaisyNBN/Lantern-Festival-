#include "sceneparser.h"
#include <glm/gtx/transform.hpp>
#include "scenefilereader.h"

#include <chrono>
#include <iostream>

using namespace Parsing;

glm::mat4 SceneParser::getTransformMatrix(SceneTransformation* t) {
    switch (t->type) {
    case TransformationType::TRANSFORMATION_TRANSLATE:
        return glm::translate(t->translate);
    case TransformationType::TRANSFORMATION_SCALE:
        return glm::scale(t->scale);
    case TransformationType::TRANSFORMATION_ROTATE:
        return glm::rotate(t->angle, t->rotate);
    case TransformationType::TRANSFORMATION_MATRIX:
        return t->matrix;
    default:
        return glm::mat4(1.f);
    }
}

void SceneParser::traverse(SceneNode* node, glm::mat4 ctm, RenderData& renderData) {
    //add this node's transforms to ctm
    for (SceneTransformation* t : node->transformations) {
        ctm = ctm * getTransformMatrix(t);
    }

    //save each shape with the current ctm
    for (ScenePrimitive* prim : node->primitives) {
        RenderShapeData shape;
        shape.primitive = *prim; //copy the primitive's data (type, material)
        shape.ctm = ctm;         // stamp it with its final transform
        renderData.shapes.push_back(shape);
    }

    //save each light, moved into world space by ctm
    for (SceneLight* light : node->lights) {
        SceneLightData l;
        l.id = light->id;
        l.type = light->type;
        l.color = light->color;
        l.function = light->function;
        l.penumbra = light->penumbra;
        l.angle = light->angle;
        l.width = light->width;
        l.height = light->height;
        l.pos = ctm * glm::vec4(0.f, 0.f, 0.f, 1.f); //w=1 a point so ctm actually move the light
        l.dir = ctm * light->dir; //w=0 rotated and scaled but not translated
        renderData.lights.push_back(l);
    }

    //recurse into children with the updated ctm
    for (SceneNode* child : node->children) {
        traverse(child, ctm, renderData);
    }
}

bool SceneParser::parse(std::string filepath, RenderData& renderData) {
    ScenefileReader fileReader = ScenefileReader(filepath);
    bool success = fileReader.readJSON();
    if (!success) {
        return false;
    }

    // Task 10: populate renderData with global data, lights, and camera data
    renderData.globalData = fileReader.getGlobalData();

    renderData.cameraData = fileReader.getCameraData();

    // Task 11: populate renderData's list of primitives and their transforms.
    //          This will involve traversing the scene graph, and we recommend
    //          you create a helper function to do so!
    // Task 11
    renderData.shapes.clear();
    renderData.lights.clear();
    SceneNode* root = fileReader.getRootNode();
    traverse(root, glm::mat4(1.f), renderData);
    return true;
}