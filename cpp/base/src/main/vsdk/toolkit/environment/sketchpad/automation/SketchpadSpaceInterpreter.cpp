#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/geometry/geometricProcessing/polyhedralBoundedSolidOperators/PolyhedralBoundedSolidModeler.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadPenStep.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadSpaceInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCommands.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadCommands3.h"

using jackson::databind::JsonNode;
typedef SketchpadEntityKind K;
typedef SketchpadView3 V;

static const double DEGREE = java::Math::PI / 180.0;

static JsonNode
number(double value)
{
    return JsonNode::newNumber(value);
}

static JsonNode
writeVector(const Vector3Dd &v)
{
    JsonNode array = JsonNode::newArray();
    array.add(number(v.x()));
    array.add(number(v.y()));
    array.add(number(v.z()));
    return array;
}

static SketchpadResult
invalid(const char *message)
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, message);
}

bool
SketchpadSpaceInterpreter::readVector(const JsonNode &node, Vector3Dd &outVector)
{
    if ( node.size() != 3 || !node.path(0L).isNumber() || !node.path(1L).isNumber() || !node.path(2L).isNumber() ) {
        return false;
    }
    outVector = Vector3Dd(node.path(0L).asDouble(), node.path(1L).asDouble(), node.path(2L).asDouble());
    return std::isfinite(outVector.x()) && std::isfinite(outVector.y()) && std::isfinite(outVector.z());
}

bool
SketchpadSpaceInterpreter::readPlace(const JsonNode &node, SketchpadPlace3 &outPlace, SketchpadResult &outProblem)
{
    Vector3Dd position;
    if ( node.isIntegralNumber() ) {
        outPlace = SketchpadPlace3(node.asInt());
        return true;
    }
    if ( readVector(node, position) ) {
        outPlace = SketchpadPlace3(position);
        return true;
    }
    outProblem = invalid("a 3D point is the id of a point, or [x, y, z]");
    return false;
}

bool
SketchpadSpaceInterpreter::readTurn(const JsonNode &arguments, double &scale, Vector3Dd &rotation)
{
    scale = arguments.path("scale").asDouble(scale);
    if ( arguments.path("rotation").isMissingNode() ) {
        return true;
    }
    if ( !readVector(arguments.path("rotation"), rotation) ) {
        return false;
    }
    rotation = rotation.multiply(DEGREE);
    return true;
}

SketchpadResult
SketchpadSpaceInterpreter::createInstance(const JsonNode &arguments)
{
    const SketchpadModel &model = session.getDocument().getModel();
    const JsonNode &master = arguments.path("master");
    const int pictureId = master.isIntegralNumber() ? master.asInt() : model.findPicture(master.asText());
    if ( model.getPicture(pictureId) == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
            java::String("there is no picture ") + master.asText());
    }
    Vector3Dd position;
    Vector3Dd rotation;
    double scale = 1.0;
    if ( !readVector(arguments.path("position"), position) || !readTurn(arguments, scale, rotation) ) {
        return invalid("position and rotation are lists of three numbers");
    }
    return SketchpadCommands3(session.getDocument()).createInstance(pictureId, position, scale, rotation);
}

SketchpadResult
SketchpadSpaceInterpreter::setInstance(const JsonNode &arguments)
{
    const int id = arguments.path("id").asInt();
    const SketchpadEntity *entityRef = session.getDocument().getModel().get(id);
    double scale = 1.0;
    Vector3Dd rotation;
    if ( entityRef != nullptr && entityRef->getKind() == K::INSTANCE3 ) {
        scale = std::exp(entityRef->getValue(6));
        rotation = Vector3Dd(entityRef->getValue(3), entityRef->getValue(4), entityRef->getValue(5));
    }
    if ( !readTurn(arguments, scale, rotation) ) {
        return invalid("the rotation is a list of three numbers");
    }
    return SketchpadCommands3(session.getDocument()).setInstance(id, scale, rotation);
}

static java::ArrayList<int>
readIds(const JsonNode &node)
{
    java::ArrayList<int> ids;
    for ( long i = 0; i < node.size(); i++ ) {
        ids.add(node.path(i).asInt());
    }
    return ids;
}

