#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanCameraRayPacker.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanGeometryTables.h"

void
VulkanCameraRayPacker::pack(const Camera &camera, double epsilon, VulkanGeometryTables &outTables)
{
    outTables.addVector(camera.getPosition());
    outTables.addVector(camera.getFront());
    outTables.addVector(camera.getRightWithScale());
    outTables.addVector(camera.getUpWithScale());
    outTables.addNumber(camera.getFrontWithScale().length());
    outTables.addNumber(camera.getViewportXSize());
    outTables.addNumber(camera.getViewportYSize());
    outTables.addNumber(epsilon);
}
