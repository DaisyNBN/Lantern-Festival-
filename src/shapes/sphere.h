#pragma once

#include "shape.h"

class Sphere : public Shape
{
protected:
    void setVertexData() override;
    int minParam1() const override { return 2; }
    int minParam2() const override { return 3; }

private:
    void makeWedge(float currentTheta, float nextTheta);
};