SketchpadResult
SketchpadSpaceInterpreter::createSolid(const JsonNode &arguments)
{
    SketchpadDocument &document = session.getDocument();
    const java::String shape = arguments.path("shape").asText();
    Vector3Dd base;
    if ( !readVector(arguments.path("base"), base) ) {
        return invalid("the base is a list of three numbers");
    }
    const double width = arguments.path("width").asDouble(2.0);
    const double depth = arguments.path("depth").asDouble(width);
    const double height = arguments.path("height").asDouble(width);
    const double middle = arguments.path("middle_height").asDouble(0.5 * height);
    const double radius = arguments.path("radius").asDouble(0.5 * width);
    const int sides = arguments.path("sides").asInt(6);
    java::ArrayList<int> solidIds;
    if ( shape.equals("box") ) {
        return SketchpadSolidCommands::createBox(document, base, width, depth, height);
    }
    if ( shape.equals("prism") ) {
        return SketchpadSolidCommands::createPrism(document, base, sides, radius, height);
    }
    if ( shape.equals("pyramid") ) {
        return SketchpadSolidCommands::createPyramid(document, base, sides, radius, height);
    }
    if ( shape.equals("wedge") ) {
        return SketchpadSolidCommands::createWedge(document, base, width, depth, height);
    }
    if ( shape.equals("chair") ) {
        return SketchpadSolidCommands::createChair(document, base, width, depth, middle, height, solidIds);
    }
    if ( shape.equals("house") ) {
        return SketchpadSolidCommands::createHouse(document, base, width, depth, middle, height, solidIds);
    }
    return invalid("the shape is box, prism, pyramid, wedge, chair or house");
}

SketchpadResult
SketchpadSpaceInterpreter::combineSolids(const JsonNode &arguments)
{
    typedef PolyhedralBoundedSolidModeler Modeler;
    const java::String name = arguments.path("operation").asText();
    const int operation = name.equals("union") ? static_cast<int>(Modeler::UNION) :
        name.equals("intersection") ? static_cast<int>(Modeler::INTERSECTION) :
        name.equals("difference") ? static_cast<int>(Modeler::SUBTRACT) : -1;
    return operation < 0 ? invalid("the operation is union, intersection or difference") :
        SketchpadSolidCommands::combine(session.getDocument(), arguments.path("a").asInt(),
            arguments.path("b").asInt(), operation);
}

void
SketchpadSpaceInterpreter::checkSolids(const JsonNode &arguments, JsonNode &outData, SketchpadResult &outResult)
    const
{
    java::ArrayList<SketchpadSolidCheck> checks;
    outResult = SketchpadSolidCommands::check(session.getDocument(), arguments.path("id").asInt(0),
        arguments.path("convex").asBoolean(), checks);
    JsonNode list = JsonNode::newArray();
    for ( long i = 0; i < checks.size(); i++ ) {
        const SketchpadSolidCheck &check = checks.get(i);
        JsonNode node = JsonNode::newObject();
        node.put("id", JsonNode::newIntegralNumber(check.getSolidId()));
        node.put("right", JsonNode::newBoolean(check.isOk()));
        if ( !check.isOk() ) {
            node.put("problem", JsonNode::newString(SketchpadSolidProblem::getName(check.getProblem())));
            node.put("message", JsonNode::newString(check.getMessage()));
            node.put("face", JsonNode::newIntegralNumber(check.getFaceId()));
            node.put("point", JsonNode::newIntegralNumber(check.getPointId()));
        }
        list.add(node);
    }
    outData.put("solids", list);
}

void
SketchpadSpaceInterpreter::describeViews(JsonNode &outData) const
{
    const SketchpadViewSet3 &viewSet = session.getDocument().getViewSet();
    outData.put("layout", JsonNode::newString(SketchpadViewSet3::getLayoutName(viewSet.getLayout())));
    JsonNode views = JsonNode::newArray();
    for ( int i = 0; i < V::COUNT; i++ ) {
        const V &view = viewSet.getView(i);
        JsonNode node = JsonNode::newObject();
        node.put("view", JsonNode::newString(view.getName()));
        node.put("presentation", JsonNode::newString(SketchpadPresentation3::getName(viewSet.getPresentation(i))));
        if ( view.isPerspective() ) {
            node.put("target", writeVector(view.getTarget()));
            node.put("eye", writeVector(view.getEye()));
            node.put("azimuth", number(view.getAzimuth() / DEGREE));
            node.put("elevation", number(view.getElevation() / DEGREE));
            node.put("distance", number(view.getDistance()));
            node.put("aperture", number(view.getHalfAperture()));
        }
        else {
            JsonNode center = JsonNode::newArray();
            center.add(number(view.getCenterU()));
            center.add(number(view.getCenterV()));
            node.put("center", center);
            node.put("half_size", number(view.getHalfSize()));
            node.put("work_plane", number(viewSet.getWorkPlane(i)));
        }
        views.add(node);
    }
    outData.put("views", views);
}

// False if it is given and is not a good number
static bool
readNumber(const JsonNode &node, bool positive, double &value)
{
    if ( node.isMissingNode() ) {
        return true;
    }
    value = node.asDouble(NAN);
    return std::isfinite(value) && (value > 0.0 || !positive);
}

