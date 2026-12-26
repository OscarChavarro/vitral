#ifndef __VULKAN_SHADER_QUERIES__
#define __VULKAN_SHADER_QUERIES__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"

class VulkanGeometryTables;
class VulkanSession;

/**
Runs a compute shader of tests over many queries, each a row of numbers with a
row of numbers as its answer: bindings 0 to 4 are the tables of
`geometryTables.glsl`, 5 the queries and 6 the answers; the push constants are
the kind of query, their count and a target.
*/
class VulkanShaderQueries {
  private:
    // The default PLANAR_FACE_STRUCTURE_BINDING
    static const uint32_t ACCELERATION_STRUCTURE_BINDING = 15;

    VulkanSession &session;
    bool isDoublePrecision;
    java::String shader;
    int querySize;
    int answerSize;
    VkAccelerationStructureKHR accelerationStructure;
    VulkanSceneBuffers sceneBuffers;
    VulkanComputePipeline pipeline;

    template <class T>
    bool runAs(int kind, int target, const java::ArrayList<double> &queries,
        java::ArrayList<double> &outAnswers);

  public:
    /**
    @param inShader file of the stage, without `.spv` nor the suffix of a
    variant: `double`, `rtx` and `rtx.double` are chosen here
    @param inQuerySize,inAnswerSize values of a row
    */
    VulkanShaderQueries(VulkanSession &inSession, bool inIsDoublePrecision,
        const java::String &inShader, int inQuerySize, int inAnswerSize);
    ~VulkanShaderQueries();

    /** @param csgBodies the constant CSG_BODIES of `body.glsl`
    @param inAccelerationStructure for the `rtx` variant, or null; it must
    outlive this object */
    bool load(const VulkanGeometryTables &tables, int csgBodies,
        VkAccelerationStructureKHR inAccelerationStructure);
    /** @param outAnswers receives the row of each query */
    bool run(int kind, int target, const java::ArrayList<double> &queries,
        java::ArrayList<double> &outAnswers);
    /** The device of all the tests, or null where there is none */
    static VulkanSession *getSharedSession();
};

#endif
