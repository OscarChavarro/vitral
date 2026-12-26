#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadPenStep.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadSpaceInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintEvaluator.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadCommands3.h"
#include "vsdk/toolkit/environment/sketchpad/topology/SketchpadTopologyEditor.h"

using jackson::databind::JsonNode;
typedef SketchpadEntityKind K;
typedef SketchpadCommand C;

#define ID_FIELD "\"id\":{\"type\":\"integer\",\"description\":\"id of an entity\"}"
#define NUMBER_FIELD(name) "\"" name "\":{\"type\":\"number\"}"
#define TEXT_FIELD(name) "\"" name "\":{\"type\":\"string\"}"
#define FLAG_FIELD(name) "\"" name "\":{\"type\":\"boolean\"}"
#define POINT_FIELD(name) "\"" name "\":{\"description\":\"id of a point, [x, y] in the page, or " \
    "{x, y, on: [ids of lines or arcs that must pass by it]}\"}"
#define PICTURE_FIELD(name) "\"" name "\":{\"description\":\"id or name of a picture\"}"
#define IDS_FIELD(name) "\"" name "\":{\"type\":\"array\",\"items\":{\"type\":\"integer\"}}"
#define THING_FIELDS NUMBER_FIELD("x") "," NUMBER_FIELD("y") ",\"size\":{\"type\":\"number\",\"description\":" \
    "\"in inches: height of the letters, or half the side of an instance\"},\"angle\":{\"type\":\"number\"," \
    "\"description\":\"degrees, clockwise\"}"
#define VECTOR_FIELD(name) "\"" name "\":{\"type\":\"array\",\"items\":{\"type\":\"number\"}}"
#define POINT3_FIELD(name) "\"" name "\":{\"description\":\"id of a 3D point, or [x, y, z]\"}"
#define VIEW3_FIELD "\"view\":{\"type\":\"string\",\"enum\":[\"top\",\"front\",\"side\",\"perspective\"]}"
#define TURN3_FIELDS "\"scale\":{\"type\":\"number\"},\"rotation\":{\"type\":\"array\",\"items\":{\"type\":" \
    "\"number\"},\"description\":\"axis times angle, in degrees: [0, 0, 90] is a quarter of turn seen from above\"}"
#define NAME_FIELD "\"name\":{\"type\":\"string\",\"description\":\"letters, digits, - and _\"}"

