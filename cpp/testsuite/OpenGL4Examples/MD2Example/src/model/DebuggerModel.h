#ifndef __MD2_EXAMPLE_DEBUGGER_MODEL__
#define __MD2_EXAMPLE_DEBUGGER_MODEL__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"

class Light;
class Md2Mesh;
class Md2ViewerSelection;

/**
The state of `Md2AssetViewer`: the MD2 mesh, the camera looking at it from a
hundred units along -Y, three white point lights, the renderer configuration
the quality keys edit, the index of the object the XYZ keys move (-1 for the
camera), and the element of the model the host selected (null for none).

C++ port of Java's `model.DebuggerModel`. C++ port notes: the model owns its
mesh, its lights and its selection (`setMd2Mesh` and `setSelection` delete
the previous ones), and the skins of its mesh; the fields of Java that the
example does not use (`scene`, `point0` to `point2`) are left out.
*/
class DebuggerModel {
public:
    Camera camera;
    java::ArrayList<Light*> lights;
    RendererConfiguration qualitySelection;
    Md2Mesh* md2Mesh;

    double x;
    int selectedObject;
    Md2ViewerSelection* selection;

    DebuggerModel();
    ~DebuggerModel();

    /// Replaces the mesh (owned), deleting the previous one and its skins
    void setMd2Mesh(Md2Mesh* mesh);
    /// Replaces the selection (owned, or null), deleting the previous one
    void setSelection(Md2ViewerSelection* newSelection);

private:
    DebuggerModel(const DebuggerModel& other);
    DebuggerModel& operator=(const DebuggerModel& other);

    static void deleteMesh(Md2Mesh* mesh);
};

#endif
