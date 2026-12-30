#include <memory>
#include <gtest/gtest.h>
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/background/SimpleBackground.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/environment/camera/CameraSnapshot.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/environment/light/PointLight.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/environment/scene/SimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/media/image/NormalMap.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

TEST(SimpleSceneTest, TransferGivesEveryOwnedElementAndTheSharedResources) {
    // 1. Arrange
    SimpleScene target;
    target.addCamera(new Camera());
    SimpleScene* source = new SimpleScene();
    RGBImageUncompressed* image = new RGBImageUncompressed();
    image->init(2, 2);
    NormalMap* normalMap = new NormalMap();
    SimpleBody* body = new SimpleBody();
    body->setGeometry(new Sphere(1.0));
    body->setTextureReference(image);
    body->setNormalMapReference(normalMap);
    source->addBody(body);
    source->addImage(image);
    source->addNormalMap(normalMap);
    source->addLight(new PointLight(Vector3Dd(0, 0, 1), ColorRgb(1, 1, 1)));
    source->addBackground(new SimpleBackground());
    source->addCamera(new Camera());
    source->addCamera(new Camera());
    source->setActiveCameraIndex(1);

    // 2. Act
    source->transferOwnedElementsTo(&target);
    // Deleting the source must not delete what it gave
    delete source;

    // 3. Assert
    ASSERT_EQ(target.getSimpleBodies().size(), 1);
    EXPECT_EQ(target.getSimpleBodies().get(0), body);
    EXPECT_EQ(target.getLights().size(), 1);
    EXPECT_EQ(target.getBackgrounds().size(), 1);
    EXPECT_EQ(target.getCameras().size(), 3);
    EXPECT_EQ(target.getActiveCameraIndex(), 0);
    ASSERT_EQ(target.getImages().size(), 1);
    EXPECT_EQ(target.getImages().get(0), image);
    ASSERT_EQ(target.getNormalMaps().size(), 1);
    EXPECT_EQ(target.getNormalMaps().get(0), normalMap);
    EXPECT_EQ(body->getTexture(), image);
    EXPECT_EQ(image->getXSize(), 2);
    EXPECT_EQ(body->getNormalMap(), normalMap);
}

static Light*
light()
{
    return new PointLight(Vector3Dd(0, 0, 1), ColorRgb(1, 1, 1));
}

static void
addTwoViews(SimpleScene& scene)
{
    scene.addCamera(new Camera());
    scene.addCamera(new Camera());
    scene.addBackground(new SimpleBackground());
    scene.addBackground(new SimpleBackground());
}

TEST(SimpleSceneTest, given_addedElements_when_listed_then_areKeptInOrderAndLightsAreNumbered)
{
    // 1. Arrange
    SimpleScene scene;
    SimpleBody* body = new SimpleBody();
    Light* first = light();
    Light* second = light();
    RGBImageUncompressed* image = new RGBImageUncompressed();
    NormalMap* normalMap = new NormalMap();

    // Action
    scene.addBody(body);
    scene.addLight(first);
    scene.addLight(second);
    scene.addImage(image);
    scene.addNormalMap(normalMap);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    EXPECT_EQ(body, scene.getSimpleBodies().get(0));
    ASSERT_EQ(2, scene.getLights().size());
    EXPECT_EQ(first, scene.getLights().get(0));
    EXPECT_EQ(second, scene.getLights().get(1));
    EXPECT_EQ(0, first->getId());
    EXPECT_EQ(1, second->getId());
    ASSERT_EQ(1, scene.getImages().size());
    EXPECT_EQ(image, scene.getImages().get(0));
    ASSERT_EQ(1, scene.getNormalMaps().size());
    EXPECT_EQ(normalMap, scene.getNormalMaps().get(0));
}

