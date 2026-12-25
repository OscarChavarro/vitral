#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/common/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/geometry/surface/Md2Mesh.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/gui/viewer/md2/Md2ViewerSelection.h"
#include "vsdk/toolkit/media/image/Image.h"
#include "model/DebuggerModel.h"

DebuggerModel::DebuggerModel()
    : md2Mesh(new Md2Mesh()), x(0), selectedObject(-1), selection(nullptr)
{
    camera.setPosition(Vector3Dd(0, -100, 0));
    camera.setFarPlaneDistance(4000);

    Light* lightOne = new PointLight(Vector3Dd(65, 20, 20), ColorRgb(1, 1, 1));
    lightOne->setId(0);
    lights.add(lightOne);

    Light* lightTwo = new PointLight(Vector3Dd(20, 20, 10), ColorRgb(1, 1, 1));
    lightTwo->setId(1);
    lights.add(lightTwo);

    Light* lightThree = new PointLight(Vector3Dd(0, -20, 20), ColorRgb(1, 1, 1));
    lightThree->setId(2);
    lights.add(lightThree);
}

DebuggerModel::~DebuggerModel()
{
    setSelection(nullptr);
    deleteMesh(md2Mesh);
    md2Mesh = nullptr;
    for ( long i = 0; i < lights.size(); i++ ) {
        delete lights.get(i);
    }
    lights.clear();
}

void DebuggerModel::setMd2Mesh(Md2Mesh* mesh)
{
    if ( mesh == md2Mesh ) {
        return;
    }
    deleteMesh(md2Mesh);
    md2Mesh = mesh;
}

void DebuggerModel::setSelection(Md2ViewerSelection* newSelection)
{
    if ( newSelection == selection ) {
        return;
    }
    delete selection;
    selection = newSelection;
}

void DebuggerModel::deleteMesh(Md2Mesh* mesh)
{
    if ( mesh == nullptr ) {
        return;
    }
    for ( long i = 0; i < mesh->getSkins().size(); i++ ) {
        delete mesh->getSkins().get(i);
    }
    mesh->getSkins().clear();
    delete mesh;
}
