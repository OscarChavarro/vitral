#ifndef __OPEN_GL_1_LIGHT_RENDERER__
#define __OPEN_GL_1_LIGHT_RENDERER__

class Light;
class Camera;

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "java/util/ArrayList.h"

class Gizmo3DDrawList;

class OpenGL1LightRenderer {
public:
    static void draw(const Light* light);
    static void draw(const Light* light, Camera* camera);
    static void draw(const Light* light, Camera* camera, LightGizmoStyle lightGizmoStyle);
    static void draw(const Light* light, Camera* camera,
                     LightGizmoStyle lightGizmoStyle, BOOLEAN selected);

    static double getScale();
    static void setScale(double newScale);

    static void dispose();

private:
    static double scale;

    static void drawLines(const Matrix4x4d& mvp, const Gizmo3DDrawList& lines);
};

#endif