static const SketchpadCommand COMMANDS[] = {
    {"session_status", C::QUERY, "Mode, current picture, solver, what the pen does and unsaved changes", "", ""},
    {"picture_list", C::QUERY, "The pictures of the drawing", "", ""},
    {"picture_get", C::QUERY, "All the entities of a picture (the current one without arguments)",
        PICTURE_FIELD("picture"), ""},
    {"entity_get", C::QUERY, "An entity with its values, relations and, for a constraint, its error", ID_FIELD,
        "[\"id\"]"},
    {"entity_pick", C::QUERY, "What is at a place of the page, as the pen would find it",
        NUMBER_FIELD("x") "," NUMBER_FIELD("y"), "[\"x\",\"y\"]"},
    {"line_create", C::EDIT, "A line between two points", POINT_FIELD("start") "," POINT_FIELD("end"),
        "[\"start\",\"end\"]"},
    {"arc_create", C::EDIT, "An arc from start to end around a center; a circle if start and end are the same",
        POINT_FIELD("center") "," POINT_FIELD("start") "," POINT_FIELD("end") ","
        "\"clockwise\":{\"type\":\"boolean\"}", "[\"center\",\"start\",\"end\"]"},
    {"point_create", C::EDIT, "A point", POINT_FIELD("point"), "[\"point\"]"},
    {"text_create", C::EDIT, "A text", TEXT_FIELD("text") "," THING_FIELDS, "[\"text\",\"x\",\"y\"]"},
    {"number_create", C::EDIT, "A number and the digits that show it; with scalar, other digits of that number",
        NUMBER_FIELD("value") ",\"scalar\":{\"type\":\"integer\"}," THING_FIELDS, "[\"x\",\"y\"]"},
    {"scalar_set", C::EDIT, "Changes the value of a scalar", ID_FIELD "," NUMBER_FIELD("value"),
        "[\"id\",\"value\"]"},
    {"entity_move", C::EDIT, "Moves an entity: a line goes with its first point to the place, without turning",
        ID_FIELD "," NUMBER_FIELD("x") "," NUMBER_FIELD("y"), "[\"id\",\"x\",\"y\"]"},
    {"entity_resize", C::EDIT, "Size and angle of an instance, text or number",
        ID_FIELD ",\"size\":{\"type\":\"number\"},\"angle\":{\"type\":\"number\"}", "[\"id\"]"},
    {"entity_merge", C::EDIT, "Makes one of two entities of the same kind, with their parts",
        "\"a\":{\"type\":\"integer\"},\"b\":{\"type\":\"integer\"}", "[\"a\",\"b\"]"},
    {"entity_delete", C::DESTRUCTIVE, "Deletes an entity and everything that depends on it", ID_FIELD, "[\"id\"]"},
    {"entity_fix", C::EDIT, "Fixes an entity in its place, or frees it", ID_FIELD "," FLAG_FIELD("fixed"),
        "[\"id\"]"},
    {"entity_show", C::EDIT, "Makes an entity visible, of construction (can be switched off) or hidden",
        ID_FIELD ",\"visibility\":{\"type\":\"string\",\"enum\":[\"visible\",\"construction\",\"hidden\"]}",
        "[\"id\",\"visibility\"]"},
    {"picture_create", C::EDIT, "A new empty picture, that becomes the current one",
        TEXT_FIELD("name") "," FLAG_FIELD("three_dimensional"), "[\"name\"]"},
    {"picture_select", C::EDIT, "Changes the current picture", PICTURE_FIELD("picture"), "[\"picture\"]"},
    {"picture_rename", C::EDIT, "Changes the name of a picture", PICTURE_FIELD("picture") "," TEXT_FIELD("name"),
        "[\"picture\",\"name\"]"},
    {"picture_delete", C::DESTRUCTIVE, "Deletes a picture; its instances stay as frames", PICTURE_FIELD("picture"),
        "[\"picture\"]"},
    {"instance_create", C::EDIT, "Puts a picture inside the current one; it follows the changes of its master",
        PICTURE_FIELD("master") "," THING_FIELDS, "[\"master\",\"x\",\"y\"]"},
    {"instance_change", C::EDIT, "An instance shows other picture", ID_FIELD "," PICTURE_FIELD("master"),
        "[\"id\",\"master\"]"},
    {"instance_dismember", C::EDIT, "Replaces an instance by lines and points that can be edited", ID_FIELD,
        "[\"id\"]"},
    {"attacher_set", C::EDIT, "Makes an entity an attacher of its picture, or not",
        ID_FIELD "," FLAG_FIELD("attacher"), "[\"id\"]"},
    {"definition_copy", C::EDIT, "Copies a picture and merges its attachers, in order, with entities",
        PICTURE_FIELD("definition") "," IDS_FIELD("targets") "," NUMBER_FIELD("x") "," NUMBER_FIELD("y") ","
        NUMBER_FIELD("scale"), "[\"definition\"]"},
    {"point3_create", C::EDIT, "A point of a picture in space (picture_create with three_dimensional)",
        POINT3_FIELD("point"), "[\"point\"]"},
    {"line3_create", C::EDIT, "A line between two points of the space", POINT3_FIELD("start") "," POINT3_FIELD("end"),
        "[\"start\",\"end\"]"},
    {"instance3_create", C::EDIT, "Puts a picture in space inside the current one",
        PICTURE_FIELD("master") "," VECTOR_FIELD("position") "," TURN3_FIELDS, "[\"master\",\"position\"]"},
    {"instance3_set", C::EDIT, "Scale and rotation of an instance in space", ID_FIELD "," TURN3_FIELDS, "[\"id\"]"},
    {"point3_move", C::EDIT, "Moves a point, line or instance of the space; a line goes with its first point",
        ID_FIELD "," VECTOR_FIELD("position"), "[\"id\",\"position\"]"},
    {"solid_create", C::EDIT, "A solid in a picture in space, with its base in the middle of the point given",
        "\"shape\":{\"type\":\"string\",\"enum\":[\"box\",\"prism\",\"pyramid\",\"wedge\",\"chair\",\"house\"]},"
        VECTOR_FIELD("base") "," NUMBER_FIELD("width") "," NUMBER_FIELD("depth") "," NUMBER_FIELD("height")
        ",\"middle_height\":{\"type\":\"number\",\"description\":\"of the seat of a chair, or the walls of a "
        "house\"},\"sides\":{\"type\":\"integer\"},\"radius\":{\"type\":\"number\",\"description\":"
        "\"of prisms and pyramids\"}", "[\"shape\",\"base\"]"},
    {"face3_create", C::EDIT, "A flat face with 3D points as corners, in order", IDS_FIELD("points"),
        "[\"points\"]"},
    {"solid_from_faces", C::EDIT, "Makes a solid of closed faces, or says why it is not one",
        IDS_FIELD("faces") "," FLAG_FIELD("correct_orientation"), "[\"faces\"]"},
    {"solid_combine", C::EDIT, "Boolean operation: the result takes the place of the two solids (vitral mode)",
        "\"a\":{\"type\":\"integer\"},\"b\":{\"type\":\"integer\"},\"operation\":{\"type\":\"string\","
        "\"enum\":[\"union\",\"intersection\",\"difference\"]}", "[\"a\",\"b\",\"operation\"]"},
    {"solid_check", C::QUERY, "Says if solids are right: closed, flat faces, orientation; without id, all of the picture",
        ID_FIELD ",\"convex\":{\"type\":\"boolean\",\"description\":\"also if they are convex\"}", ""},
    {"distance3_create", C::EDIT, "A number that shows the distance of two 3D points; scalar_set can change it",
        "\"start\":{\"type\":\"integer\"},\"end\":{\"type\":\"integer\"}", "[\"start\",\"end\"]"},
    {"entity3_pick", C::QUERY, "What the pen finds where a view shows a point, the nearest to the eye first",
        VIEW3_FIELD "," VECTOR_FIELD("point") "," VECTOR_FIELD("at"), ""},
    {"constraint_types", C::QUERY, "The types of constraint, with their variables and variations", "", ""},
    {"constraint_create", C::EDIT, "Makes a relation between entities; without variation, the nearest one",
        "\"type\":{\"type\":\"string\",\"description\":\"name or letter\"}," IDS_FIELD("variables")
        ",\"variation\":{\"type\":\"integer\"}", "[\"type\",\"variables\"]"},
    {"constraint_change", C::EDIT, "Changes the variation of a constraint",
        ID_FIELD ",\"variation\":{\"type\":\"integer\"}", "[\"id\",\"variation\"]"},
    {"constraint_delete", C::DESTRUCTIVE, "Deletes a constraint, or all of them", ID_FIELD "," FLAG_FIELD("all"),
        ""},
    {"snapshot_update", C::EDIT, "Fixed distances and changes of distance are measured again", "", ""},
    {"solve", C::EDIT, "Satisfies the constraints; with automatic, sets if it is done after each change",
        FLAG_FIELD("automatic"), ""},
    {"undo", C::EDIT, "Undoes the last change (only in the vitral mode)", "", ""},
    {"redo", C::EDIT, "Does again the last undone change", "", ""},
    {"mode_set", C::EDIT, "Changes the mode",
        "\"mode\":{\"type\":\"string\",\"enum\":[\"historical-1963\",\"synthesis-1963\",\"vitral\"]}",
        "[\"mode\"]"},
    {"view_get", C::QUERY, "The part of the page that is seen, and the display options", "", ""},
    {"view_set", C::VIEW, "Moves the window over the page",
        NUMBER_FIELD("x") "," NUMBER_FIELD("y")
        ",\"half_size\":{\"type\":\"number\",\"description\":\"inches from the center to the side\"},"
        FLAG_FIELD("all"), ""},
    {"view3_get", C::QUERY, "The four views of a picture in space, with their work planes", "", ""},
    {"view3_set", C::VIEW, "Changes a view of a picture in space, or which views are shown",
        VIEW3_FIELD ",\"layout\":{\"type\":\"string\",\"enum\":[\"four\",\"top\",\"front\",\"side\",\"perspective\"]},"
        VECTOR_FIELD("center") ",\"half_size\":{\"type\":\"number\"},\"work_plane\":{\"type\":\"number\","
        "\"description\":\"coordinate that the view does not show, for new points\"}," VECTOR_FIELD("target")
        ",\"azimuth\":{\"type\":\"number\",\"description\":\"degrees\"},\"elevation\":{\"type\":\"number\","
        "\"description\":\"degrees\"}," NUMBER_FIELD("distance") ",\"aperture\":{\"type\":\"number\","
        "\"description\":\"half size of the view over the distance to the eye: the convergence\"},"
        "\"presentation\":{\"type\":\"string\",\"enum\":[\"wireframe\",\"visible_lines\",\"dashed_hidden\"]},"
        FLAG_FIELD("all"), ""},
    {"display_options_set", C::VIEW, "What is shown",
        FLAG_FIELD("constraints") "," FLAG_FIELD("construction") "," FLAG_FIELD("expand_instances"), ""},
    {"view_capture", C::QUERY, "What is seen: the strokes with their entities, or an image",
        "\"format\":{\"type\":\"string\",\"enum\":[\"png\",\"strokes\",\"svg\"]},"
        "\"size\":{\"type\":\"integer\",\"minimum\":64,\"maximum\":2048}", ""},
    {"pen_script", C::DESTRUCTIVE,
        "Positions of the pen (scope, -1..1, or page; or view and point in space) with the button pressed at each one",
        "\"steps\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{\"at\":{\"type\":\"array\"},"
        "\"page\":{\"type\":\"array\"}," VIEW3_FIELD "," VECTOR_FIELD("point") ",\"candidate\":{\"type\":\"integer\"},"
        "\"free\":{\"type\":\"boolean\"},\"along_ray\":{\"type\":\"boolean\"},"
        "\"button\":{\"type\":\"string\"}}}},\"master\":{\"description\":"
        "\"picture for instance\"},\"constraint\":{\"type\":\"string\"},\"text\":{\"type\":\"string\"}",
        "[\"steps\"]"},
    {"scene_list", C::QUERY, "The stored scenes", "", ""},
    {"scene_save", C::STORE, "Stores the drawing as a scene, with an optional script that is played in the demos",
        NAME_FIELD "," TEXT_FIELD("title") "," TEXT_FIELD("description")
        ",\"script\":{\"type\":\"array\",\"items\":{\"type\":\"object\"},\"description\":\"steps {at: [x, y] of "
        "the scope or page: [x, y], button} or {command, arguments}, each with ms and caption\"},"
        FLAG_FIELD("replace"), "[\"name\"]"},
    {"scene_load", C::DESTRUCTIVE, "Takes a scene as the drawing",
        NAME_FIELD ",\"discard_changes\":{\"type\":\"boolean\"}", "[\"name\"]"},
    {"scene_delete", C::STORE_DESTRUCTIVE, "Deletes a stored scene", NAME_FIELD, "[\"name\"]"},
    {"demo_list", C::QUERY, "The stored demos", "", ""},
    {"demo_save", C::STORE, "Stores a demo: a list of scenes with the time that each one remains",
        NAME_FIELD "," TEXT_FIELD("title") "," TEXT_FIELD("description")
        ",\"scenes\":{\"type\":\"array\",\"items\":{\"type\":\"object\",\"properties\":{" TEXT_FIELD("scene") ","
        NUMBER_FIELD("seconds") "," FLAG_FIELD("script") "},\"required\":[\"scene\"]}}," FLAG_FIELD("loop") ","
        FLAG_FIELD("replace"), "[\"name\",\"scenes\"]"},
    {"demo_delete", C::STORE_DESTRUCTIVE, "Deletes a stored demo", NAME_FIELD, "[\"name\"]"},
    {"demo_start", C::DEMO, "Plays a demo; the drawing of the user comes back at its end", NAME_FIELD, "[\"name\"]"},
    {"demo_pause", C::DEMO, "Stops the time of the demo", "", ""},
    {"demo_resume", C::DEMO, "Continues the demo", "", ""},
    {"demo_next", C::DEMO, "Shows the next scene", "", ""},
    {"demo_previous", C::DEMO, "Shows the previous scene", "", ""},
    {"demo_go_to", C::DEMO, "Shows a scene, from its begin",
        "\"scene\":{\"description\":\"name, or place from 0\"}", "[\"scene\"]"},
    {"demo_set_speed", C::DEMO, "1 is the speed of the scenes", NUMBER_FIELD("speed"), "[\"speed\"]"},
    {"demo_stop", C::DEMO, "Ends the demo", "", ""},
    {"demo_status", C::QUERY, "Scene, step, position and state of the demo; remaining_ms says when to ask again",
        "", ""}
};