SketchpadResult
SketchpadSpaceInterpreter::setView(const JsonNode &arguments)
{
    if ( !session.getDocument().isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "the current picture is flat, use view_set");
    }
    SketchpadViewSet3 viewSet = session.getDocument().getViewSet();
    if ( !arguments.path("layout").isMissingNode() ) {
        const int layout = SketchpadViewSet3::findLayout(arguments.path("layout").asText().c_str());
        if ( layout < SketchpadViewSet3::FOUR_VIEWS ) {
            return invalid("the layout is four, top, front, side or perspective");
        }
        viewSet.setLayout(layout);
    }
    const int kind = arguments.path("view").isMissingNode() ? -1 :
        SketchpadViewSet3::findLayout(arguments.path("view").asText().c_str());
    if ( !arguments.path("view").isMissingNode() && kind < 0 ) {
        return invalid("the view is top, front, side or perspective");
    }
    if ( !arguments.path("presentation").isMissingNode() ) {
        int presentation = 0;
        while ( presentation < SketchpadPresentation3::COUNT && !arguments.path("presentation").asText().equals(
            SketchpadPresentation3::getName(static_cast<SketchpadPresentation3::Value>(presentation))) ) {
            presentation++;
        }
        if ( presentation == SketchpadPresentation3::COUNT ) {
            return invalid("the presentation is wireframe, visible_lines or dashed_hidden");
        }
        for ( int i = 0; i < V::COUNT; i++ ) {
            if ( kind < 0 || kind == i ) {
                viewSet.setPresentation(i, static_cast<SketchpadPresentation3::Value>(presentation));
            }
        }
    }
    static const char *const FLAT_FIELDS[] = {"center", "half_size", "work_plane"};
    static const char *const SPACE_FIELDS[] = {"target", "azimuth", "elevation", "distance", "aperture"};
    for ( const char *field : FLAT_FIELDS ) {
        if ( !arguments.path(field).isMissingNode() && (kind < 0 || kind == V::PERSPECTIVE) ) {
            return invalid("center, half_size and work_plane are of the views top, front and side");
        }
    }
    for ( const char *field : SPACE_FIELDS ) {
        if ( !arguments.path(field).isMissingNode() && kind != V::PERSPECTIVE ) {
            return invalid("target, azimuth, elevation, distance and aperture are of the view perspective");
        }
    }
    if ( kind == V::PERSPECTIVE ) {
        V &view = viewSet.getView(kind);
        Vector3Dd target = view.getTarget();
        double azimuth = view.getAzimuth() / DEGREE;
        double elevation = view.getElevation() / DEGREE;
        double distance = view.getDistance();
        double aperture = view.getHalfAperture();
        if ( (!arguments.path("target").isMissingNode() && !readVector(arguments.path("target"), target)) ||
            !readNumber(arguments.path("azimuth"), false, azimuth) ||
            !readNumber(arguments.path("elevation"), false, elevation) || java::Math::abs(elevation) > 90.0 ||
            !readNumber(arguments.path("distance"), true, distance) ||
            !readNumber(arguments.path("aperture"), true, aperture) ) {
            return invalid("target is [x, y, z], elevation is from -90 to 90, distance and aperture are positive");
        }
        view.setTarget(target);
        view.setOrientation(azimuth * DEGREE, elevation * DEGREE);
        view.setDistance(distance);
        view.setHalfAperture(aperture);
    }
    else if ( kind >= 0 ) {
        V &view = viewSet.getView(kind);
        const JsonNode &center = arguments.path("center");
        double u = view.getCenterU();
        double v = view.getCenterV();
        double halfSize = view.getHalfSize();
        double workPlane = viewSet.getWorkPlane(kind);
        if ( (!center.isMissingNode() && center.size() != 2) || !readNumber(center.path(0L), false, u) ||
            !readNumber(center.path(1L), false, v) || !readNumber(arguments.path("half_size"), true, halfSize) ||
            !readNumber(arguments.path("work_plane"), false, workPlane) ) {
            return invalid("center is two numbers, half_size is positive and work_plane a number");
        }
        view.setCenter(u, v);
        view.setHalfSize(halfSize);
        viewSet.setWorkPlane(kind, workPlane);
    }
    session.getDocument().setViewSet(viewSet);
    if ( arguments.path("all").asBoolean() ) {
        session.showAll();
    }
    return SketchpadResult::success();
}

