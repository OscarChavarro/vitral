#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "java/io/File.h"
#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/constraints/SketchpadConstraintCatalog.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/solids/SketchpadSolidCommands.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"

typedef SketchpadAction A;
typedef SketchpadButton B;
using jackson::databind::JsonNode;

static const char RETURN_KEY = 13;
static const char ESCAPE_KEY = 27;
static const char BACKSPACE_KEY = 8;
static const char DELETE_KEY = 127;
static const long MAXIMUM_PROMPT = 60;
/** Scope units that the pointer moves before a click is a drag */
static const double DRAG_DISTANCE = 0.01;
static const double ORBIT_STEP = java::Math::PI / 18.0;
static const double CONVERGENCE_STEP = 0.15;
// Of a new box, with the half size of the top view as unit
static const double BOX_SIZE = 0.5;
static const double ZOOM_STEP = 0.25;
static const double GROW_STEP = 1.1;

static java::String
format(const char *pattern, double value)
{
    char text[64];
    snprintf(text, sizeof(text), pattern, value);
    return text;
}

SketchpadShell::SketchpadShell(SketchpadWorkspace &inWorkspace, const java::String &inPlotFolder)
    : workspace(inWorkspace), plotFolder(inPlotFolder), quitting(false), redrawing(false), armedAction(-1),
      confirmingAction(-1), prompt(NO_PROMPT), pointerDown(false), dragging(false), downX(0.0), downY(0.0)
{
}

bool
SketchpadShell::takeRedraw()
{
    const bool value = redrawing;
    redrawing = false;
    return value;
}

/** A command with a name, as those of the agents: one that would lose something waits for a "y" */
void
SketchpadShell::run(const java::String &command, const JsonNode &arguments)
{
    SketchpadSession &session = workspace.getUserSession();
    JsonNode data;
    const SketchpadResult result =
        SketchpadCommandInterpreter(nullptr, &workspace).execute(command, arguments, data);
    session.setMessage(result.getMessage());
    if ( (result.getCode() == SketchpadResult::ALREADY_EXISTS ||
            result.getCode() == SketchpadResult::UNSAVED_CHANGES) && pendingCommand.length() == 0 ) {
        pendingCommand = command;
        pendingArguments = arguments;
        pendingArguments.put(command.equals("scene_load") ? "discard_changes" : "replace",
            JsonNode::newBoolean(true));
        session.setMessage(command.equals("scene_load") ? "LOSE THE CHANGES OF THIS DRAWING? Y / N" :
            "IT EXISTS. REPLACE IT? Y / N");
    }
}

void
SketchpadShell::openPrompt(Prompt kind, const char *initial)
{
    prompt = kind;
    promptText = initial;
}

void
SketchpadShell::finishPrompt()
{
    const Prompt kind = prompt;
    prompt = NO_PROMPT;
    SketchpadRegisters &registers = workspace.getUserSession().getPen().getRegisters();
    JsonNode arguments = JsonNode::newObject();
    arguments.put("name", JsonNode::newString(promptText));
    if ( promptText.length() == 0 ) {
        return;
    }
    switch ( kind ) {
      case TEXT:
        registers.setText(promptText);
        choose(B::TEXT);
        break;
      case NUMBER: {
        char *endRef = nullptr;
        const double value = strtod(promptText.c_str(), &endRef);
        if ( *endRef != '\0' || !std::isfinite(value) ) {
            workspace.getUserSession().setMessage("that is not a number");
            break;
        }
        registers.setNumber(value);
        choose(B::NUMBER);
        break;
      }
      case SAVE_NAME:
        run("scene_save", arguments);
        break;
      case LOAD_NAME:
        run("scene_load", arguments);
        break;
      case DEMO_NAME:
        run("demo_start", arguments);
        break;
      default:
        plot(promptText);
        break;
    }
}