static JsonNode
number(double value)
{
    return JsonNode::newNumber(value);
}

static JsonNode
integral(long value)
{
    return JsonNode::newIntegralNumber(value);
}

static JsonNode
text(const java::String &value)
{
    return JsonNode::newString(value);
}

static JsonNode
flag(bool value)
{
    return JsonNode::newBoolean(value);
}

static SketchpadResult
invalid(const java::String &message)
{
    return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, message);
}

SketchpadCommandInterpreter::SketchpadCommandInterpreter(SketchpadSession *inSessionRef,
    SketchpadWorkspace *inWorkspaceRef)
    : sessionRef(inSessionRef), workspaceRef(inWorkspaceRef)
{
}

int
SketchpadCommandInterpreter::getCommandCount()
{
    return static_cast<int>(sizeof(COMMANDS) / sizeof(COMMANDS[0]));
}

const SketchpadCommand &
SketchpadCommandInterpreter::getCommand(int index)
{
    return COMMANDS[index];
}

java::String
SketchpadCommandInterpreter::getSchema(const SketchpadCommand &command)
{
    java::String schema("{\"type\":\"object\",\"properties\":{");
    schema = schema + command.propertiesRef + "}";
    if ( command.requiredRef[0] != '\0' ) {
        schema = schema + ",\"required\":" + command.requiredRef;
    }
    return schema + "}";
}

SketchpadDocument &
SketchpadCommandInterpreter::getDocument() const
{
    return sessionRef->getDocument();
}

const SketchpadModel &
SketchpadCommandInterpreter::getModel() const
{
    return sessionRef->getDocument().getModel();
}

