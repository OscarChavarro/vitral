#ifndef __VULKAN_GEOMETRY_QUERIES__
#define __VULKAN_GEOMETRY_QUERIES__

#include "java/util/ArrayList.h"
#include "vsdk/toolkit/render/vulkan14/pipeline/VulkanComputePipeline.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanSceneBuffers.h"

class VulkanPreparedScene;
class VulkanSession;

/** Runs `geometryQuery.comp`: many rays or points against the GLSL modules */
class VulkanGeometryQueries {
  public:
    // Kinds of query, and places of the answers, of `geometryQuery.comp`
    static const int CLOSEST_HIT = 0;
    static const int ANY_HIT = 1;
    static const int CROSSINGS = 2;
    static const int CLASSIFICATION = 3;
    static const int SCENE_CLOSEST_HIT = 4;
    static const int QUERY_SIZE = 8;
    static const int ANSWER_SIZE = 200;

  private:
    VulkanSession &session;
    bool isDoublePrecision;
    VulkanSceneBuffers sceneBuffers;
    VulkanComputePipeline pipeline;

    template <class T>
    bool runAs(int kind, int target, const java::ArrayList<double> &queries,
        java::ArrayList<double> &outAnswers);

  public:
    VulkanGeometryQueries(VulkanSession &inSession, bool inIsDoublePrecision);
    ~VulkanGeometryQueries();

    bool load(const VulkanPreparedScene &scene);
    /**
    @param queries QUERY_SIZE values per query: origin, direction, tMin, tMax
    @param outAnswers receives ANSWER_SIZE values per query
    */
    bool run(int kind, int target, const java::ArrayList<double> &queries,
        java::ArrayList<double> &outAnswers);
    /** The device of all the tests, or null where there is none */
    static VulkanSession *getSharedSession();
};

#endif
