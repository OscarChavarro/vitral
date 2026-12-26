#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadPenStep.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"

bool
SketchpadPenStep::hasPlace(const JsonNode &step)
{
    return step.path("at").size() == 2 || step.path("page").size() == 2 || step.path("point").size() == 3;
}

SketchpadResult
SketchpadPenStep::findPlace(const JsonNode &step, SketchpadSession &session, double &outScopeX, double &outScopeY)
{
    session.getPen().setAlongRay(step.path("along_ray").asBoolean());
    session.getPen().setSnapping(!step.path("free").asBoolean());
    if ( step.path("page").size() == 2 ) {
        const SketchpadWindow &window = session.getDocument().getWindow();
        outScopeX = window.toScopeX(step.path("page").path(0L).asDouble());
        outScopeY = window.toScopeY(step.path("page").path(1L).asDouble());
        return SketchpadResult::success();
    }
    if ( step.path("at").size() == 2 ) {
        outScopeX = step.path("at").path(0L).asDouble();
        outScopeY = step.path("at").path(1L).asDouble();
        return SketchpadResult::success();
    }
    const JsonNode &point = step.path("point");
    const int view = SketchpadViewSet3::findLayout(step.path("view").asText().c_str());
    if ( view < 0 || !session.getDocument().isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            "a point [x, y, z] needs a picture in space and a view: top, front, side or perspective");
    }
    // Outside of the view the pen would be in other one
    return session.getDocument().getViewSet().toScope(view, Vector3Dd(point.path(0L).asDouble(),
        point.path(1L).asDouble(), point.path(2L).asDouble()), outScopeX, outScopeY) ? SketchpadResult::success() :
        SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String("the point is not seen in the view ") + step.path("view").asText());
}

SketchpadResult
SketchpadPenStep::press(const JsonNode &step, SketchpadSession &session)
{
    if ( !step.path("button").isString() ) {
        return SketchpadResult::success();
    }
    const int button = SketchpadButton::find(step.path("button").asText().c_str());
    if ( button < 0 ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
            java::String("unknown button ") + step.path("button").asText());
    }
    if ( step.path("candidate").isIntegralNumber() ) {
        const SketchpadResult chosen = session.getPen().choose(step.path("candidate").asInt());
        if ( !chosen.isOk() ) {
            return chosen;
        }
    }
    return session.press(button);
}
