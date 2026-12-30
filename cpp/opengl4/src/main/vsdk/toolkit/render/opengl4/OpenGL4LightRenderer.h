#ifndef __OPEN_GL_4_LIGHT_RENDERER__
#define __OPEN_GL_4_LIGHT_RENDERER__

class Light;
class Camera;

#include "vsdk/toolkit/gui/gizmo/LightGizmoStyle.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "java/util/ArrayList.h"


class Gizmo3DDrawList;

class OpenGL4LightRenderer {
public:
    /**
    Activates a copy of the light for the renderers that take the lights
    from the active ones instead of as a parameter (i.e.
    `OpenGL4PolyhedralBoundedSolidRenderer`). A light with the id of an
    already active one replaces it.
    @param light light to activate, or null to do nothing
    */
    static void activate(const Light* light);

    /**
    Forgets all the lights activated so far, so `getActiveLights` reports
    the default light until other lights are activated.
    */
    static void deactivateAll();

    /**
    @param outLights receives copies (owned by the caller) of the active
    lights, in activation order, or of the default light if none is active
    */
    static void getActiveLights(java::ArrayList<Light*>& outLights);

    static void draw(const Light* light);
    static void draw(const Light* light, Camera* camera);
    static void draw(const Light* light, Camera* camera, LightGizmoStyle lightGizmoStyle);
    static void draw(const Light* light, Camera* camera,
                     LightGizmoStyle lightGizmoStyle, bool selected);

    static double getScale();
    static void setScale(double newScale);

    static void dispose();

private:
    /// Copies of the active lights by id, in activation order (Java uses a
    /// `LinkedHashMap`)
    class ActiveLight {
      public:
        int id;
        Light* light;
        // Only used by ArrayList
        ActiveLight() : id(0), light(nullptr) {}
        ActiveLight(int id, Light* light) : id(id), light(light) {}
    };
    static java::ArrayList<ActiveLight> activeLights;
    static Light* defaultLight();

    static double scale;
    static unsigned int vao;
    static unsigned int vboPositions;
    static unsigned int vboColors;
    static unsigned int program;

    static bool initIfNeeded();
    static unsigned int compileShader(unsigned int type, const char* source);
    static void drawLines(const Matrix4x4d& mvp, const Gizmo3DDrawList& lines);
};

#endif
