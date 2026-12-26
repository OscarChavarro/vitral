#include <cmath>

#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadDocument.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadViewPersistence3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadViewSet3.h"

using jackson::databind::JsonNode;
typedef SketchpadView3 V;

static JsonNode
writeVector(const Vector3Dd &v)
{
    JsonNode array = JsonNode::newArray();
    array.add(JsonNode::newNumber(v.x()));
    array.add(JsonNode::newNumber(v.y()));
    array.add(JsonNode::newNumber(v.z()));
    return array;
}

static double
readNumber(const JsonNode &node, double defaultValue, bool positive)
{
    const double value = node.asDouble(defaultValue);
    return std::isfinite(value) && (value > 0.0 || !positive) ? value : defaultValue;
}

static Vector3Dd
readVector(const JsonNode &array)
{
    return Vector3Dd(readNumber(array.path(0L), 0.0, false), readNumber(array.path(1L), 0.0, false),
        readNumber(array.path(2L), 0.0, false));
}

JsonNode
SketchpadViewPersistence3::writeViewSet(const SketchpadViewSet3 &viewSet)
{
    JsonNode node = JsonNode::newObject();
    node.put("layout", JsonNode::newString(SketchpadViewSet3::getLayoutName(viewSet.getLayout())));
    node.put("workPoint", writeVector(viewSet.getWorkPoint()));
    for ( int i = 0; i < V::COUNT; i++ ) {
        const SketchpadView3 &view = viewSet.getView(i);
        JsonNode one = JsonNode::newObject();
        if ( view.isPerspective() ) {
            one.put("target", writeVector(view.getTarget()));
            one.put("azimuth", JsonNode::newNumber(view.getAzimuth()));
            one.put("elevation", JsonNode::newNumber(view.getElevation()));
            one.put("distance", JsonNode::newNumber(view.getDistance()));
            one.put("halfAperture", JsonNode::newNumber(view.getHalfAperture()));
        }
        else {
            one.put("u", JsonNode::newNumber(view.getCenterU()));
            one.put("v", JsonNode::newNumber(view.getCenterV()));
            one.put("halfSize", JsonNode::newNumber(view.getHalfSize()));
        }
        one.put("presentation", JsonNode::newString(SketchpadPresentation3::getName(viewSet.getPresentation(i))));
        node.put(view.getName(), one);
    }
    return node;
}

JsonNode
SketchpadViewPersistence3::write(const SketchpadDocument &document)
{
    JsonNode array = JsonNode::newArray();
    const java::ArrayList<int> ids = document.getModel().getPictureIds();
    for ( long i = 0; i < ids.size(); i++ ) {
        if ( document.getModel().getPicture(ids.get(i))->isThreeDimensional() ) {
            JsonNode node = writeViewSet(document.getViewSet(ids.get(i)));
            node.put("picture", JsonNode::newIntegralNumber(ids.get(i)));
            array.add(node);
        }
    }
    return array;
}

void
SketchpadViewPersistence3::read(const JsonNode &array, SketchpadDocument &outDocument)
{
    for ( long i = 0; i < array.size(); i++ ) {
        const JsonNode &node = array.path(i);
        const int pictureId = node.path("picture").asInt();
        if ( outDocument.getModel().getPicture(pictureId) == nullptr ) {
            continue;
        }
        SketchpadViewSet3 viewSet;
        const int layout = SketchpadViewSet3::findLayout(node.path("layout").asText().c_str());
        viewSet.setLayout(layout < SketchpadViewSet3::FOUR_VIEWS ? SketchpadViewSet3::FOUR_VIEWS : layout);
        viewSet.setWorkPoint(readVector(node.path("workPoint")));
        for ( int j = 0; j < V::COUNT; j++ ) {
            SketchpadView3 &view = viewSet.getView(j);
            const JsonNode &one = node.path(view.getName());
            view.setCenter(readNumber(one.path("u"), 0.0, false), readNumber(one.path("v"), 0.0, false));
            view.setHalfSize(readNumber(one.path("halfSize"), view.getHalfSize(), true));
            view.setTarget(readVector(one.path("target")));
            view.setOrientation(readNumber(one.path("azimuth"), view.getAzimuth(), false),
                readNumber(one.path("elevation"), view.getElevation(), false));
            view.setDistance(readNumber(one.path("distance"), view.getDistance(), true));
            view.setHalfAperture(readNumber(one.path("halfAperture"), view.getHalfAperture(), true));
            for ( int k = 0; k < SketchpadPresentation3::COUNT; k++ ) {
                const SketchpadPresentation3::Value value = static_cast<SketchpadPresentation3::Value>(k);
                if ( one.path("presentation").asText().equals(SketchpadPresentation3::getName(value)) ) {
                    viewSet.setPresentation(j, value);
                }
            }
        }
        outDocument.setViewSet(pictureId, viewSet);
    }
}