// C++ note: the lists are copied, and the scene owns (and deletes) both the
// elements it gets and those it had.
TEST(SimpleSceneTest, given_lists_when_set_then_replaceTheElementsAndLightsAreNumbered)
{
    // 1. Arrange
    SimpleScene scene;
    addTwoViews(scene);
    scene.addBody(new SimpleBody());
    scene.addLight(light());
    java::ArrayList<SimpleBody*> bodies;
    bodies.add(new SimpleBody());
    java::ArrayList<Light*> lights;
    lights.add(light());
    lights.add(light());
    lights.get(0)->setId(8);
    lights.get(1)->setId(8);
    java::ArrayList<Background*> backgrounds;
    backgrounds.add(new SimpleBackground());
    java::ArrayList<Camera*> cameras;
    cameras.add(new Camera());

    // Action
    scene.setSimpleBodies(bodies);
    scene.setLights(lights);
    scene.setBackgrounds(backgrounds);
    scene.setCameras(cameras);

    // Assert
    ASSERT_EQ(1, scene.getSimpleBodies().size());
    EXPECT_EQ(bodies.get(0), scene.getSimpleBodies().get(0));
    ASSERT_EQ(2, scene.getLights().size());
    for ( int i = 0; i < 2; i++ ) {
        EXPECT_EQ(lights.get(i), scene.getLights().get(i));
        EXPECT_EQ(i, lights.get(i)->getId());
    }
    ASSERT_EQ(1, scene.getBackgrounds().size());
    EXPECT_EQ(backgrounds.get(0), scene.getBackgrounds().get(0));
    ASSERT_EQ(1, scene.getCameras().size());
    EXPECT_EQ(cameras.get(0), scene.getCameras().get(0));
}

TEST(SimpleSceneTest, given_activeIndices_when_set_then_selectTheActiveCameraAndBackground)
{
    // 1. Arrange
    SimpleScene scene;
    addTwoViews(scene);

    // Action
    scene.setActiveCameraIndex(1);
    scene.setActiveBackgroundIndex(1);

    // Assert
    EXPECT_EQ(1, scene.getActiveCameraIndex());
    EXPECT_EQ(1, scene.getActiveBackgroundIndex());
    EXPECT_EQ(scene.getCameras().get(1), scene.getActiveCamera());
    EXPECT_EQ(scene.getBackgrounds().get(1), scene.getActiveBackground());
}

TEST(SimpleSceneTest, given_aScene_when_cleared_then_hasNoElementsAndItsIndicesAreReset)
{
    // 1. Arrange
    SimpleScene scene;
    addTwoViews(scene);
    scene.addBody(new SimpleBody());
    scene.addLight(light());
    scene.addImage(new RGBImageUncompressed());
    scene.addNormalMap(new NormalMap());
    scene.setActiveCameraIndex(1);
    scene.setActiveBackgroundIndex(1);

    // Action
    scene.clearOwnedElements();

    // Assert
    EXPECT_EQ(0, scene.getSimpleBodies().size());
    EXPECT_EQ(0, scene.getLights().size());
    EXPECT_EQ(0, scene.getBackgrounds().size());
    EXPECT_EQ(0, scene.getCameras().size());
    EXPECT_EQ(0, scene.getImages().size());
    EXPECT_EQ(0, scene.getNormalMaps().size());
    EXPECT_EQ(0, scene.getActiveCameraIndex());
    EXPECT_EQ(0, scene.getActiveBackgroundIndex());
}

TEST(SimpleSceneTest, given_aScene_when_aSnapshotIsTaken_then_laterAdditionsDoNotChangeIt)
{
    // 1. Arrange
    SimpleScene scene;
    addTwoViews(scene);
    SimpleBody* body = new SimpleBody();
    Light* onlyLight = light();
    scene.addBody(body);
    scene.addLight(onlyLight);
    scene.setActiveBackgroundIndex(1);
    double viewportXSize = scene.getActiveCamera()->getViewportXSize();

    // Action
    std::unique_ptr<SimpleSceneSnapshot> snapshot(scene.exportToSimpleSceneSnapshot());
    std::unique_ptr<SimpleSceneSnapshot> sized(scene.exportToSimpleSceneSnapshot(64, 48));
    scene.addBody(new SimpleBody());
    scene.addLight(light());

    // Assert
    ASSERT_EQ(1, snapshot->getSimpleBodies().size());
    EXPECT_EQ(body, snapshot->getSimpleBodies().get(0));
    ASSERT_EQ(1, snapshot->getLights().size());
    EXPECT_EQ(onlyLight, snapshot->getLights().get(0));
    EXPECT_EQ(scene.getBackgrounds().get(1), snapshot->getBackground());
    EXPECT_EQ(viewportXSize, snapshot->getCameraSnapshot()->getViewportXSize());
    EXPECT_EQ(64, sized->getCameraSnapshot()->getViewportXSize());
    EXPECT_EQ(48, sized->getCameraSnapshot()->getViewportYSize());
}
