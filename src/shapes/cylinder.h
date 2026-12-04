#pragma once

#include "shape.h"

class Cylinder : public Shape
{
protected:
    void setVertexData() override;
    int minParam2() const override { return 3; }

private:
    void makeSideSlice(float currentTheta, float nextTheta);
};