void
SketchpadShell::plot(const java::String &name)
{
    SketchpadSession &session = workspace.getUserSession();
    if ( !SketchpadSceneLibrary::isValidName(name) ) {
        session.setMessage("a name has letters, digits, - and _");
        return;
    }
    java::File(plotFolder).mkdirs();
    const java::String fileName = plotFolder + "/" + name + ".svg";
    const SketchpadResult result =
        SketchpadPersistence::writeFile(fileName, SketchpadPersistence::toSvg(session.getDisplayFile()));
    session.setMessage(result.isOk() ? java::String("drawn in ") + fileName : result.getMessage());
}

bool
SketchpadShell::confirm(int action)
{
    if ( confirmingAction == action ) {
        confirmingAction = -1;
        return true;
    }
    confirmingAction = action;
    workspace.getUserSession().setMessage(java::String("again to confirm: ") + A::getLabel(action));
    return false;
}

void
SketchpadShell::selectPicture(int step)
{
    SketchpadDocument &document = workspace.getUserSession().getDocument();
    const java::ArrayList<int> ids = document.getModel().getPictureIds();
    const long index = ids.indexOf(document.getCurrentPictureId());
    workspace.getUserSession().cancel();
    document.selectPicture(ids.get((index + step + ids.size()) % ids.size()));
}

void
SketchpadShell::selectMaster()
{
    SketchpadSession &session = workspace.getUserSession();
    SketchpadRegisters &registers = session.getPen().getRegisters();
    const java::ArrayList<int> ids = session.getDocument().getModel().getPictureIds();
    registers.setMasterPictureId(ids.get((ids.indexOf(registers.getMasterPictureId()) + 1) % ids.size()));
}

void
SketchpadShell::selectType(int step)
{
    SketchpadRegisters &registers = workspace.getUserSession().getPen().getRegisters();
    registers.setConstraintType(
        (registers.getConstraintType() + step + SketchpadConstraintType::COUNT) % SketchpadConstraintType::COUNT);
}

void
SketchpadShell::performButton(int button)
{
    armedAction = -1;
    workspace.getUserSession().press(button);
}

void
SketchpadShell::choose(int action)
{
    if ( A::isPointing(action) && !workspace.getPlayer().isActive() ) {
        armedAction = armedAction == action ? -1 : action;
        confirmingAction = -1;
        prompt = NO_PROMPT;
        workspace.getUserSession().setMessage("");
        return;
    }
    perform(action);
}