SketchpadResult
SketchpadSpaceInterpreter::pick(const JsonNode &arguments, JsonNode &outData)
{
    const SketchpadDocument &document = session.getDocument();
    if ( !document.isThreeDimensional() ) {
        return SketchpadResult::failure(SketchpadResult::INCOMPATIBLE, "the current picture is flat, use entity_pick");
    }
    const SketchpadViewSet3 &viewSet = document.getViewSet();
    double x = arguments.path("at").path(0L).asDouble();
    double y = arguments.path("at").path(1L).asDouble();
    if ( arguments.path("at").size() != 2 ) {
        Vector3Dd point;
        const int kind = SketchpadViewSet3::findLayout(arguments.path("view").asText().c_str());
        if ( kind < 0 || !readVector(arguments.path("point"), point) || !viewSet.toScope(kind, point, x, y) ) {
            return invalid("it needs a view and a point [x, y, z] that is seen in it, or at [x, y] of the scope");
        }
    }
    SketchpadPicker picker;
    picker.build(session.getDisplayFile());
    const SketchpadPick pick = viewSet.pick(picker, document.getModel(), x, y);
    double u;
    double v;
    viewSet.toView(pick.getView(), pick.getX(), pick.getY(), u, v);
    outData.put("id", JsonNode::newIntegralNumber(pick.getEntityId()));
    outData.put("view", JsonNode::newString(viewSet.getView(pick.getView()).getName()));
    JsonNode at = JsonNode::newArray();
    at.add(number(pick.getX()));
    at.add(number(pick.getY()));
    outData.put("at", at);
    if ( !pick.isEmpty() ) {
        outData.put("point", writeVector(viewSet.getView(pick.getView()).unproject(u, v, pick.getDepth())));
        outData.put("depth", number(pick.getDepth()));
    }
    JsonNode candidates = JsonNode::newArray();
    for ( long i = 0; i < pick.getCandidates().size(); i++ ) {
        JsonNode node = JsonNode::newObject();
        node.put("id", JsonNode::newIntegralNumber(pick.getCandidates().get(i)));
        node.put("depth", number(pick.getCandidateDepth(i)));
        node.put("hidden", JsonNode::newBoolean(pick.isCandidateHidden(i)));
        candidates.add(node);
    }
    outData.put("candidates", candidates);
    return SketchpadResult::success();
}

bool
SketchpadSpaceInterpreter::run(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    SketchpadCommands3 commands(session.getDocument());
    SketchpadPlace3 start;
    SketchpadPlace3 end;
    if ( name.equals("point3_create") ) {
        if ( readPlace(arguments.path("point"), start, outResult) ) {
            outResult = commands.createPoint(start);
        }
    }
    else if ( name.equals("line3_create") ) {
        if ( readPlace(arguments.path("start"), start, outResult) &&
            readPlace(arguments.path("end"), end, outResult) ) {
            outResult = commands.createLine(start, end);
        }
    }
    else if ( name.equals("instance3_create") ) {
        outResult = createInstance(arguments);
    }
    else if ( name.equals("instance3_set") ) {
        outResult = setInstance(arguments);
    }
    else if ( name.equals("distance3_create") ) {
        outResult = commands.createDistance(arguments.path("start").asInt(), arguments.path("end").asInt());
    }
    else if ( name.equals("point3_move") ) {
        Vector3Dd position;
        outResult = readVector(arguments.path("position"), position) ?
            commands.moveEntity(arguments.path("id").asInt(), position) :
            invalid("the position is a list of three numbers");
    }
    else if ( name.equals("solid_create") ) {
        outResult = createSolid(arguments);
    }
    else if ( name.equals("face3_create") ) {
        SketchpadSolidCheck check;
        outResult = SketchpadSolidCommands::createFace(session.getDocument(), readIds(arguments.path("points")),
            check);
    }
    else if ( name.equals("solid_from_faces") ) {
        SketchpadSolidCheck check;
        outResult = SketchpadSolidCommands::createSolid(session.getDocument(), readIds(arguments.path("faces")),
            arguments.path("correct_orientation").asBoolean(), check);
    }
    else if ( name.equals("solid_combine") ) {
        outResult = combineSolids(arguments);
    }
    else if ( name.equals("solid_check") ) {
        checkSolids(arguments, outData, outResult);
    }
    else if ( name.equals("entity3_pick") ) {
        outResult = pick(arguments, outData);
    }
    else if ( name.equals("view3_get") ) {
        if ( session.getDocument().isThreeDimensional() ) {
            describeViews(outData);
        }
        else {
            outResult = SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
                "the current picture is flat, use view_get");
        }
    }
    else if ( name.equals("view3_set") ) {
        outResult = setView(arguments);
        if ( outResult.isOk() ) {
            describeViews(outData);
        }
    }
    else {
        return false;
    }
    return true;
}
