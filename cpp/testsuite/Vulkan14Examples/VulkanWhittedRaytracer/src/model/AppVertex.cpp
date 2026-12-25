#include "model/AppVertex.h"

Vector3Df
AppVertex::computeTriangleNormal(
    const AppVertex &v0, const AppVertex &v1, const AppVertex &v2)
{
    return v1.pos.subtract(v0.pos).crossProduct(v2.pos.subtract(v0.pos)).normalized();
}
