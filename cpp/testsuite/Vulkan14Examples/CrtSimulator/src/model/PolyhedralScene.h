#ifndef __POLYHEDRAL_SCENE__
#define __POLYHEDRAL_SCENE__

#include "java/util/ArrayList.h"

class Matrix4x4d;
class PolyhedralBoundedSolid;
class SimpleBody;
class Vector3Dd;

/**
Scene of the simulator: only `PolyhedralBoundedSolid` bodies, which is what
Appel's hidden line algorithm (`HiddenLineRenderer`) works on. Other vitral
geometries are converted to boundary representations before being added
(`createDefaultScene`), so no other geometry is kept in memory.
*/
class PolyhedralScene {
  public:
    PolyhedralScene();
    ~PolyhedralScene();

    /**
    @param solid taken by the body (`SimpleBody::setGeometry`), deleted
    with the scene
    @return the body that places the solid, owned by the scene
    */
    SimpleBody *addSolid(PolyhedralBoundedSolid *solid, const Vector3Dd &position,
        const Matrix4x4d &rotation, const Vector3Dd &scale);

    java::ArrayList<SimpleBody *> &getBodies();
    void clear();

    /**
    The scene built in memory: Appel's 1967 test object (vitral fixture,
    built with set operations), and boundary representations of a box, a
    sphere, a cone and a torus over a ground slab.
    */
    void createDefaultScene();

  private:
    PolyhedralScene(const PolyhedralScene &);
    PolyhedralScene &operator=(const PolyhedralScene &);

    java::ArrayList<SimpleBody *> bodies;
};

#endif
