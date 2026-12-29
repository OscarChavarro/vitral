#include "java/util/ArrayList.txx"

#include "gui/SdfRenderMenu.h"
#include "model/ApplicationModel.h"
#include "model/DrawingArea.h"
#include "model/Scene.h"
#include "render/GpuSceneRaytracer.h"
#include "vsdk/toolkit/environment/scene/csg/CsgRegionGrid.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetCommands.h"
#include "vsdk/toolkit/gui/widget/Widget.h"

namespace {

/// In the order of `RaymarchingMethod`
struct MethodItem {
    const char* messageId;
    const char* fallback;
    const char* command;
};

const MethodItem METHOD_ITEMS[RaymarchingMethodUtil::COUNT] = {
    {"IDM_CPU_SDF_METHOD_FIXED_STEP", "Raymarching: fixed step (1989)",
     "IDC_CPU_SDF_METHOD_FIXED_STEP"},
    {"IDM_CPU_SDF_METHOD_UNBOUNDING_SPHERES",
     "Raymarching: unbounding spheres (1989)",
     "IDC_CPU_SDF_METHOD_UNBOUNDING_SPHERES"},
    {"IDM_CPU_SDF_METHOD_GUARANTEED_INTERSECTIONS",
     "Raymarching: guaranteed intersections (1989)",
     "IDC_CPU_SDF_METHOD_GUARANTEED_INTERSECTIONS"},
    {"IDM_CPU_SDF_METHOD_INTERVAL_ARITHMETIC",
     "Raymarching: interval arithmetic (1990)",
     "IDC_CPU_SDF_METHOD_INTERVAL_ARITHMETIC"},
    {"IDM_CPU_SDF_METHOD_SPHERE_TRACING",
     "Raymarching: sphere tracing (1996)",
     "IDC_CPU_SDF_METHOD_SPHERE_TRACING"},
    {"IDM_CPU_SDF_METHOD_ENHANCED_SPHERE_TRACING",
     "Raymarching: enhanced sphere tracing (2014)",
     "IDC_CPU_SDF_METHOD_ENHANCED_SPHERE_TRACING"},
    {"IDM_CPU_SDF_METHOD_PLANAR_SPHERE_TRACING",
     "Raymarching: planar sphere tracing (2018)",
     "IDC_CPU_SDF_METHOD_PLANAR_SPHERE_TRACING"},
    {"IDM_CPU_SDF_METHOD_SEGMENT_TRACING",
     "Raymarching: segment tracing (2020)",
     "IDC_CPU_SDF_METHOD_SEGMENT_TRACING"},
    {"IDM_CPU_SDF_METHOD_ANALYTIC_VOXELS",
     "Raymarching: analytic voxels (2022)",
     "IDC_CPU_SDF_METHOD_ANALYTIC_VOXELS"}
};

const char* const REGIONS_COMMAND = "IDC_CPU_SDF_REGIONS";

}

java::String SdfRenderMenu::getLabel(ApplicationModel* model,
                                     const char* messageId,
                                     const char* fallback)
{
    Widget* context = model->getI18nContext();
    if ( context == nullptr ) {
        return fallback;
    }
    java::String text = context->getMessage(messageId);
    return text.isEmpty() || text.equals(messageId) ? java::String(fallback) : text;
}

java::ArrayList<SdfRenderMenu::Item> SdfRenderMenu::getItems(
    ApplicationModel* model, const Viewport* viewport)
{
    java::ArrayList<Item> items;
    Item item;
    item.label = getLabel(model, "IDM_CPU_SDF",
        "CPU: Raymarching (signed distances)");
    item.command = ViewportSetCommands::IDV_RENDER_MODE_CPU_SDF;
    item.checked = viewport->getRenderMode() == Viewport::RENDER_MODE_CPU_SDF;
    item.enabled = true;
    items.add(item);
    GpuSceneRaytracer* gpu = Scene::getGpuRaytracer();
    if ( gpu != nullptr ) {
        item.enabled = gpu->isAvailable();
        item.label = getLabel(model, "IDM_GPU_SDF",
            "GPU: Raymarching (signed distances, Vulkan 1.4)");
        if ( !item.enabled ) {
            item.label = item.label + ": " + gpu->getRaymarchingStatus();
        }
        item.command = ViewportSetCommands::IDV_RENDER_MODE_GPU_SDF;
        item.checked =
            viewport->getRenderMode() == Viewport::RENDER_MODE_GPU_SDF;
        items.add(item);
        item.enabled = true;
    }
    for ( int i = 0; i < RaymarchingMethodUtil::COUNT; i++ ) {
        item.label = getLabel(model, METHOD_ITEMS[i].messageId,
            METHOD_ITEMS[i].fallback);
        item.command = METHOD_ITEMS[i].command;
        item.checked =
            Scene::getRaymarchingMethod() == static_cast<RaymarchingMethod>(i);
        items.add(item);
    }
    item.label = getLabel(model, "IDM_CPU_SDF_REGIONS",
        "Raymarching: simplify the constructive solids by regions (2025)");
    item.command = REGIONS_COMMAND;
    item.checked = Scene::getRaymarchingRegionLevels() > 0;
    items.add(item);
    return items;
}

bool SdfRenderMenu::processCommand(ApplicationModel* model,
                                   const java::String& command,
                                   java::String& outMessage)
{
    if ( command.equals(ViewportSetCommands::IDV_RENDER_MODE_GPU_SDF) ) {
        GpuSceneRaytracer* gpu = Scene::getGpuRaytracer();
        outMessage = gpu != nullptr && gpu->isAvailable() ?
            gpu->getRaymarchingStatus() :
            getLabel(model, "IDM_GPU_SDF",
                "GPU: Raymarching (signed distances, Vulkan 1.4)") + ": " +
            (gpu != nullptr ? gpu->getRaymarchingStatus() :
                              java::String("not in this editor"));
        return gpu == nullptr || !gpu->isAvailable();
    }
    for ( int i = 0; i < RaymarchingMethodUtil::COUNT; i++ ) {
        if ( command.equals(METHOD_ITEMS[i].command) ) {
            Scene::setRaymarchingMethod(static_cast<RaymarchingMethod>(i));
            model->getDrawingArea()->markContentChanged();
            return true;
        }
    }
    if ( command.equals(REGIONS_COMMAND) ) {
        Scene::setRaymarchingRegionLevels(
            Scene::getRaymarchingRegionLevels() > 0 ? 0 : CsgRegionGrid::MAXIMUM_LEVELS);
        model->getDrawingArea()->markContentChanged();
        return true;
    }
    return false;
}