bool
SketchpadCommandInterpreter::readIds(const JsonNode &node, java::ArrayList<int> &outIds)
{
    for ( long i = 0; i < node.size(); i++ ) {
        if ( !node.path(i).isIntegralNumber() ) {
            return false;
        }
        outIds.add(node.path(i).asInt());
    }
    return node.isArray() || node.isMissingNode();
}

bool
SketchpadCommandInterpreter::readPlace(const JsonNode &node, SketchpadPlace &outPlace,
    SketchpadResult &outProblem) const
{
    if ( node.isIntegralNumber() ) {
        outPlace = SketchpadPlace(node.asInt());
        return true;
    }
    if ( node.isArray() && node.size() == 2 && node.path(0L).isNumber() && node.path(1L).isNumber() ) {
        outPlace = SketchpadPlace(node.path(0L).asDouble(), node.path(1L).asDouble());
        return true;
    }
    if ( node.isObject() && node.path("x").isNumber() && node.path("y").isNumber() ) {
        outPlace = SketchpadPlace(node.path("x").asDouble(), node.path("y").asDouble());
        if ( readIds(node.path("on"), outPlace.getCrossed()) ) {
            for ( long i = 0; i < outPlace.getCrossed().size(); i++ ) {
                const int id = outPlace.getCrossed().get(i);
                if ( !getModel().isKind(id, K::LINE) && !getModel().isKind(id, K::ARC) ) {
                    outProblem = invalid(java::String::format("entity %d is not a line or an arc", id));
                    return false;
                }
            }
            return true;
        }
    }
    outProblem = invalid("a point is the id of a point, [x, y], or {x, y, on}");
    return false;
}

SketchpadResult
SketchpadCommandInterpreter::readPicture(const JsonNode &node, int &outPictureId) const
{
    outPictureId = node.isIntegralNumber() ? node.asInt() : getModel().findPicture(node.asText());
    if ( getModel().getPicture(outPictureId) == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::UNKNOWN_PICTURE,
            java::String("there is no picture ") + node.asText());
    }
    return SketchpadResult::success(outPictureId);
}

// Descriptions

void
SketchpadCommandInterpreter::describeReport(JsonNode &outData) const
{
    const SketchpadSolveReport &report = getDocument().getReport();
    JsonNode solve = JsonNode::newObject();
    solve.put("status", text(report.getStatusName()));
    solve.put("method", text(report.getMethodName()));
    solve.put("iterations", integral(report.getIterations()));
    solve.put("maximum_residual", number(report.getMaximumResidual()));
    JsonNode worst = JsonNode::newArray();
    for ( long i = 0; i < report.getWorstConstraints().size(); i++ ) {
        worst.add(integral(report.getWorstConstraints().get(i)));
    }
    solve.put("worst_constraints", worst);
    outData.put("solve", solve);
}

void
SketchpadCommandInterpreter::describeStatus(JsonNode &outData) const
{
    const SketchpadDocument &document = getDocument();
    const SketchpadPen &pen = sessionRef->getPen();
    outData.put("mode", text(SketchpadMode::getName(document.getMode())));
    outData.put("picture", integral(document.getCurrentPictureId()));
    outData.put("picture_name", text(getModel().getPicture(document.getCurrentPictureId())->getName()));
    outData.put("automatic_solve", flag(document.isSolving()));
    outData.put("moving", integral(pen.getMovingId()));
    outData.put("unsaved_changes", flag(document.isModified()));
    outData.put("can_undo", flag(document.canUndo()));
    outData.put("demo", flag(workspaceRef != nullptr && workspaceRef->getPlayer().isActive()));
    describeReport(outData);
}

void
SketchpadCommandInterpreter::describePicture(int pictureId, JsonNode &outData) const
{
    const SketchpadPicture &picture = *getModel().getPicture(pictureId);
    outData.put("id", integral(pictureId));
    outData.put("name", text(picture.getName()));
    outData.put("three_dimensional", flag(picture.isThreeDimensional()));
    JsonNode attachers = JsonNode::newArray();
    for ( long i = 0; i < picture.getAttachers().size(); i++ ) {
        attachers.add(integral(picture.getAttachers().get(i)));
    }
    outData.put("attachers", attachers);
    JsonNode entities = JsonNode::newArray();
    for ( long i = 0; i < picture.getEntities().size(); i++ ) {
        entities.add(SketchpadPersistence::writeEntity(*getModel().get(picture.getEntities().get(i))));
    }
    outData.put("entities", entities);
}

void
SketchpadCommandInterpreter::describeView(JsonNode &outData) const
{
    const SketchpadWindow &window = getDocument().getWindow();
    const SketchpadDisplayOptions &options = getDocument().getDisplayOptions();
    outData.put("x", number(window.getCenterX()));
    outData.put("y", number(window.getCenterY()));
    outData.put("half_size", number(window.getHalfSize()));
    outData.put("constraints", flag(options.isShowingConstraints()));
    outData.put("construction", flag(options.isShowingConstruction()));
    outData.put("expand_instances", flag(options.isExpandingInstances()));
}

void
SketchpadCommandInterpreter::describeDemo(JsonNode &outData) const
{
    const SketchpadDemoPlayer &player = workspaceRef->getPlayer();
    static const char *const STATES[] = {"stopped", "playing", "paused"};
    outData.put("state", text(STATES[player.getState()]));
    if ( !player.isActive() ) {
        return;
    }
    outData.put("name", text(player.getName()));
    outData.put("title", text(player.getTitle()));
    outData.put("started_by", text(player.getStartedBy()));
    outData.put("scene", text(player.getSceneName()));
    outData.put("scene_index", integral(player.getSceneIndex()));
    outData.put("scene_count", integral(player.getSceneCount()));
    outData.put("step", integral(player.getStepIndex()));
    outData.put("step_count", integral(player.getStepCount()));
    outData.put("caption", text(player.getCaption()));
    outData.put("position_ms", number(player.getPosition()));
    outData.put("duration_ms", number(player.getSceneDuration()));
    outData.put("remaining_ms", number((player.getSceneDuration() - player.getPosition()) / player.getSpeed()));
    outData.put("speed", number(player.getSpeed()));
    if ( player.getProblem().length() > 0 ) {
        outData.put("problem", text(player.getProblem()));
    }
}

