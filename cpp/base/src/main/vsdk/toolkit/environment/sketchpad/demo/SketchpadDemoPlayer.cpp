#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadCommandInterpreter.h"
#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadPenStep.h"
#include "vsdk/toolkit/environment/sketchpad/demo/SketchpadDemoPlayer.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadPersistence.h"
#include "vsdk/toolkit/environment/sketchpad/persistence/SketchpadSceneLibrary.h"

using jackson::databind::JsonNode;

// Pieces of a movement of the pen
static const double PEN_STEP = 40.0;

SketchpadDemoPlayer::SketchpadDemoPlayer(const SketchpadSceneLibrary &inLibrary)
    : library(inLibrary), session(nullptr), visibilityRef(nullptr), state(STOPPED), speed(1.0), lastTime(0.0),
      looping(false), sceneIndex(0),
      position(0.0), stepIndex(0), nextPiece(0), stepStart(0.0), fromX(0.0),
      fromY(0.0), scriptDuration(0.0)
{
}

SketchpadDemoPlayer::~SketchpadDemoPlayer()
{
    delete session;
}

SketchpadResult
SketchpadDemoPlayer::check(const JsonNode &demo, const SketchpadSceneLibrary &library)
{
    const JsonNode &scenes = demo.path("scenes");
    if ( !scenes.isArray() || scenes.size() == 0 ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "a demo needs at least a scene");
    }
    for ( long i = 0; i < scenes.size(); i++ ) {
        const java::String scene = scenes.path(i).path("scene").asText();
        if ( !library.exists(SketchpadSceneLibrary::SCENE, scene) ) {
            return SketchpadResult::failure(SketchpadResult::NOT_FOUND, java::String("there is no scene ") + scene);
        }
        const double seconds = scenes.path(i).path("seconds").asDouble(DEFAULT_SCENE_SECONDS);
        if ( !(seconds >= 0.0 && seconds <= 86400.0) ) {
            return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT,
                java::String("the time of a scene is wrong: ") + scene);
        }
    }
    return SketchpadResult::success();
}

SketchpadResult
SketchpadDemoPlayer::start(const java::String &demoName, double milliseconds, const java::String &inStartedBy)
{
    JsonNode demo;
    SketchpadResult result = library.load(SketchpadSceneLibrary::DEMO, demoName, demo);
    if ( result.isOk() ) {
        result = check(demo, library);
    }
    // All the scenes are read before the first one is shown
    java::ArrayList<JsonNode> loaded;
    const JsonNode &list = demo.path("scenes");
    for ( long i = 0; result.isOk() && i < list.size(); i++ ) {
        JsonNode scene;
        result = library.load(SketchpadSceneLibrary::SCENE, list.path(i).path("scene").asText(), scene);
        if ( result.isOk() ) {
            SketchpadDocument trial;
            result = SketchpadPersistence::readDocument(scene.path("drawing"), trial);
            if ( result.isOk() && scene.path("start").isObject() ) {
                result = SketchpadPersistence::readDocument(scene.path("start"), trial);
            }
        }
        loaded.add(scene);
    }
    if ( !result.isOk() ) {
        return result;
    }
    stop();
    name = demoName;
    title = demo.path("title").asText(demoName);
    startedBy = inStartedBy;
    entries = list;
    scenes = loaded;
    looping = demo.path("loop").asBoolean();
    speed = 1.0;
    lastTime = milliseconds;
    session = new SketchpadSession();
    session->setVisibility(visibilityRef);
    state = PLAYING;
    showScene(0);
    return SketchpadResult::success();
}

void
SketchpadDemoPlayer::stop()
{
    delete session;
    session = nullptr;
    state = STOPPED;
    scenes.clear();
    entries = JsonNode();
    sceneIndex = 0;
    position = 0.0;
    stepIndex = 0;
    caption = java::String();
}

static SketchpadResult
notRunning()
{
    return SketchpadResult::failure(SketchpadResult::NOT_FOUND, "no demo is running");
}

SketchpadResult
SketchpadDemoPlayer::pause()
{
    if ( state == STOPPED ) {
        return notRunning();
    }
    state = PAUSED;
    return SketchpadResult::success();
}

SketchpadResult
SketchpadDemoPlayer::resume(double milliseconds)
{
    if ( state == STOPPED ) {
        return notRunning();
    }
    state = PLAYING;
    lastTime = milliseconds;
    return SketchpadResult::success();
}

SketchpadResult
SketchpadDemoPlayer::goTo(long index)
{
    if ( state == STOPPED ) {
        return notRunning();
    }
    if ( index < 0 || index >= scenes.size() ) {
        return SketchpadResult::failure(SketchpadResult::NOT_FOUND,
            java::String::format("the demo has scenes 0 to %ld", scenes.size() - 1));
    }
    showScene(index);
    return SketchpadResult::success();
}

SketchpadResult
SketchpadDemoPlayer::setSpeed(double value)
{
    if ( state == STOPPED ) {
        return notRunning();
    }
    if ( !(value >= MINIMUM_SPEED && value <= MAXIMUM_SPEED) ) {
        return SketchpadResult::failure(SketchpadResult::INVALID_ARGUMENT, "the speed must be from 0.05 to 50");
    }
    speed = value;
    return SketchpadResult::success();
}

