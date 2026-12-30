#ifndef __OPEN_GL_1_SELECTION_CORNERS_RENDERER__
#define __OPEN_GL_1_SELECTION_CORNERS_RENDERER__
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
class Camera; class Geometry;
class OpenGL1SelectionCornersRenderer {
public:
    static void draw(Geometry* geometry, Camera* camera, const Matrix4x4d& local = Matrix4x4d::identityMatrix());
    static void draw(const double* minmax, Camera* camera, const Matrix4x4d& local = Matrix4x4d::identityMatrix());
};
#endif