void
SketchpadCommandInterpreter::describeTypes(JsonNode &outData)
{
    JsonNode types = JsonNode::newArray();
    for ( int i = 0; i < SketchpadConstraintType::COUNT; i++ ) {
        const SketchpadConstraintDescriptor &descriptor = SketchpadConstraintCatalog::get(i);
        JsonNode node = JsonNode::newObject();
        node.put("type", text(descriptor.nameRef));
        node.put("letter", text(java::String::format("%c", descriptor.glyph)));
        node.put("description", text(descriptor.descriptionRef));
        JsonNode variables = JsonNode::newArray();
        for ( const char *roleRef = descriptor.rolesRef; *roleRef != '\0'; roleRef++ ) {
            const char *role = "point, or instance, text or digits by their center";
            switch ( *roleRef ) {
              case 'h':
                role = "point";
                break;
              case 'i':
                role = "instance";
                break;
              case '4':
                role = "instance, text or digits";
                break;
              case 's':
                role = "scalar";
                break;
              case 'q':
                role = "3D point";
                break;
              case 'j':
                role = "3D instance";
                break;
              default:
                break;
            }
            variables.add(text(role));
        }
        node.put("variables", variables);
        node.put("variations", text(descriptor.variationsRef));
        types.add(node);
    }
    outData.put("types", types);
}

SketchpadResult
SketchpadCommandInterpreter::capture(const JsonNode &arguments, JsonNode &outData) const
{
    const SketchpadDisplayFile &file = sessionRef->getDisplayFile();
    outData.put("truncated", flag(file.isTruncated()));
    outData.put("stroke_count", integral(file.getStrokes().size()));
    if ( arguments.path("format").asText().equals("svg") ) {
        outData.put("svg", text(SketchpadPersistence::toSvg(file)));
        return SketchpadResult::success();
    }
    if ( !arguments.path("format").asText("strokes").equals("strokes") ) {
        // The image is added by who can make it
        return SketchpadResult::success();
    }
    JsonNode strokes = JsonNode::newArray();
    for ( long i = 0; i < file.getStrokes().size(); i++ ) {
        const SketchpadStroke &stroke = file.getStrokes().get(i);
        JsonNode node = JsonNode::newArray();
        node.add(number(1e-4 * std::floor(1e4 * stroke.getStartX() + 0.5)));
        node.add(number(1e-4 * std::floor(1e4 * stroke.getStartY() + 0.5)));
        node.add(number(1e-4 * std::floor(1e4 * stroke.getEndX() + 0.5)));
        node.add(number(1e-4 * std::floor(1e4 * stroke.getEndY() + 0.5)));
        node.add(integral(file.getPickedEntity(stroke)));
        node.add(text(SketchpadStrokeClass::getName(stroke.getStrokeClass())));
        strokes.add(node);
    }
    outData.put("strokes", strokes);
    outData.put("columns", text("x0, y0, x1, y1 in the scope (-1..1), entity, class"));
    return SketchpadResult::success();
}

// Groups of commands. Each one gives false if the name is not of it

bool
SketchpadCommandInterpreter::runQuery(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    if ( name.equals("session_status") ) {
        describeStatus(outData);
    }
    else if ( name.equals("picture_list") ) {
        JsonNode pictures = JsonNode::newArray();
        const java::ArrayList<int> ids = getModel().getPictureIds();
        for ( long i = 0; i < ids.size(); i++ ) {
            const SketchpadPicture &picture = *getModel().getPicture(ids.get(i));
            JsonNode node = JsonNode::newObject();
            node.put("id", integral(picture.getId()));
            node.put("name", text(picture.getName()));
            node.put("entities", integral(picture.getEntities().size()));
            node.put("attachers", integral(picture.getAttachers().size()));
            node.put("instances", integral(getModel().getInstancesOf(picture.getId()).size()));
            node.put("current", flag(picture.getId() == getDocument().getCurrentPictureId()));
            pictures.add(node);
        }
        outData.put("pictures", pictures);
    }
    else if ( name.equals("picture_get") ) {
        int pictureId = getDocument().getCurrentPictureId();
        if ( !arguments.path("picture").isMissingNode() ) {
            outResult = readPicture(arguments.path("picture"), pictureId);
        }
        if ( outResult.isOk() ) {
            describePicture(pictureId, outData);
        }
    }
    else if ( name.equals("entity_get") ) {
        const SketchpadEntity *entityRef = getModel().get(arguments.path("id").asInt());
        if ( entityRef == nullptr ) {
            outResult = SketchpadResult::failure(SketchpadResult::UNKNOWN_ENTITY,
                java::String("there is no entity ") + arguments.path("id").asText());
            return true;
        }
        outData.put("entity", SketchpadPersistence::writeEntity(*entityRef));
        outData.put("picture", integral(entityRef->getPictureId()));
        outData.put("attacher", flag(getModel().isAttacher(entityRef->getId())));
        if ( K::isFourThing(entityRef->getKind()) ) {
            outData.put("size", number(entityRef->getSize()));
            outData.put("angle", number(entityRef->getAngle() * 180.0 / java::Math::PI));
        }
        if ( entityRef->getKind() == K::CONSTRAINT ) {
            outData.put("error", number(SketchpadConstraintEvaluator::evaluateError(getModel(), *entityRef)));
        }
    }
    else if ( name.equals("entity_pick") && getDocument().isThreeDimensional() ) {
        outResult = SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
            "the current picture is in space, use entity3_pick");
    }
    else if ( name.equals("entity_pick") ) {
        const SketchpadWindow &window = getDocument().getWindow();
        SketchpadPicker picker;
        picker.build(sessionRef->getDisplayFile());
        const SketchpadPick pick = picker.pick(getModel(), window.toScopeX(arguments.path("x").asDouble()),
            window.toScopeY(arguments.path("y").asDouble()), SketchpadUnits::PICK_TOLERANCE);
        outData.put("id", integral(pick.getEntityId()));
        outData.put("x", number(window.toPageX(pick.getX())));
        outData.put("y", number(window.toPageY(pick.getY())));
        JsonNode candidates = JsonNode::newArray();
        for ( long i = 0; i < pick.getCandidates().size(); i++ ) {
            candidates.add(integral(pick.getCandidates().get(i)));
        }
        outData.put("candidates", candidates);
    }
    else {
        return false;
    }
    return true;
}

