#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
SimpleSceneSnapshot::SimpleSceneSnapshot(
    java::ArrayList<SimpleBody*>& inSimpleBodies,
    java::ArrayList<Light*>& inLights,
    Background* inBackgroundRef,
    CameraSnapshot* inCameraSnapshot)
    : backgroundRef(inBackgroundRef), cameraSnapshot(inCameraSnapshot), preparedScene(0)
{
    for (long int i = 0; i < inSimpleBodies.size(); i++) simpleBodies.add(inSimpleBodies.get(i));
    for (long int i = 0; i < inLights.size(); i++) lights.add(inLights.get(i));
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

java::ArrayList<SimpleBody*>& SimpleSceneSnapshot::getSimpleBodies() { return simpleBodies; }
java::ArrayList<Light*>& SimpleSceneSnapshot::getLights() { return lights; }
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