void
SketchpadShell::perform(int action)
{
    SketchpadSession &session = workspace.getUserSession();
    SketchpadDocument &document = session.getDocument();
    SketchpadDemoPlayer &player = workspace.getPlayer();
    const JsonNode nothing = JsonNode::newObject();
    if ( action < 0 || action >= A::COUNT ) {
        return;
    }
    if ( action != confirmingAction ) {
        confirmingAction = -1;
    }
    pendingCommand = "";
    session.setMessage("");

    switch ( action ) {
      case A::QUIT:
        if ( !document.isModified() || confirm(action) ) {
            quitting = true;
        }
        return;
      case A::REDRAW:
        redrawing = true;
        return;
      case A::DEMO_START:
        if ( player.isActive() ) {
            run("demo_stop", nothing);
        }
        else {
            openPrompt(DEMO_NAME, "historical");
        }
        return;
      case A::DEMO_PAUSE:
        run(player.getState() == SketchpadDemoPlayer::PAUSED ? "demo_resume" : "demo_pause", nothing);
        return;
      case A::DEMO_NEXT:
        run("demo_next", nothing);
        return;
      case A::DEMO_PREVIOUS:
        run("demo_previous", nothing);
        return;
      case A::DEMO_FASTER:
      case A::DEMO_SLOWER:
        player.setSpeed(player.getSpeed() * (action == A::DEMO_FASTER ? 1.5 : 1.0 / 1.5));
        return;
      default:
        break;
    }
    if ( player.isActive() ) {
        // The user wants to do something: the demo waits, or ends
        run(action == A::CANCEL ? "demo_stop" : "demo_pause", nothing);
        return;
    }
    if ( action < A::FIRST_ACTION ) {
        performButton(action);
        return;
    }

    if ( action >= A::NEXT_LAYOUT && action <= A::CHECK_SOLIDS ) {
        performInSpace(action);
        return;
    }
    SketchpadDisplayOptions options = document.getDisplayOptions();
    SketchpadPen &pen = session.getPen();
    switch ( action ) {
      case A::TOGGLE_SOLVE:
        document.setSolving(!document.isSolving());
        break;
      case A::TOGGLE_CONSTRAINTS:
        options.setShowingConstraints(!options.isShowingConstraints());
        document.setDisplayOptions(options);
        break;
      case A::TOGGLE_CONSTRUCTION:
        options.setShowingConstruction(!options.isShowingConstruction());
        document.setDisplayOptions(options);
        break;
      case A::TOGGLE_FRAMES:
        options.setExpandingInstances(!options.isExpandingInstances());
        document.setDisplayOptions(options);
        break;
      case A::NEXT_TYPE:
      case A::PREVIOUS_TYPE:
        selectType(action == A::NEXT_TYPE ? 1 : -1);
        break;
      case A::NEXT_PICTURE:
      case A::PREVIOUS_PICTURE:
        selectPicture(action == A::NEXT_PICTURE ? 1 : -1);
        break;
      case A::NEW_PICTURE:
      case A::NEW_PICTURE_3D: {
        session.cancel();
        // The first number that is not the name of other
        int number = 1;
        while ( document.getModel().findPicture(java::String::valueOf(number)) != 0 ) {
            number++;
        }
        const SketchpadResult result =
            document.createPicture(java::String::valueOf(number), action == A::NEW_PICTURE_3D);
        session.setMessage(result.getMessage());
        if ( result.isOk() ) {
            document.selectPicture(result.getId());
        }
        break;
      }
      case A::NEXT_MASTER:
        selectMaster();
        break;
      case A::DEFINE_1:
      case A::DEFINE_2:
      case A::DEFINE_3:
      case A::DEFINE_4:
        pen.getRegisters().setDefinition(action - A::DEFINE_1, pen.getRegisters().getMasterPictureId());
        break;
      case A::ENTER_TEXT:
        openPrompt(TEXT, "");
        break;
      case A::ENTER_NUMBER:
        openPrompt(NUMBER, "");
        break;
      case A::NEXT_MODE:
        document.setMode(static_cast<SketchpadMode::Value>((document.getMode() + 1) % (SketchpadMode::VITRAL + 1)));
        break;
      case A::SHOW_ALL:
        session.showAll();
        break;
      case A::ZOOM_IN:
      case A::ZOOM_OUT:
        session.zoomWindow(action == A::ZOOM_IN ? -ZOOM_STEP : ZOOM_STEP, pen.getScopeX(), pen.getScopeY());
        break;
      case A::TURN_LEFT:
      case A::TURN_RIGHT:
        // Clockwise, as all the angles
        session.turnKnob(1.0, (action == A::TURN_LEFT ? -15.0 : 15.0) * java::Math::PI / 180.0);
        break;
      case A::GROW:
      case A::SHRINK:
        session.turnKnob(action == A::GROW ? GROW_STEP : 1.0 / GROW_STEP, 0.0);
        break;
      case A::UNDO:
      case A::REDO:
        run(action == A::UNDO ? "undo" : "redo", nothing);
        break;
      case A::SAVE:
        openPrompt(SAVE_NAME, "");
        break;
      case A::LOAD:
        openPrompt(LOAD_NAME, "");
        break;
      case A::PLOT:
        openPrompt(PLOT_NAME, "");
        break;
      case A::DELETE_CONSTRAINTS:
        if ( confirm(action) ) {
            session.setMessage(document.deleteAllConstraints().getMessage());
        }
        break;
      case A::DELETE_POINTS:
        if ( confirm(action) ) {
            session.setMessage(document.deleteLoosePoints().getMessage());
        }
        break;
      case A::DELETE_PICTURE:
        if ( confirm(action) ) {
            session.cancel();
            session.setMessage(document.deletePicture(document.getCurrentPictureId()).getMessage());
        }
        break;
      default:
        // CANCEL: first the action that waits, then the movement
        if ( armedAction >= 0 && !session.getPen().isMoving() ) {
            armedAction = -1;
        }
        else {
            session.cancel();
        }
        break;
    }
}