bool
SketchpadCommandInterpreter::runDrawing(const java::String &name, const JsonNode &arguments, JsonNode &,
    SketchpadResult &outResult)
{
    SketchpadDocument &document = getDocument();
    const int id = arguments.path("id").asInt();
    const double x = arguments.path("x").asDouble();
    const double y = arguments.path("y").asDouble();
    const double angle = arguments.path("angle").asDouble() * java::Math::PI / 180.0;
    const double size = arguments.path("size").asDouble(0.2);
    SketchpadPlace start;
    SketchpadPlace end;
    if ( name.equals("line_create") ) {
        if ( readPlace(arguments.path("start"), start, outResult) && readPlace(arguments.path("end"), end, outResult) ) {
            outResult = document.createLine(start, end);
        }
    }
    else if ( name.equals("arc_create") ) {
        SketchpadPlace center;
        if ( readPlace(arguments.path("center"), center, outResult) &&
            readPlace(arguments.path("start"), start, outResult) && readPlace(arguments.path("end"), end, outResult) ) {
            // Of the two arcs, the one with this sign
            const double half = arguments.path("clockwise").asBoolean() ? -java::Math::PI : java::Math::PI;
            outResult = document.createArc(center, start, end, half);
        }
    }
    else if ( name.equals("point_create") ) {
        if ( readPlace(arguments.path("point"), start, outResult) ) {
            outResult = document.createPoint(start);
        }
    }
    else if ( name.equals("text_create") ) {
        outResult = document.createText(arguments.path("text").asText(), size, angle, x, y);
    }
    else if ( name.equals("number_create") ) {
        outResult = arguments.path("scalar").isMissingNode() ?
            document.createNumber(arguments.path("value").asDouble(), size, angle, x, y) :
            document.createDigits(arguments.path("scalar").asInt(), size, angle, x, y);
    }
    else if ( name.equals("scalar_set") ) {
        outResult = document.setScalar(id, arguments.path("value").asDouble());
    }
    else if ( name.equals("entity_move") ) {
        outResult = document.moveEntity(id, x, y);
    }
    else if ( name.equals("entity_resize") ) {
        const SketchpadEntity *entityRef = getModel().get(id);
        outResult = entityRef == nullptr ? document.setSizeAndAngle(id, 1.0, 0.0) : document.setSizeAndAngle(id,
            arguments.path("size").asDouble(entityRef->getSize()),
            arguments.path("angle").isMissingNode() ? entityRef->getAngle() : angle);
    }
    else if ( name.equals("entity_merge") ) {
        outResult = document.mergeEntities(arguments.path("a").asInt(), arguments.path("b").asInt());
    }
    else if ( name.equals("entity_delete") ) {
        outResult = document.deleteEntity(id);
    }
    else if ( name.equals("entity_fix") ) {
        outResult = document.setFixed(id, arguments.path("fixed").asBoolean(true));
    }
    else if ( name.equals("entity_show") ) {
        const java::String visibility = arguments.path("visibility").asText();
        outResult = document.setVisibility(id, visibility.equals("hidden") ? SketchpadVisibility::HIDDEN :
            (visibility.equals("construction") ? SketchpadVisibility::CONSTRUCTION : SketchpadVisibility::VISIBLE));
    }
    else {
        return false;
    }
    return true;
}

bool
SketchpadCommandInterpreter::runStructure(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    SketchpadDocument &document = getDocument();
    const int id = arguments.path("id").asInt();
    int pictureId = 0;
    if ( name.equals("picture_create") ) {
        outResult = document.createPicture(arguments.path("name").asText(),
            arguments.path("three_dimensional").asBoolean());
        if ( outResult.isOk() ) {
            document.selectPicture(outResult.getId());
            outData.put("picture", integral(outResult.getId()));
        }
    }
    else if ( name.equals("picture_select") || name.equals("picture_rename") || name.equals("picture_delete") ) {
        outResult = readPicture(arguments.path("picture"), pictureId);
        if ( outResult.isOk() ) {
            outResult = name.equals("picture_select") ? document.selectPicture(pictureId) :
                (name.equals("picture_rename") ?
                    document.renamePicture(pictureId, arguments.path("name").asText()) :
                    document.deletePicture(pictureId));
        }
    }
    else if ( name.equals("instance_create") ) {
        outResult = readPicture(arguments.path("master"), pictureId);
        if ( outResult.isOk() ) {
            outResult = document.createInstance(pictureId, arguments.path("size").asDouble(),
                arguments.path("angle").asDouble() * java::Math::PI / 180.0, arguments.path("x").asDouble(),
                arguments.path("y").asDouble());
        }
    }
    else if ( name.equals("instance_change") ) {
        outResult = readPicture(arguments.path("master"), pictureId);
        if ( outResult.isOk() ) {
            outResult = document.changeInstance(id, pictureId);
        }
    }
    else if ( name.equals("instance_dismember") ) {
        outResult = document.dismember(id);
    }
    else if ( name.equals("attacher_set") ) {
        outResult = document.setAttacher(id, arguments.path("attacher").asBoolean(true));
    }
    else if ( name.equals("definition_copy") ) {
        java::ArrayList<int> targets;
        java::ArrayList<int> copies;
        outResult = readPicture(arguments.path("definition"), pictureId);
        if ( outResult.isOk() && !readIds(arguments.path("targets"), targets) ) {
            outResult = invalid("targets is a list of ids, with 0 for an attacher that stays free");
        }
        if ( outResult.isOk() ) {
            outResult = document.copyDefinition(pictureId, targets, arguments.path("x").asDouble(),
                arguments.path("y").asDouble(), arguments.path("scale").asDouble(1.0), copies);
        }
    }
    else {
        return false;
    }
    return true;
}