java::String
SketchpadDemoPlayer::getSceneName() const
{
    return entries.path(sceneIndex).path("scene").asText();
}

long
SketchpadDemoPlayer::findScene(const java::String &sceneName) const
{
    for ( long i = 0; i < entries.size(); i++ ) {
        if ( entries.path(i).path("scene").asText().equals(sceneName) ) {
            return i;
        }
    }
    return -1;
}

const JsonNode &
SketchpadDemoPlayer::getScript() const
{
    if ( sceneIndex >= scenes.size() || !entries.path(sceneIndex).path("script").asBoolean(true) ) {
        return JsonNode::missingNode();
    }
    return scenes.get(sceneIndex).path("script");
}

double
SketchpadDemoPlayer::getStepDuration(long index) const
{
    const double duration = getScript().path(index).path("ms").asDouble(DEFAULT_STEP_MILLISECONDS);
    return duration >= 0.0 && duration <= 3600000.0 ? duration : DEFAULT_STEP_MILLISECONDS;
}

double
SketchpadDemoPlayer::getSceneDuration() const
{
    return scriptDuration + 1000.0 * entries.path(sceneIndex).path("seconds").asDouble(DEFAULT_SCENE_SECONDS);
}

void
SketchpadDemoPlayer::showScene(long index)
{
    sceneIndex = index;
    position = 0.0;
    stepIndex = 0;
    problem = java::String();
    const JsonNode &scene = scenes.get(index);
    caption = scene.path("title").asText(getSceneName());
    session->cancel();
    const bool playing = getScript().size() > 0 && scene.path("start").isObject();
    SketchpadPersistence::readDocument(scene.path(playing ? "start" : "drawing"), session->getDocument());
    scriptDuration = 0.0;
    for ( long i = 0; i < getScript().size(); i++ ) {
        scriptDuration += getStepDuration(i);
    }
    // A step is done at its end: its duration is the way to it
    stepStart = 0.0;
    nextPiece = 0;
    session->setShowingTracking(getScript().size() > 0);
}

int
SketchpadDemoPlayer::countPieces(long index) const
{
    const JsonNode &step = getScript().path(index);
    return SketchpadPenStep::hasPlace(step) ?
        java::Math::max(1, static_cast<int>(getStepDuration(index) / PEN_STEP)) : 1;
}

double
SketchpadDemoPlayer::getNextTime() const
{
    return stepStart + getStepDuration(stepIndex) * (nextPiece + 1) / countPieces(stepIndex);
}

// A piece of the way of the pen and, with the last one, the action
void
SketchpadDemoPlayer::runPiece()
{
    const JsonNode &step = getScript().path(stepIndex);
    if ( nextPiece == 0 ) {
        fromX = session->getPen().getScopeX();
        fromY = session->getPen().getScopeY();
        if ( step.path("caption").isString() ) {
            caption = step.path("caption").asText();
        }
    }
    const int pieces = countPieces(stepIndex);
    nextPiece++;
    SketchpadResult result = SketchpadResult::success();
    double x = 0.0;
    double y = 0.0;
    if ( SketchpadPenStep::hasPlace(step) ) {
        result = SketchpadPenStep::findPlace(step, *session, x, y);
    }
    if ( result.isOk() && SketchpadPenStep::hasPlace(step) ) {
        const double t = static_cast<double>(nextPiece) / pieces;
        session->movePen(nextPiece == pieces ? x : fromX + t * (x - fromX),
            nextPiece == pieces ? y : fromY + t * (y - fromY), 0.0);
    }
    if ( nextPiece < pieces ) {
        return;
    }
    const long index = stepIndex;
    stepStart += getStepDuration(stepIndex);
    stepIndex++;
    nextPiece = 0;
    if ( result.isOk() ) {
        result = SketchpadPenStep::press(step, *session);
    }
    if ( result.isOk() && step.path("command").isString() ) {
        SketchpadCommandInterpreter interpreter(session, nullptr);
        JsonNode data;
        result = interpreter.execute(step.path("command").asText(), step.path("arguments"), data);
    }
    if ( !result.isOk() && problem.length() == 0 ) {
        problem = java::String::format("step %ld: %s", index, result.getMessage().c_str());
    }
}

void
SketchpadDemoPlayer::update(double milliseconds)
{
    const double elapsed = java::Math::max(0.0, milliseconds - lastTime) * speed;
    lastTime = milliseconds;
    if ( state != PLAYING ) {
        return;
    }
    double left = elapsed;
    while ( left > 0.0 && state == PLAYING ) {
        const bool stepsLeft = stepIndex < getScript().size();
        const double target = stepsLeft ? getNextTime() : getSceneDuration();
        if ( position + left < target ) {
            position += left;
            return;
        }
        left -= java::Math::max(0.0, target - position);
        position = target;
        if ( stepsLeft ) {
            runPiece();
            continue;
        }
        if ( sceneIndex + 1 < scenes.size() ) {
            showScene(sceneIndex + 1);
        }
        else if ( looping && getSceneDuration() > 0.0 ) {
            showScene(0);
        }
        else {
            stop();
        }
    }
}