void
SketchpadShell::pressKey(char key)
{
    if ( pendingCommand.length() > 0 ) {
        const java::String command = pendingCommand;
        if ( key == 'y' || key == 'Y' ) {
            run(command, pendingArguments);
        }
        else {
            workspace.getUserSession().setMessage("");
        }
        pendingCommand = "";
        return;
    }
    if ( prompt != NO_PROMPT ) {
        if ( key == RETURN_KEY ) {
            finishPrompt();
        }
        else if ( key == ESCAPE_KEY ) {
            prompt = NO_PROMPT;
        }
        else if ( key == BACKSPACE_KEY || key == DELETE_KEY ) {
            promptText = promptText.substring(0, java::Math::max(0, promptText.length() - 1));
        }
        else if ( key >= ' ' && key <= '~' && promptText.length() < MAXIMUM_PROMPT ) {
            promptText = promptText + key;
        }
        return;
    }
    // Some terminals send DELETE for the key of backspace; `Q` is the same as escape
    perform(key == DELETE_KEY ? static_cast<int>(A::CANCEL) : key == 'Q' ? static_cast<int>(A::QUIT) :
        A::findKey(key));
}

void
SketchpadShell::movePointer(double x, double y)
{
    if ( workspace.getPlayer().isActive() ) {
        return;
    }
    SketchpadSession &session = workspace.getUserSession();
    if ( pointerDown && !dragging && armedAction < 0 && !session.getPen().isMoving() &&
        java::Math::abs(x - downX) + java::Math::abs(y - downY) > DRAG_DISTANCE ) {
        // From where the button went down, that is what the user pointed at
        session.movePen(downX, downY, workspace.getTime());
        dragging = session.getPen().getPick().getEntityId() != 0 && session.press(B::MOVE).isOk();
        pointerDown = dragging;
    }
    session.movePen(x, y, workspace.getTime());
}

void
SketchpadShell::losePointer()
{
    if ( !workspace.getPlayer().isActive() && !workspace.getUserSession().getPen().isMoving() ) {
        workspace.getUserSession().losePen();
    }
}

void
SketchpadShell::pressPointer(double x, double y)
{
    if ( workspace.getPlayer().isActive() ) {
        perform(A::DEMO_PAUSE);
        return;
    }
    movePointer(x, y);
    pointerDown = true;
    dragging = false;
    downX = x;
    downY = y;
}

void
SketchpadShell::releasePointer(double x, double y)
{
    if ( !pointerDown || workspace.getPlayer().isActive() ) {
        pointerDown = false;
        return;
    }
    SketchpadSession &session = workspace.getUserSession();
    movePointer(x, y);
    pointerDown = false;
    if ( dragging || session.getPen().isMoving() ) {
        session.press(B::STOP);
    }
    else if ( armedAction >= 0 ) {
        // It stays: the next click does it again
        session.setMessage("");
        session.press(armedAction);
    }
    dragging = false;
}

void
SketchpadShell::pressSecondPointer(double x, double y)
{
    movePointer(x, y);
    perform(B::STOP);
}