bool
SketchpadCommandInterpreter::runConstraints(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    SketchpadDocument &document = getDocument();
    if ( name.equals("constraint_types") ) {
        describeTypes(outData);
    }
    else if ( name.equals("constraint_create") ) {
        int type = SketchpadConstraintCatalog::find(arguments.path("type").asText().c_str());
        if ( type >= 0 && document.isThreeDimensional() && SketchpadCommands3::toSpaceType(type) >= 0 ) {
            // The letters are the same
            type = SketchpadCommands3::toSpaceType(type);
        }
        java::ArrayList<int> variables;
        if ( type < 0 ) {
            outResult = invalid(java::String("unknown type of constraint, see constraint_types: ") +
                arguments.path("type").asText());
        }
        else if ( !readIds(arguments.path("variables"), variables) ) {
            outResult = invalid("variables is a list of ids");
        }
        else {
            outResult = document.createConstraint(type, variables,
                arguments.path("variation").asInt(SketchpadTopologyEditor::NEAREST_VARIATION));
        }
    }
    else if ( name.equals("constraint_change") ) {
        outResult = document.setConstraintVariation(arguments.path("id").asInt(), arguments.path("variation").asInt());
    }
    else if ( name.equals("constraint_delete") ) {
        const int id = arguments.path("id").asInt();
        if ( arguments.path("all").asBoolean() ) {
            outResult = document.deleteAllConstraints();
        }
        else if ( getModel().get(id) != nullptr && !getModel().isKind(id, K::CONSTRAINT) ) {
            outResult = invalid(java::String::format("entity %d is not a constraint", id));
        }
        else {
            outResult = document.deleteEntity(id);
        }
    }
    else if ( name.equals("snapshot_update") ) {
        outResult = document.takeSnapshot();
    }
    else if ( name.equals("solve") ) {
        if ( arguments.path("automatic").isBoolean() ) {
            document.setSolving(arguments.path("automatic").asBoolean());
        }
        document.beginCommand();
        document.solve();
        document.endCommand(true);
    }
    else if ( name.equals("undo") ) {
        outResult = document.undo();
    }
    else if ( name.equals("redo") ) {
        outResult = document.redo();
    }
    else if ( name.equals("mode_set") ) {
        for ( int i = SketchpadMode::HISTORICAL_1963; i <= SketchpadMode::VITRAL; i++ ) {
            if ( arguments.path("mode").asText().equals(SketchpadMode::getName(static_cast<SketchpadMode::Value>(i))) ) {
                document.setMode(static_cast<SketchpadMode::Value>(i));
                return true;
            }
        }
        outResult = invalid("unknown mode");
    }
    else {
        return false;
    }
    return true;
}

SketchpadResult
SketchpadCommandInterpreter::runPenScript(const JsonNode &arguments, JsonNode &outData)
{
    SketchpadRegisters &registers = sessionRef->getPen().getRegisters();
    if ( !arguments.path("master").isMissingNode() ) {
        int pictureId = 0;
        const SketchpadResult result = readPicture(arguments.path("master"), pictureId);
        if ( !result.isOk() ) {
            return result;
        }
        registers.setMasterPictureId(pictureId);
    }
    if ( arguments.path("constraint").isString() ) {
        const int type = SketchpadConstraintCatalog::find(arguments.path("constraint").asText().c_str());
        if ( type < 0 ) {
            return invalid("unknown type of constraint, see constraint_types");
        }
        registers.setConstraintType(type);
    }
    if ( arguments.path("text").isString() ) {
        registers.setText(arguments.path("text").asText());
    }
    const JsonNode &steps = arguments.path("steps");
    for ( long i = 0; i < steps.size(); i++ ) {
        const JsonNode &button = steps.path(i).path("button");
        if ( button.isString() && SketchpadButton::find(button.asText().c_str()) < 0 ) {
            return invalid(java::String("unknown button ") + button.asText());
        }
    }
    for ( long i = 0; i < steps.size(); i++ ) {
        const JsonNode &step = steps.path(i);
        SketchpadResult result;
        if ( SketchpadPenStep::hasPlace(step) ) {
            double x = 0.0;
            double y = 0.0;
            result = SketchpadPenStep::findPlace(step, *sessionRef, x, y);
            if ( result.isOk() ) {
                sessionRef->movePen(x, y, 0.0);
            }
        }
        if ( result.isOk() ) {
            result = SketchpadPenStep::press(step, *sessionRef);
        }
        // The user finds the pen as it was
        sessionRef->getPen().setAlongRay(false);
        sessionRef->getPen().setSnapping(true);
        if ( !result.isOk() ) {
            outData.put("failed_step", integral(i));
            return result;
        }
    }
    return SketchpadResult::success();
}

bool
SketchpadCommandInterpreter::runView(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    SketchpadDocument &document = getDocument();
    if ( name.equals("view_get") ) {
        describeView(outData);
    }
    else if ( name.equals("view_set") ) {
        if ( arguments.path("all").asBoolean() ) {
            sessionRef->showAll();
        }
        else if ( document.isThreeDimensional() ) {
            outResult = SketchpadResult::failure(SketchpadResult::INCOMPATIBLE,
                "the current picture is in space, use view3_set");
            return true;
        }
        SketchpadWindow window = document.getWindow();
        window.setCenter(arguments.path("x").asDouble(window.getCenterX()),
            arguments.path("y").asDouble(window.getCenterY()));
        window.setHalfSize(arguments.path("half_size").asDouble(window.getHalfSize()));
        document.setWindow(window);
        describeView(outData);
    }
    else if ( name.equals("display_options_set") ) {
        SketchpadDisplayOptions options = document.getDisplayOptions();
        options.setShowingConstraints(arguments.path("constraints").asBoolean(options.isShowingConstraints()));
        options.setShowingConstruction(arguments.path("construction").asBoolean(options.isShowingConstruction()));
        options.setExpandingInstances(arguments.path("expand_instances").asBoolean(options.isExpandingInstances()));
        document.setDisplayOptions(options);
        describeView(outData);
    }
    else if ( name.equals("view_capture") ) {
        outResult = capture(arguments, outData);
    }
    else if ( name.equals("pen_script") ) {
        outResult = runPenScript(arguments, outData);
    }
    else {
        return false;
    }
    return true;
}

