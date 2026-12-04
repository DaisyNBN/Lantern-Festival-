// GUIDE: https://learnopengl.com/Advanced-OpenGL/Instancing
#include "realtime.h"
#include "settings.h"
#include <algorithm>
#include <iostream>
#include <random>
using namespace Parsing;

//Instancing: two materials look identical -> their shapes can share one instanced draw
static bool sameMaterial(const SceneMaterial &a, const SceneMaterial &b) {
    return a.cAmbient == b.cAmbient && a.cDiffuse == b.cDiffuse &&
           a.cSpecular == b.cSpecular && a.shininess == b.shininess &&
           a.textureMap.isUsed == b.textureMap.isUsed &&
           a.textureMap.filename == b.textureMap.filename &&
           a.textureMap.repeatU == b.textureMap.repeatU &&
           a.textureMap.repeatV == b.textureMap.repeatV &&
           a.blend == b.blend;
}

//group scene shapes by (primitive type, material)
void Realtime::buildBatches() {
    m_batches.clear();
    for (const RenderShapeData &s : m_renderData.shapes) {
        if (m_meshes.find(s.primitive.type) == m_meshes.end()) continue;
        const SceneMaterial &m = s.primitive.material;

        // find a batch with the same type + material
        int found = -1;
        for (int i = 0; i < (int)m_batches.size(); i++) {
            if (m_batches[i].type == s.primitive.type && sameMaterial(m_batches[i].material, m)) {
                found = i;
                break;
            }
        }
        // none yet -> start a new batch
        if (found == -1) {
            InstanceBatch b;
            b.type = s.primitive.type;
            b.material = m;
            if (m.textureMap.isUsed) {
                auto it = m_textures.find(m.textureMap.filename);
                if (it != m_textures.end()) b.texId = it->second;
            }
            m_batches.push_back(b);
            found = (int)m_batches.size() - 1;
        }
        m_batches[found].models.push_back(s.ctm);
    }
    // std::cout << m_renderData.shapes.size() << " shapes -> "
    //           << m_batches.size() << " batches" << std::endl;
}

// instancing ON: set material once per batch, upload
void Realtime::renderBatches() {
    glUniform1i(loc("useInstancing"), true);
    for (const InstanceBatch &b : m_batches) {
        setMaterialUniforms(b.material, b.texId);
        GLMesh &mesh = m_meshes[b.type].mesh;
        int total = (int)b.models.size();
        for (int start = 0; start < total; start += MAX_INSTANCES) {
            int n = std::min(MAX_INSTANCES, total - start);
            glUniformMatrix4fv(loc("instanceModels"), n, GL_FALSE, &b.models[start][0][0]);
            mesh.drawInstanced(n);
        }
    }
    glUniform1i(loc("useInstancing"), false);
}

static glm::mat4 translateM(glm::vec3 t) { glm::mat4 m(1.f); m[3] = glm::vec4(t, 1.f); return m; }
static glm::mat4 scaleM(glm::vec3 s)     { glm::mat4 m(1.f); m[0][0] = s.x; m[1][1] = s.y; m[2][2] = s.z; return m; }
static glm::mat4 rotateYM(float a) {
    glm::mat4 m(1.f);
    m[0][0] = cos(a); m[0][2] = -sin(a);
    m[2][0] = sin(a); m[2][2] = cos(a);
    return m;
}

//hard-coded lanterns for the festival: added to the scene's shape list so they get batched too
void Realtime::addGeneratedLanterns() {
    m_renderData.shapes.resize(m_sceneShapeCount);   // remove old generated ones
    m_lastLanternCount = settings.lanternCount;

    const std::string wish = "scenefiles/textures/lantern_wish.png";
    SceneMaterial paper{};
    paper.cAmbient = glm::vec4(3.2f, 1.5f, 0.45f, 1.f);
    paper.cDiffuse = glm::vec4(0.5f, 0.25f, 0.08f, 1.f);
    paper.shininess = 1.f;
    paper.textureMap.isUsed = true;
    paper.textureMap.filename = wish;
    paper.textureMap.repeatU = 1.f;
    paper.textureMap.repeatV = 1.f;
    paper.blend = 1.f;

    SceneMaterial flame{};
    flame.cAmbient = glm::vec4(9.f, 5.f, 1.6f, 1.f);
    flame.shininess = 1.f;

    std::mt19937 rng(1230);
    std::uniform_real_distribution<float> rand01(0.f, 1.f);
    for (int i = 0; i < settings.lanternCount; i++) {
        float depth  = 0.f + rand01(rng) * 100.f;
        float spread = 12.f + depth * 1.0f;
        float x = (rand01(rng) * 2.f - 1.f) * spread;
        float y = 3.f + rand01(rng) * (8.f + depth * 0.5f);
        float s = 0.8f + rand01(rng) * 0.4f;
        float a = rand01(rng) * 6.2832f;
        glm::mat4 base = translateM({x, y, -depth}) * rotateYM(a) * scaleM(glm::vec3(s));

        RenderShapeData p;
        p.primitive.type = PrimitiveType::PRIMITIVE_CYLINDER;
        p.primitive.material = paper;
        p.ctm = base * translateM({0.f, 0.6f, 0.f}) * scaleM({0.6f, 1.f, 0.6f});
        m_renderData.shapes.push_back(p);

        RenderShapeData f;
        f.primitive.type = PrimitiveType::PRIMITIVE_SPHERE;
        f.primitive.material = flame;
        f.ctm = base * translateM({0.f, 0.08f, 0.f}) * scaleM(glm::vec3(0.13f));
        m_renderData.shapes.push_back(f);
    }

    if (settings.lanternCount > 0 && !m_textures.count(wish))
        m_textures[wish] = loadTexture(wish);
}