void
SketchpadShell::performInSpace(int action)
{
    SketchpadSession &session = workspace.getUserSession();
    SketchpadDocument &document = session.getDocument();
    SketchpadPen &pen = session.getPen();
    if ( !document.isThreeDimensional() ) {
        session.setMessage("only in pictures in space");
        return;
    }
    SketchpadViewSet3 views = document.getViewSet();
    // The view where the pen is
    const int kind = views.getLayout() == SketchpadViewSet3::FOUR_VIEWS ?
        static_cast<int>(views.findView(pen.getScopeX(), pen.getScopeY())) : views.getLayout();
    switch ( action ) {
      case A::NEXT_LAYOUT:
        // From the four views to that of the pen, and back
        views.setLayout(views.getLayout() == SketchpadViewSet3::FOUR_VIEWS ? kind :
            static_cast<int>(SketchpadViewSet3::FOUR_VIEWS));
        document.setViewSet(views);
        break;
      case A::NEXT_PRESENTATION:
        views.setPresentation(kind, static_cast<SketchpadPresentation3::Value>(
            (views.getPresentation(kind) + 1) % SketchpadPresentation3::COUNT));
        document.setViewSet(views);
        break;
      case A::ORBIT_LEFT:
      case A::ORBIT_RIGHT:
        session.turnView(action == A::ORBIT_LEFT ? -ORBIT_STEP : ORBIT_STEP, 0.0);
        break;
      case A::ORBIT_UP:
      case A::ORBIT_DOWN:
        session.turnView(0.0, action == A::ORBIT_UP ? ORBIT_STEP : -ORBIT_STEP);
        break;
      case A::CONVERGE_MORE:
      case A::CONVERGE_LESS:
        session.changeConvergence(action == A::CONVERGE_MORE ? CONVERGENCE_STEP : -CONVERGENCE_STEP);
        break;
      case A::NEXT_CANDIDATE: {
        const SketchpadPick &pick = pen.getPick();
        if ( pick.getCandidates().size() > 1 ) {
            const long index = pick.getCandidates().indexOf(pick.getEntityId());
            session.setMessage(pen.choose(static_cast<int>((index + 1) % pick.getCandidates().size())).getMessage());
        }
        else {
            session.setMessage("nothing else there");
        }
        break;
      }
      case A::TOGGLE_ALONG_RAY:
        pen.setAlongRay(!pen.isAlongRay());
        break;
      default:
        makeSolid(action, views, kind);
        break;
    }
}

// With the designated points or faces, or for a box where the pen is
void
SketchpadShell::makeSolid(int action, const SketchpadViewSet3 &views, int kind)
{
    SketchpadSession &session = workspace.getUserSession();
    SketchpadDocument &document = session.getDocument();
    const SketchpadModel &model = document.getModel();
    SketchpadSolidCheck check;
    if ( action == A::NEW_BOX ) {
        double u;
        double v;
        views.toView(kind, session.getPen().getScopeX(), session.getPen().getScopeY(), u, v);
        const double size = BOX_SIZE * views.getView(SketchpadView3::TOP).getHalfSize();
        session.setMessage(SketchpadSolidCommands::createBox(document, views.placeOnWorkPlane(kind, u, v), size, size,
            size).getMessage());
        return;
    }
    if ( action == A::CHECK_SOLIDS ) {
        java::ArrayList<SketchpadSolidCheck> checks;
        SketchpadResult result = SketchpadSolidCommands::check(document, 0, false, checks);
        for ( long i = 0; i < checks.size() && result.isOk(); i++ ) {
            result = checks.get(i).toResult();
        }
        session.setMessage(!result.isOk() ? result.getMessage() :
            java::String::valueOf(static_cast<int>(checks.size())) + " solids are right");
        return;
    }
    const SketchpadEntityKind::Value wanted =
        action == A::NEW_FACE ? SketchpadEntityKind::POINT3 : SketchpadEntityKind::FACE3;
    const java::ArrayList<int> all = model.getEntities(document.getCurrentPictureId(), wanted);
    java::ArrayList<int> chosen;
    java::ArrayList<int> loose;
    for ( long i = 0; i < all.size(); i++ ) {
        if ( model.get(all.get(i))->isDesignated() ) {
            chosen.add(all.get(i));
        }
        if ( model.get(all.get(i))->getDependents().isEmpty() ) {
            loose.add(all.get(i));
        }
    }
    // The faces that are of no solid yet, if none is designated
    const SketchpadResult result = action == A::NEW_FACE ?
        SketchpadSolidCommands::createFace(document, chosen, check) :
        SketchpadSolidCommands::createSolid(document, chosen.isEmpty() ? loose : chosen, true, check);
    session.setMessage(result.getMessage());
    if ( result.isOk() ) {
        document.clearDesignations();
    }
}

void
SketchpadShell::orbit(double azimuth, double elevation)
{
    if ( !workspace.getPlayer().isActive() ) {
        workspace.getUserSession().turnView(azimuth, elevation);
    }
}

