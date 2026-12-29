#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/scene/SimpleSceneSnapshot.h"
#include "vsdk/toolkit/render/raymarching/ParallelRaymarcher.h"
#include "vsdk/toolkit/render/raymarching/RaymarchingIntersectorFactory.h"
#include "vsdk/toolkit/render/raymarching/SimpleRaymarcher.h"

ParallelRaymarcher::ParallelRaymarcher()
{
}

ParallelRaymarcher::ParallelRaymarcher(int numberOfThreads) : renderer(numberOfThreads)
{
}

void ParallelRaymarcher::execute(RGBImageUncompressed* inoutImageRef, const RendererConfiguration* qualityRef,
    SimpleSceneSnapshot* sceneSnapshotRef, bool reportProgress, ZBuffer* outDepthRef, DepthBufferMode depthMode)
{
    SimpleRaymarcher::prepareSignedDistances(sceneSnapshotRef->getSimpleBodies(), configuration);
    sceneSnapshotRef->prepare();
    const RaymarchingIntersectorFactory factory(
        SimpleRaymarcher::forCamera(configuration, *sceneSnapshotRef->getCameraSnapshot()),
        *sceneSnapshotRef->getPreparedScene());
    renderer.setIntersectorFactory(&factory);
    renderer.execute(inoutImageRef, outDepthRef, depthMode, qualityRef, sceneSnapshotRef, reportProgress);
    renderer.setIntersectorFactory(nullptr);
}
