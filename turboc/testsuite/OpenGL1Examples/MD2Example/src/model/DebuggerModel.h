#ifndef __MD2_DEBUGGER_MODEL__
#define __MD2_DEBUGGER_MODEL__

#include "vsdk/toolkit/common/VSDK.h"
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
camera), and the element of the model the host selected (NULL for none).

C++ port notes: the model owns its mesh, the skins of the mesh (an `Md2Mesh`
does not own them), its lights and its selection; `setMd2Mesh` and
`setSelection` delete the previous ones.
*/
class DebuggerModel {
private:
    Md2Mesh *md2Mesh;
    Md2ViewerSelection *selection;

    DebuggerModel(const DebuggerModel &other);
    DebuggerModel &operator=(const DebuggerModel &other);

public:
    Camera camera;
    ArrayList<Light*> lights;
    RendererConfiguration qualitySelection;
    double x;
    int selectedObject;

    DebuggerModel();
    ~DebuggerModel();

    /** @return the mesh shown, never NULL (an empty one before a load) */
    Md2Mesh *getMd2Mesh() const;
    /** Takes the mesh and its skins, deleting the previous ones */
    void setMd2Mesh(Md2Mesh *mesh);

    /** @return the selected element, or NULL */
    Md2ViewerSelection *getSelection() const;
    /** Takes the selection (NULL for none), deleting the previous one */
    void setSelection(Md2ViewerSelection *newSelection);
};

#endif
