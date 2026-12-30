#ifndef __VITRAL_OPEN_GL_1_CAMERA_RENDERER__
#define __VITRAL_OPEN_GL_1_CAMERA_RENDERER__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"

class Camera;

class OpenGL1CameraRenderer {
public:
    static Matrix4x4d activate(const Camera* cam);
    static Matrix4x4d activateCenter(const Camera* cam);
    static void draw(const Camera* cam);
    static void draw(const Camera* cam, const Matrix4x4d& projection);
    static void drawVolume(const Camera* cam, const Matrix4x4d& mvp);
    static void dispose();

};

#endif
