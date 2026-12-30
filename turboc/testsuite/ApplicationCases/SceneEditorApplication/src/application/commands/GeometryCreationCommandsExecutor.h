#ifndef __GMTRY_CRTN_CMMNDS_EXCTR__
#define __GMTRY_CRTN_CMMNDS_EXCTR__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "application/commands/CommandResult.h"

class ApplicationModel;
class Presenter;
class Scene;
class SimpleBody;
class VoxelVolume;

/**
Executes the commands of the GUI that create geometries (`IDC_CREATE_*`),
for the `GuiEventExecutor`.
*/
class GeometryCreationCommandsExecutor {
private:
    ApplicationModel* model;
    Presenter* presenter;

    Scene* scene() const;
    String message(const char* id) const;
    void createPlane();
    void createSphericalHarmonicDebugSpheres();
    BOOLEAN createVolume();
    static BOOLEAN hasFilledVoxels(const VoxelVolume& vv);
    void createBrep();
    void createParametricCubicCurve();
    void createFunctionalExplicitSurface();
    void createParametricBiCubicPatch();
    void createBlob();
    void createQuadric();
    void createPolynomial();
    void createHeightField();
    SimpleBody* addDebugSphere(SimpleBody* voxelBody, int groupIndex,
                               const Vector3Dd& cm, double averageDistance);

public:
    /**
    @param model application model the commands work over (referenced)
    @param presenter presents the status messages of the commands
    (referenced)
    */
    GeometryCreationCommandsExecutor(ApplicationModel* model,
                                     Presenter* presenter);

    /**
    @param label identifier of the command (`IDC_*`)
    @return whether the command was executed, failed, or is not one of the
    commands of this class
    */
    CommandResult execute(const String& label);
};

#endif
