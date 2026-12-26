#include "vsdk/toolkit/environment/sketchpad/display/SketchpadCalligraphicExporter.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/model/SketchpadUnits.h"
#include "vsdk/toolkit/media/calligraphic/Calligraphic2DBuffer.h"

static void
add(const SketchpadStroke &stroke, Calligraphic2DBuffer &outBuffer)
{
    outBuffer.add2DLine(stroke.getStartX(), stroke.getStartY(), SketchpadCalligraphicExporter::getVisibleEndX(stroke),
        stroke.getEndY());
}

double
SketchpadCalligraphicExporter::getVisibleEndX(const SketchpadStroke &stroke)
{
    const bool spot = stroke.getStartX() == stroke.getEndX() && stroke.getStartY() == stroke.getEndY();
    return spot ? stroke.getEndX() + 2.0 / SketchpadUnits::SCOPE_ADDRESSES : stroke.getEndX();
}

void
SketchpadCalligraphicExporter::exportClass(const SketchpadDisplayFile &file,
    SketchpadStrokeClass::Value strokeClass, Calligraphic2DBuffer &outBuffer)
{
    for ( long i = 0; i < file.getStrokes().size(); i++ ) {
        if ( file.getStrokes().get(i).getStrokeClass() == strokeClass ) {
            add(file.getStrokes().get(i), outBuffer);
        }
    }
}

void
SketchpadCalligraphicExporter::exportAll(const SketchpadDisplayFile &file, Calligraphic2DBuffer &outBuffer)
{
    for ( long i = 0; i < file.getStrokes().size(); i++ ) {
        add(file.getStrokes().get(i), outBuffer);
    }
}
