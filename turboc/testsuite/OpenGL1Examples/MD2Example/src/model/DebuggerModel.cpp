#include <stddef.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/Light.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "model/DebuggerModel.h"

static void
deleteMesh(Md2Mesh *mesh)
{
    long i;

    if ( mesh == NULL ) {
        return;
    }
    for ( i = 0; i < mesh->getSkins().size(); i++ ) {
        delete mesh->getSkins().get(i);
    }
    delete mesh;
}

DebuggerModel::DebuggerModel():
    md2Mesh(new Md2Mesh()), selection(NULL), camera(), lights(),
    qualitySelection(), x(0.0), selectedObject(-1)
{
    static const double positions[3][3] = {{65, 20, 20}, {20, 20, 10}, {0, -20, 20}};
    int i;

    camera.setPosition(Vector3Dd(0, -100, 0));
    camera.setFarPlaneDistance(4000);
    for ( i = 0; i < 3; i++ ) {
        Light *light = new PointLight(Vector3Dd(positions[i][0], positions[i][1],
                                                positions[i][2]), ColorRgb(1, 1, 1));
        light->setId(i);
        lights.add(light);
    }
}

DebuggerModel::~DebuggerModel()
{
    long i;

    for ( i = 0; i < lights.size(); i++ ) {
        delete lights.get(i);
    }
    delete selection;
    deleteMesh(md2Mesh);
}

Md2Mesh *
DebuggerModel::getMd2Mesh() const
{
    return md2Mesh;
}

void
DebuggerModel::setMd2Mesh(Md2Mesh *mesh)
{
    if ( mesh == md2Mesh ) {
        return;
    }
    deleteMesh(md2Mesh);
    md2Mesh = mesh != NULL ? mesh : new Md2Mesh();
}

Md2ViewerSelection *
DebuggerModel::getSelection() const
{
    return selection;
}

void
DebuggerModel::setSelection(Md2ViewerSelection *newSelection)
{
    if ( newSelection == selection ) {
        return;
    }
    delete selection;
    selection = newSelection;
}
