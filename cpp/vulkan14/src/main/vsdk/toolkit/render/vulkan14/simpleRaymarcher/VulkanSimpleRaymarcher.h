//= References:                                                             =
//= [REIN2011] Reiner, Tim, Mueckl, Gregor and Dachsbacher, Carsten.        =
//=     "Interactive Modeling of Implicit Surfaces using a Direct           =
//=     Visualization Approach with Signed Distance Functions", Computers & =
//=     Graphics 35(3), 2011.                                               =
//=     PDF: doc/references/[REIN2011]_*.pdf                                =
//= [HANS2022] Hansson Soderlund, Herman, Evans, Alex and Akenine-Moller,   =
//=     Tomas. "Ray Tracing of Signed Distance Function Grids", Journal of  =
//=     Computer Graphics Techniques 11(3), 2022.                           =
//=     PDF: doc/references/[HANS2022]_*.pdf                                =

#ifndef __VULKAN_SIMPLE_RAYMARCHER__
#define __VULKAN_SIMPLE_RAYMARCHER__

#include "vsdk/toolkit/render/raymarching/RaymarchingConfiguration.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanVoxelAccelerationStructure.h"
#include "vsdk/toolkit/render/vulkan14/simpleRaytracer/VulkanSimpleRaytracer.h"

/**
`SimpleRaymarcher` on the device: the illumination model, the tables and the
passes of `VulkanSimpleRaytracer`, over the hits that the shaders of
`etc/vulkanShaders/sdf` find with the signed distances of the bodies
([REIN2011], section 4.2).

It has the methods of `RaymarchingMethod`. As in the CPU, the bodies without a
signed distance are not drawn: `getUnsupportedFeatures` gives them, and
`setScene` does not fail because of them.

Departure from the paper: the shader is not generated for each scene. It reads
the solids from the tables, so a change of the scene compiles nothing.
*/
class VulkanSimpleRaymarcher : public VulkanSimpleRaytracer {
  private:
    RaymarchingConfiguration configuration;
    double stepSize;
    bool hasVoxels;
    bool deviceHasRayQueries;
    VulkanVoxelAccelerationStructure voxelStructure;

  protected:
    /** False: the only rays of the hardware are the ray queries of the voxels */
    bool isHardwareUsed() const override;
    void prepareBodies(SimpleSceneSnapshot &snapshot) override;
    bool prepareGeometry(SimpleSceneSnapshot &snapshot,
        const RendererConfiguration &quality, VulkanPreparedScene &outScene) override;
    java::String getComputeStage() const override;
    uint32_t getComputeVariant() const override;
    /**
    True with `ANALYTIC_VOXELS`, when the scene has volumes of voxels, the
    hardware is wanted (`setHardwareRayTracing`) and the session has ray
    queries. The hits are the same without it.
    */
    bool isRayQueryUsed() const override;
    bool buildRayQueryStructure(const VulkanGeometryTables &tables) override;
    VkAccelerationStructureKHR getRayQueryStructure() const override;
    void addFrameNumbers(const CameraSnapshot &camera, java::ArrayList<double> &inoutNumbers) override;

  public:
    /** @param session initialized; it must outlive this object */
    explicit VulkanSimpleRaymarcher(VulkanSession &session);

    const RaymarchingConfiguration &getConfiguration() const;
    /** Before `setScene` */
    void setConfiguration(const RaymarchingConfiguration &newConfiguration);
};

#endif
