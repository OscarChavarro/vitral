#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/geometry/Geometry.h"
#include "vsdk/toolkit/environment/geometry/element/GeometryBounds.h"
#include "vsdk/toolkit/environment/scene/PreparedSimpleScene.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctree.h"
#include "vsdk/toolkit/render/raymarching/SurfaceOctreeSet.h"

SurfaceOctreeSet::SurfaceOctreeSet(const PreparedSimpleScene& scene, int initialLevels, bool withIntervals)
{
    for ( int i = 0; i < scene.getNumberOfBodies(); i++ ) {
        /// BORROW: geometry of a body of the scene; valid in this loop; never deleted here.
        const Geometry* geometryRef = scene.getBody(i)->getGeometry();
        /// OWN: moved to `octrees`.
        SurfaceOctree* octree = nullptr;
        if ( geometryRef != nullptr && geometryRef->getLipschitzField() != nullptr ) {
            GeometryBounds box;
            geometryRef->getBounds(box);
            if ( box.getKind() == GeometryBounds::Kind::Finite ) {
                octree = new SurfaceOctree(*geometryRef->getLipschitzField(), box.getMinimum(), box.getMaximum(),
                    initialLevels, withIntervals ? geometryRef->getIntervalField() : nullptr);
            }
        }
        octrees.add(octree);
    }
}

SurfaceOctreeSet::~SurfaceOctreeSet()
{
    for ( long int i = 0; i < octrees.size(); i++ ) {
        delete octrees.get(i);
    }
}