void
SketchpadShell::turnKnob(int knobAction, double amount)
{
    if ( workspace.getPlayer().isActive() ) {
        return;
    }
    SketchpadSession &session = workspace.getUserSession();
    switch ( knobAction ) {
      case A::KNOB_X:
        session.moveWindow(amount, 0.0);
        break;
      case A::KNOB_Y:
        session.moveWindow(0.0, amount);
        break;
      case A::KNOB_SCALE:
        session.zoomWindow(amount, session.getPen().getScopeX(), session.getPen().getScopeY());
        break;
      case A::KNOB_TURN:
        session.turnKnob(1.0, amount);
        break;
      default:
        break;
    }
}

void
SketchpadShell::update(double milliseconds)
{
    workspace.setTime(milliseconds);
    workspace.updateVisibility();
    if ( !workspace.getPlayer().isActive() ) {
        workspace.getUserSession().idle();
    }
}

bool
SketchpadShell::isBusy()
{
    if ( workspace.getVisibility().isBusy() ) {
        return true;
    }
    if ( workspace.getPlayer().isActive() ) {
        return workspace.getPlayer().getState() == SketchpadDemoPlayer::PLAYING;
    }
    const SketchpadDocument &document = workspace.getUserSession().getDocument();
    return document.isSolving() && document.getReport().getStatus() == SketchpadSolveReport::UNFINISHED;
}

bool
SketchpadShell::isLit(int action)
{
    const SketchpadDocument &document = workspace.getVisibleSession().getDocument();
    const SketchpadDisplayOptions &options = document.getDisplayOptions();
    switch ( action ) {
      case A::TOGGLE_SOLVE:
        return document.isSolving();
      case A::TOGGLE_CONSTRAINTS:
        return options.isShowingConstraints();
      case A::TOGGLE_CONSTRUCTION:
        return options.isShowingConstruction();
      case A::TOGGLE_FRAMES:
        return !options.isExpandingInstances();
      case A::TOGGLE_ALONG_RAY:
        return document.isThreeDimensional() && workspace.getUserSession().getPen().isAlongRay();
      case A::DEMO_START:
        return workspace.getPlayer().isActive();
      case A::DEMO_PAUSE:
        return workspace.getPlayer().getState() == SketchpadDemoPlayer::PAUSED;
      case B::HOLD:
        return workspace.getUserSession().getPen().isHolding();
      default:
        return action >= 0 && action == armedAction;
    }
}

java::String
SketchpadShell::getValue(int action)
{
    SketchpadSession &session = workspace.getVisibleSession();
    const SketchpadDocument &document = session.getDocument();
    const SketchpadRegisters &registers = session.getPen().getRegisters();
    switch ( action ) {
      case A::NEXT_PICTURE:
        return java::String::valueOf(document.getCurrentPictureId());
      case A::NEXT_MASTER:
        return java::String::valueOf(registers.getMasterPictureId());
      case A::DEFINE_1:
      case A::DEFINE_2:
      case A::DEFINE_3:
      case A::DEFINE_4:
        return java::String::valueOf(registers.getDefinition(action - A::DEFINE_1));
      case A::NEXT_TYPE: {
        const SketchpadConstraintDescriptor &descriptor =
            SketchpadConstraintCatalog::get(registers.getConstraintType());
        const char glyph[3] = {descriptor.glyph, ' ', '\0'};
        return java::String(glyph) + descriptor.nameRef;
      }
      case A::NEXT_MODE:
        return SketchpadMode::getName(document.getMode());
      case A::NEXT_LAYOUT:
        return document.isThreeDimensional() ?
            java::String(SketchpadViewSet3::getLayoutName(document.getViewSet().getLayout())) : java::String("");
      case A::ENTER_TEXT:
        return registers.getText();
      case A::ENTER_NUMBER:
        return format("%g", registers.getNumber());
      default:
        return "";
    }
}

