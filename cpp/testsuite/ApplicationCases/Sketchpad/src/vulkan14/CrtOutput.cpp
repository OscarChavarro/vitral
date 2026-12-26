#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCalligraphicExporter.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/media/crt/CrtDisplay.h"

#include "vulkan14/CrtOutput.h"

CrtOutput::CrtOutput(CrtDisplay &inDisplay) : display(inDisplay)
{
    capabilities.setRetention(SketchpadOutputCapabilities::REFRESHED);
    capabilities.setPointer(SketchpadOutputCapabilities::TRACKING);
}

bool
CrtOutput::isSame(const BeamLine &a, const BeamLine &b)
{
    return a.startX == b.startX && a.startY == b.startY && a.endX == b.endX && a.endY == b.endY &&
        a.intensity == b.intensity;
}

void
CrtOutput::present(const SketchpadDisplayFile &file, const SketchpadDisplayChange & /*change*/)
{
    java::ArrayList<BeamLine> still;
    java::ArrayList<BeamLine> moving;
    for ( long i = 0; i < file.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        const BeamLine line(stroke.getStartX(), stroke.getStartY(), SketchpadCalligraphicExporter::getVisibleEndX(stroke),
            stroke.getEndY(), static_cast<float>(stroke.getIntensity()));
        if ( stroke.isMoving() || stroke.getStrokeClass() == SketchpadStrokeClass::TRACKING ) {
            moving.add(line);
        }
        else {
            still.add(line);
        }
    }
    long same = 0;
    while ( same < still.size() && same < picture.size() && isSame(still.get(same), picture.get(same)) ) {
        same++;
    }
    const bool stored = display.getSettings().getDisplayModel() == DisplayModel::STORAGE;
    if ( display.needsPicture() || same < picture.size() || (!stored && same < still.size()) ) {
        display.submit(still);
    }
    else if ( same < still.size() ) {
        java::ArrayList<BeamLine> added;
        for ( long i = same; i < still.size(); i++ ) {
            added.add(still.get(i));
        }
        display.append(added);
    }
    display.submitMovingPart(moving);
    picture = still;
}
