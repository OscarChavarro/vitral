#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
SimpleSceneSnapshot::SimpleSceneSnapshot(
    ArrayList<SimpleBody*>& inSimpleBodies,
    ArrayList<Light*>& inLights,
    Background* inBackgroundRef,
    CameraSnapshot* inCameraSnapshot)
    : backgroundRef(inBackgroundRef), cameraSnapshot(inCameraSnapshot), preparedScene(0)
{
    long int i;
    for (i = 0; i < inSimpleBodies.size(); i++) simpleBodies.add(inSimpleBodies.get(i));
    for (i = 0; i < inLights.size(); i++) lights.add(inLights.get(i));
}

SimpleSceneSnapshot::~SimpleSceneSnapshot()
{
    delete preparedScene;
    preparedScene = 0;
    if ( cameraSnapshot != 0 ) {
        delete cameraSnapshot;
        cameraSnapshot = 0;
    }
}

ArrayList<SimpleBody*>& SimpleSceneSnapshot::getSimpleBodies() { return simpleBodies; }
ArrayList<Light*>& SimpleSceneSnapshot::getLights() { return lights; }
Background* SimpleSceneSnapshot::getBackground() const { return backgroundRef; }
CameraSnapshot* SimpleSceneSnapshot::getCameraSnapshot() const { return cameraSnapshot; }

void SimpleSceneSnapshot::prepare()
{
    if ( getPreparedScene() == 0 ) {
        delete preparedScene;
        preparedScene = new PreparedSimpleScene(simpleBodies);
    }
}

const PreparedSimpleScene* SimpleSceneSnapshot::getPreparedScene() const
{
    return preparedScene != 0 && preparedScene->isUpToDate(simpleBodies) ? preparedScene : 0;
}

const Class SimpleSceneSnapshot::CLASS = { "SimpleSceneSnapshot", &Entity::CLASS };

const Class *
SimpleSceneSnapshot::getClass() const
{
    return &CLASS;
}
