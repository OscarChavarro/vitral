#include "java/util/ArrayList.txx"

#include "gui/GpuRaytracingMenu.h"
#include "model/ApplicationModel.h"
#include "model/DrawingArea.h"
#include "model/Scene.h"
#include "render/GpuSceneRaytracer.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
#include "vsdk/toolkit/gui/viewport/Viewport.h"
#include "vsdk/toolkit/gui/viewport/ViewportSetCommands.h"
#include "vsdk/toolkit/gui/widget/Widget.h"

const char* const GpuRaytracingMenu::COMMAND_POLYGONAL_APPROXIMATION =
    "IDC_GPU_RAYTRACING_POLYGONAL_APPROXIMATION";
const char* const GpuRaytracingMenu::COMMAND_METHOD_AUTO =
    "IDC_GPU_RAYTRACING_METHOD_AUTO";
const char* const GpuRaytracingMenu::COMMAND_METHOD_HARDWARE =
    "IDC_GPU_RAYTRACING_METHOD_HARDWARE";
const char* const GpuRaytracingMenu::COMMAND_METHOD_COMPUTE =
    "IDC_GPU_RAYTRACING_METHOD_COMPUTE";

java::String GpuRaytracingMenu::getLabel(ApplicationModel* model,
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

java::ArrayList<GpuRaytracingMenu::Item> GpuRaytracingMenu::getItems(
    ApplicationModel* model, const Viewport* viewport)
{
    java::ArrayList<Item> items;
    GpuSceneRaytracer* raytracer = Scene::getGpuRaytracer();
    if ( raytracer == nullptr ) {
        return items;
    }
    const bool available = raytracer->isAvailable();
    const GpuSceneRaytracer::Method method = raytracer->getMethod();
    Item item;
    item.enabled = available;

    item.label = getLabel(model, "IDM_GPU_RAYTRACING",
        "GPU: Raytracing (Vulkan 1.4)");
    if ( !available ) {
        item.label = item.label + ": " + raytracer->getStatus();
    }
    item.command = ViewportSetCommands::IDV_RENDER_MODE_GPU_RAYTRACING;
    item.checked =
        viewport->getRenderMode() == Viewport::RENDER_MODE_GPU_RAYTRACING;
    items.add(item);

    item.label = getLabel(model, "IDM_GPU_RAYTRACING_POLYGONAL_APPROXIMATION",
        "GPU raytracing: solids as polygons");
    item.command = COMMAND_POLYGONAL_APPROXIMATION;
    item.checked = const_cast<Viewport*>(viewport)->getRendererConfiguration()
        ->isUsePolygonalApproximationOnGpuSet();
    items.add(item);

    item.label = getLabel(model, "IDM_GPU_RAYTRACING_METHOD_AUTO",
        "GPU raytracing: best method available");
    item.command = COMMAND_METHOD_AUTO;
    item.checked = method == GpuSceneRaytracer::METHOD_AUTO;
    items.add(item);

    item.label = getLabel(model, "IDM_GPU_RAYTRACING_METHOD_HARDWARE",
        "GPU raytracing: ray tracing hardware (rtx)");
    item.command = COMMAND_METHOD_HARDWARE;
    item.checked = method == GpuSceneRaytracer::METHOD_HARDWARE;
    items.add(item);

    item.label = getLabel(model, "IDM_GPU_RAYTRACING_METHOD_COMPUTE",
        "GPU raytracing: compute shaders (gpu-compute)");
    item.command = COMMAND_METHOD_COMPUTE;
    item.checked = method == GpuSceneRaytracer::METHOD_COMPUTE;
    items.add(item);
    return items;
}

bool GpuRaytracingMenu::processCommand(ApplicationModel* model,
                                       Viewport* viewport,
                                       const java::String& command,
                                       java::String& outMessage)
{
    const bool isMode =
        command.equals(ViewportSetCommands::IDV_RENDER_MODE_GPU_RAYTRACING);
    const bool isApproximation = command.equals(COMMAND_POLYGONAL_APPROXIMATION);
    GpuSceneRaytracer::Method method = GpuSceneRaytracer::METHOD_AUTO;
    if ( command.equals(COMMAND_METHOD_HARDWARE) ) {
        method = GpuSceneRaytracer::METHOD_HARDWARE;
    }
    else if ( command.equals(COMMAND_METHOD_COMPUTE) ) {
        method = GpuSceneRaytracer::METHOD_COMPUTE;
    }
    else if ( !isMode && !isApproximation &&
              !command.equals(COMMAND_METHOD_AUTO) ) {
        return false;
    }

    GpuSceneRaytracer* raytracer = Scene::getGpuRaytracer();
    if ( raytracer == nullptr || !raytracer->isAvailable() ) {
        outMessage = getLabel(model, "IDM_GPU_RAYTRACING",
            "GPU: Raytracing (Vulkan 1.4)") + ": " +
            (raytracer != nullptr ? raytracer->getStatus() :
                                    java::String("not in this editor"));
        return true;
    }
    if ( isMode ) {
        outMessage = raytracer->getStatus();
        return false;
    }
    if ( isApproximation ) {
        viewport->getRendererConfiguration()->changeUsePolygonalApproximationOnGpu();
    }
    else {
        raytracer->setMethod(method);
        outMessage = raytracer->getStatus();
    }
    model->getDrawingArea()->markContentChanged();
    return true;
}
