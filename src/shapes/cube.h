#pragma once

#include "shape.h"

class Cube : public Shape
{
protected:
    void setVertexData() override;

private:
    void makeFace(glm::vec3 topLeft, glm::vec3 topRight,
                  glm::vec3 bottomLeft, glm::vec3 bottomRight);
};
