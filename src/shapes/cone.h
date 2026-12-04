#pragma once

#include "shape.h"

class Cone : public Shape
{
protected:
    void setVertexData() override;
    int minParam2() const override { return 3; }

private:
    void makeSlopeSlice(float currentTheta, float nextTheta);
};