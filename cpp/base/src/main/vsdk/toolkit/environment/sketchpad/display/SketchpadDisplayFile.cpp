#include <cstdio>

#include "java/lang/Math.h"
#include "java/lang/StringBuilder.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"

void
SketchpadDisplayFile::clear()
{
    strokes.clear();
    points.clear();
    pickOnly.clear();
    pathInstances.clear();
    pathParents.clear();
    movingStart = 0;
    truncated = false;
}

int
SketchpadDisplayFile::addPathNode(int instanceId, int parentNode)
{
    pathInstances.add(instanceId);
    pathParents.add(parentNode);
    return static_cast<int>(pathInstances.size() - 1);
}

int
SketchpadDisplayFile::findOrAddPathNode(int instanceId, int parentNode)
{
    // The one in use is among the last ones
    for ( long i = pathInstances.size() - 1; i >= 0; i-- ) {
        if ( pathInstances.get(i) == instanceId && pathParents.get(i) == parentNode ) {
            return static_cast<int>(i);
        }
    }
    return addPathNode(instanceId, parentNode);
}

java::ArrayList<int>
SketchpadDisplayFile::getPath(int node) const
{
    java::ArrayList<int> path;
    for ( int i = node; i >= 0; i = pathParents.get(i) ) {
        path.add(0, pathInstances.get(i));
    }
    return path;
}

int
SketchpadDisplayFile::getPickedEntity(const SketchpadStroke &stroke) const
{
    int picked = stroke.getEntityId();
    for ( int i = stroke.getPathNode(); i >= 0; i = pathParents.get(i) ) {
        picked = pathInstances.get(i);
    }
    return picked;
}

java::String
SketchpadDisplayFile::toText() const
{
    java::StringBuilder text;
    char line[160];
    for ( long i = 0; i < strokes.size(); i++ ) {
        const SketchpadStroke &stroke = strokes.get(i);
        snprintf(line, sizeof(line), "%s %ld %ld %ld %ld %d %d%s\n",
            SketchpadStrokeClass::getName(stroke.getStrokeClass()), java::Math::round(1000.0 * stroke.getStartX()),
            java::Math::round(1000.0 * stroke.getStartY()), java::Math::round(1000.0 * stroke.getEndX()),
            java::Math::round(1000.0 * stroke.getEndY()), stroke.getEntityId(), getPickedEntity(stroke),
            stroke.isMoving() ? " moving" : "");
        text.append(line);
    }
    return text.toString();
}