void
SketchpadShell::describeDrawing(java::ArrayList<java::String> &outLines)
{
    SketchpadSession &session = workspace.getVisibleSession();
    const SketchpadDocument &document = session.getDocument();
    const SketchpadModel &model = document.getModel();
    const SketchpadPen &pen = session.getPen();
    const SketchpadPicture &picture = *model.getPicture(document.getCurrentPictureId());
    outLines.add(java::String("PICTURE ") + java::String::valueOf(picture.getId()) +
        (picture.getName().equals(java::String::valueOf(picture.getId())) ? java::String("") :
            java::String(" ") + picture.getName()) + (document.isModified() ? " *" : ""));

    const int id = pen.isMoving() ? pen.getMovingId() : pen.isTracking() ? pen.getPick().getEntityId() : 0;
    const SketchpadEntity *entityRef = id == 0 ? nullptr : model.get(id);
    java::String doing = entityRef == nullptr ? java::String("-") :
        java::String(pen.isMoving() ? "MOVING " : "POINTING AT ") +
            SketchpadEntityKind::getName(entityRef->getKind()) + " " + java::String::valueOf(id);
    if ( pen.getPendingVariables() > 0 ) {
        doing = doing + ", " + java::String::valueOf(pen.getPendingVariables()) + " TO PLACE";
    }
    outLines.add(doing);

    const SketchpadSolveReport &report = document.getReport();
    if ( !document.isSolving() ) {
        outLines.add("NOT SOLVING");
    }
    else if ( report.getMethod() == SketchpadSolveReport::NOTHING_TO_DO ) {
        outLines.add("NOTHING TO SOLVE");
    }
    else {
        outLines.add(java::String(report.getMethodName()) + " " + report.getStatusName());
        outLines.add(java::String("ERROR ") + format("%.1e", report.getMaximumResidual()) + format("  %.1f MS",
            report.getMilliseconds()));
    }
    if ( document.isThreeDimensional() ) {
        const SketchpadViewSet3 &views = document.getViewSet();
        const int kind = views.getLayout() == SketchpadViewSet3::FOUR_VIEWS ?
            static_cast<int>(views.findView(pen.getScopeX(), pen.getScopeY())) : views.getLayout();
        java::String line = java::String("LINES: ") + SketchpadPresentation3::getName(views.getPresentation(kind));
        if ( views.getPresentation(kind) != SketchpadPresentation3::WIREFRAME ) {
            line = line + format(" %.1f MS", workspace.getVisibility().getMilliseconds(kind));
        }
        outLines.add(line);
    }
    outLines.add(java::String::valueOf(static_cast<int>(session.getDisplayFile().getStrokes().size())) +
        " STROKES");
}

java::ArrayList<java::String>
SketchpadShell::getStatus()
{
    static const char *const PROMPTS[] = {"", "TEXT: ", "NUMBER: ", "SAVE AS: ", "LOAD: ", "PLOT TO: ", "DEMO: "};
    java::ArrayList<java::String> lines;
    const SketchpadDemoPlayer &player = workspace.getPlayer();
    if ( prompt != NO_PROMPT ) {
        lines.add(java::String(PROMPTS[prompt]) + promptText + "_");
    }
    else if ( workspace.getUserSession().getMessage().length() > 0 ) {
        lines.add(workspace.getUserSession().getMessage());
    }
    else {
        lines.add(armedAction < 0 ? java::String("") : java::String("CLICK TO ") + A::getLabel(armedAction));
    }
    if ( player.isActive() ) {
        lines.add(java::String("DEMO ") + player.getName() + " (" + player.getStartedBy() + ") " +
            (player.getState() == SketchpadDemoPlayer::PAUSED ? "PAUSED" : "PLAYING"));
        lines.add(java::String("SCENE ") + java::String::valueOf(static_cast<int>(player.getSceneIndex() + 1)) +
            "/" + java::String::valueOf(static_cast<int>(player.getSceneCount())) + " " + player.getSceneName());
        lines.add(player.getCaption());
    }
    describeDrawing(lines);
    if ( deviceStatus.length() > 0 ) {
        lines.add(deviceStatus);
    }
    if ( serverStatus.length() > 0 ) {
        lines.add(serverStatus);
    }
    return lines;
}
