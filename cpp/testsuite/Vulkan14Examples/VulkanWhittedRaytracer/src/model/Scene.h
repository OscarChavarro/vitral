#ifndef __SCENE__
#define __SCENE__

#include "java/util/ArrayList.h"

#include "model/ObjModel.h"
#include "model/ObjectInstance.h"
#include "model/ParametricGeometry.h"
#include "vsdk/toolkit/environment/geometry/Geometry.h"

/**
OBJ models and their instances. The parametric geometries replace the mesh
of some instances in the parametric mode (`VulkanParametricSceneRenderer`);
the scene owns them.
*/
class Scene {
  public:
    java::ArrayList<ObjModel> objModels;
    java::ArrayList<ObjectInstance> instances;
    java::ArrayList<ParametricGeometry> parametricGeometries;

    Scene() = default;
    Scene(const Scene &) = delete;
    Scene &operator=(const Scene &) = delete;
    ~Scene()
    {
        for (long int i = 0; i < parametricGeometries.size(); i++) {
            delete parametricGeometries.get(i).geometry;
        }
    }
};

#endif
