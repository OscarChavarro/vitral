#include "java/util/ArrayList.txx"

#include "support/VulkanGeometryQueries.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPreparedScene.h"

VulkanGeometryQueries::VulkanGeometryQueries(VulkanSession &inSession, bool inIsDoublePrecision)
    : queries(inSession, inIsDoublePrecision, "geometryQuery.comp", QUERY_SIZE, ANSWER_SIZE)
{
}

VulkanSession *
VulkanGeometryQueries::getSharedSession()
{
    return VulkanShaderQueries::getSharedSession();
}

bool
VulkanGeometryQueries::load(const VulkanPreparedScene &scene)
{
    return queries.load(scene.getTables(), scene.getCsgBodies(), VK_NULL_HANDLE);
}

bool
VulkanGeometryQueries::run(int kind, int target, const java::ArrayList<double> &inQueries,
    java::ArrayList<double> &outAnswers)
{
    return queries.run(kind, target, inQueries, outAnswers);
}