bool
SketchpadCommandInterpreter::runLibrary(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    const SketchpadSceneLibrary &library = workspaceRef->getLibrary();
    const java::String stored = arguments.path("name").asText();
    const bool isDemo = name.startsWith("demo_");
    const SketchpadSceneLibrary::Type type = isDemo ? SketchpadSceneLibrary::DEMO : SketchpadSceneLibrary::SCENE;
    if ( name.equals("scene_list") || name.equals("demo_list") ) {
        JsonNode list = JsonNode::newArray();
        const java::ArrayList<java::String> names = library.list(type);
        for ( long i = 0; i < names.size(); i++ ) {
            JsonNode tree;
            JsonNode node = JsonNode::newObject();
            node.put("name", text(names.get(i)));
            if ( library.load(type, names.get(i), tree).isOk() ) {
                node.put("title", text(tree.path("title").asText()));
                node.put("description", text(tree.path("description").asText()));
                if ( isDemo ) {
                    node.put("scenes", tree.path("scenes"));
                }
                else {
                    node.put("script_steps", integral(tree.path("script").size()));
                }
            }
            node.put("shipped", flag(library.isShipped(type, names.get(i))));
            list.add(node);
        }
        outData.put(isDemo ? "demos" : "scenes", list);
    }
    else if ( name.equals("scene_save") ) {
        JsonNode tree = JsonNode::newObject();
        tree.put("title", text(arguments.path("title").asText(stored)));
        tree.put("description", text(arguments.path("description").asText("")));
        tree.put("drawing", SketchpadPersistence::writeDocument(getDocument()));
        if ( arguments.path("script").isArray() ) {
            tree.put("script", arguments.path("script"));
        }
        outResult = library.save(type, stored, tree, arguments.path("replace").asBoolean());
        if ( outResult.isOk() && !workspaceRef->getPlayer().isActive() ) {
            getDocument().setSaved();
        }
    }
    else if ( name.equals("scene_load") ) {
        JsonNode tree;
        outResult = library.load(type, stored, tree);
        if ( outResult.isOk() && getDocument().isModified() && !arguments.path("discard_changes").asBoolean() ) {
            outResult = SketchpadResult::failure(SketchpadResult::UNSAVED_CHANGES,
                "the drawing has changes that are not saved; save it, or use discard_changes");
        }
        if ( outResult.isOk() ) {
            sessionRef->cancel();
            outResult = SketchpadPersistence::readDocument(tree.path("drawing"), getDocument());
        }
    }
    else if ( name.equals("demo_save") ) {
        outResult = SketchpadDemoPlayer::check(arguments, library);
        if ( outResult.isOk() ) {
            JsonNode tree = JsonNode::newObject();
            tree.put("title", text(arguments.path("title").asText(stored)));
            tree.put("description", text(arguments.path("description").asText("")));
            tree.put("loop", flag(arguments.path("loop").asBoolean()));
            tree.put("scenes", arguments.path("scenes"));
            outResult = library.save(type, stored, tree, arguments.path("replace").asBoolean());
        }
    }
    else if ( name.equals("scene_delete") || name.equals("demo_delete") ) {
        outResult = library.remove(type, stored);
    }
    else {
        return false;
    }
    return true;
}

bool
SketchpadCommandInterpreter::runDemo(const java::String &name, const JsonNode &arguments, JsonNode &outData,
    SketchpadResult &outResult)
{
    SketchpadDemoPlayer &player = workspaceRef->getPlayer();
    if ( name.equals("demo_start") ) {
        outResult = player.start(arguments.path("name").asText(), workspaceRef->getTime(), "agent");
    }
    else if ( name.equals("demo_pause") ) {
        outResult = player.pause();
    }
    else if ( name.equals("demo_resume") ) {
        outResult = player.resume(workspaceRef->getTime());
    }
    else if ( name.equals("demo_next") ) {
        outResult = player.next();
    }
    else if ( name.equals("demo_previous") ) {
        outResult = player.previous();
    }
    else if ( name.equals("demo_go_to") ) {
        const JsonNode &scene = arguments.path("scene");
        outResult = player.goTo(scene.isIntegralNumber() ? scene.asInt() : player.findScene(scene.asText()));
    }
    else if ( name.equals("demo_set_speed") ) {
        outResult = player.setSpeed(arguments.path("speed").asDouble());
    }
    else if ( name.equals("demo_stop") ) {
        player.stop();
    }
    else if ( !name.equals("demo_status") ) {
        return false;
    }
    if ( outResult.isOk() ) {
        describeDemo(outData);
    }
    return true;
}

SketchpadResult
SketchpadCommandInterpreter::execute(const java::String &name, const JsonNode &arguments, JsonNode &outData)
{
    outData = JsonNode::newObject();
    int index = 0;
    while ( index < getCommandCount() && !name.equals(COMMANDS[index].nameRef) ) {
        index++;
    }
    if ( index == getCommandCount() ) {
        return SketchpadResult::failure(SketchpadResult::NOT_FOUND, java::String("unknown command ") + name);
    }
    const SketchpadCommand::Effect effect = COMMANDS[index].effect;
    const bool isLibrary = effect >= C::STORE || name.startsWith("scene_") || name.startsWith("demo_");
    if ( isLibrary && workspaceRef == nullptr ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "a script can not use the library nor control the demo");
    }
    const bool isEdit = effect == C::EDIT || effect == C::DESTRUCTIVE;
    if ( workspaceRef != nullptr ) {
        if ( isEdit && workspaceRef->getPlayer().isActive() ) {
            return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
                "a demo is running; use demo_stop before changing the drawing");
        }
        sessionRef = &workspaceRef->getVisibleSession();
    }
    // A command does not mix with a movement that the user has in course
    if ( isEdit && sessionRef->getPen().isMoving() && !name.equals("pen_script") ) {
        return SketchpadResult::failure(SketchpadResult::NOT_IN_THIS_MODE,
            "the user is moving something; try again in a moment");
    }
    const int firstNewId = getModel().getIdLimit();
    SketchpadResult result;
    if ( !SketchpadSpaceInterpreter(*sessionRef).run(name, arguments, outData, result) &&
        !runQuery(name, arguments, outData, result) && !runDrawing(name, arguments, outData, result) &&
        !runStructure(name, arguments, outData, result) && !runConstraints(name, arguments, outData, result) &&
        !runView(name, arguments, outData, result) ) {
        if ( !isLibrary || (!runLibrary(name, arguments, outData, result) &&
            !runDemo(name, arguments, outData, result)) ) {
            return SketchpadResult::failure(SketchpadResult::NOT_FOUND, java::String("unknown command ") + name);
        }
    }
    if ( isEdit && result.isOk() ) {
        outData.put("id", integral(result.getId()));
        if ( !name.equals("scene_load") ) {
            JsonNode created = JsonNode::newArray();
            for ( int id = firstNewId; id < getModel().getIdLimit(); id++ ) {
                if ( getModel().get(id) != nullptr ) {
                    created.add(integral(id));
                }
            }
            outData.put("created", created);
        }
        describeReport(outData);
    }
    return result;
}
