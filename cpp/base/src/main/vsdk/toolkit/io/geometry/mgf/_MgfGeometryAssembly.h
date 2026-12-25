#ifndef __MGF_GEOMETRY_ASSEMBLY__
#define __MGF_GEOMETRY_ASSEMBLY__

#include "java/lang/String.h"
#include "vsdk/toolkit/io/geometry/mgf/MgfSceneBuilder.h"

/**
Where the geometry read goes: the scene builder, and the surface and object
being built
*/
class _MgfGeometryAssembly {
  private:
    /// BORROW: scene builder of the caller of `MgfReader::read`; must outlive the read; never
    /// deleted here.
    MgfSceneBuilder *sceneBuilderRef;
    java::String currentObjectName;
    bool inSurface;
    bool inComplex;

  public:
    /// BORROW: `inSceneBuilderRef`: scene builder of the caller of `MgfReader::read`; must outlive
    /// the read; never deleted here.
    explicit _MgfGeometryAssembly(MgfSceneBuilder *inSceneBuilderRef);

    // Receives the vertices, faces, surfaces and objects read (not owned)
    /// BORROW (return): scene builder of the caller of `MgfReader::read`; never deleted here.
    MgfSceneBuilder *getSceneBuilder() const;

    // The name given to the surface being built; empty when there is none
    const java::String &getCurrentObjectName() const;
    void setCurrentObjectName(const java::String &name);

    // A surface is open in the scene builder
    bool isInSurface() const;
    void setInSurface(bool value);

    // The faces of a primitive are being given
    bool isInComplex() const;
    void setInComplex(bool value);
};

#endif
