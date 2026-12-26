#include <cstdio>

#include "java/util/ArrayList.txx"

#include "model/PolyhedralScene.h"
#include "simulation/CrtSimulation.h"
#include "vsdk/toolkit/environment/camera/Camera.h"
#include "vsdk/toolkit/media/crt/BeamDisplayFile.h"

/** A storage tube waits this long (real seconds) after the camera stops */
static const double STORAGE_QUIET_TIME = 0.15;

CrtSimulation::CrtSimulation()
    : scene(nullptr), camera(nullptr), hiddenLinesShown(false),
      redrawRequested(true), quietTime(0.0), lastAppelMilliseconds(0.0)
{
}

void
CrtSimulation::init(PolyhedralScene *sceneRef, Camera *cameraRef)
{
    scene = sceneRef;
    camera = cameraRef;
    redrawRequested = true;
}

CrtDisplay &
CrtSimulation::getDisplay()
{
    return display;
}

void
CrtSimulation::setHiddenLinesShown(bool value)
{
    hiddenLinesShown = value;
}

void
CrtSimulation::setAppelThreads(int numberOfThreads)
{
    lineBuilder.setNumberOfThreads(numberOfThreads);
}

void
CrtSimulation::requestRedraw()
{
    redrawRequested = true;
}

void
CrtSimulation::requestImmediateRedraw()
{
    redrawRequested = true;
    quietTime = STORAGE_QUIET_TIME;
}

void
CrtSimulation::eraseAll()
{
    redrawRequested = false;
    display.eraseAll();
}

void
CrtSimulation::burnInAndErase()
{
    redrawRequested = false;
    display.burnInAndErase();
}

void
CrtSimulation::toggleDisplayModel()
{
    const bool refresh =
        display.getSettings().getDisplayModel() == DisplayModel::REFRESH;
    display.setDisplayModel(refresh ? DisplayModel::STORAGE : DisplayModel::REFRESH);
    requestImmediateRedraw();
}

void
CrtSimulation::toggleHiddenLines()
{
    hiddenLinesShown = !hiddenLinesShown;
    requestImmediateRedraw();
}

void
CrtSimulation::onTubeResized(int width, int height)
{
    display.setWindowSize(width, height);
    if (camera != nullptr) {
        const CrtFace face = display.getFace();
        camera->updateViewportResize(face.getWidth(), face.getHeight());
    }
    requestImmediateRedraw();
}

void
CrtSimulation::sendPicture()
{
    redrawRequested = false;
    if (scene == nullptr || camera == nullptr) {
        return;
    }
    java::ArrayList<BeamLine> lines;
    lastAppelMilliseconds = lineBuilder.buildLines(*scene, *camera,
        hiddenLinesShown, display.getFace().getAspectRatio(),
        HIDDEN_LINE_DASH_LENGTH, lines);
    display.submit(lines);
}

void
CrtSimulation::update(double realSeconds, bool cameraMoving, CrtFrame &outFrame)
{
    if (cameraMoving) {
        redrawRequested = true;
        quietTime = 0.0;
    }
    else {
        quietTime += CrtDisplay::clampFrameTime(realSeconds);
    }
    if (redrawRequested &&
        (display.getSettings().getDisplayModel() == DisplayModel::REFRESH ||
            quietTime >= STORAGE_QUIET_TIME)) {
        sendPicture();
    }
    display.advance(realSeconds, outFrame);
}

void
CrtSimulation::describe(char *buffer, int size) const
{
    const CrtSettings &settings = display.getSettings();
    const BeamDisplayFile *file = display.getActiveFile();
    const double period = display.getPassPeriod();
    char timing[96];
    if (file == nullptr) {
        snprintf(timing, sizeof(timing), "no display file");
    }
    else if (settings.getDisplayModel() == DisplayModel::STORAGE) {
        snprintf(timing, sizeof(timing), "write %.2f s, %3.0f%% written",
            file->getDuration(), 100.0 * display.getPassProgress());
    }
    else {
        snprintf(timing, sizeof(timing), "pass %.1f ms (%.0f Hz)",
            1000.0 * file->getDuration(), period > 0.0 ? 1.0 / period : 0.0);
    }
    char motion[48];
    if (settings.isSlowMotion()) {
        snprintf(motion, sizeof(motion), " | slow motion 1/%.0f",
            1.0 / settings.getSlowMotionFactor());
    }
    else {
        motion[0] = '\0';
    }
    snprintf(buffer, static_cast<size_t>(size),
        "CRT simulator | %s %s | %ld strokes, %d jumps | %s | Appel %.0f ms"
        " (%d threads)%s",
        DisplayModel::name(settings.getDisplayModel()),
        display.getPhosphor().getName().c_str(),
        file != nullptr ? file->getSegments().size() : 0L,
        file != nullptr ? file->getMoveCount() : 0, timing,
        lastAppelMilliseconds, lineBuilder.getNumberOfThreads(), motion);
}

void
CrtSimulation::printUsage() const
{
    printf(
        "Keys:\n"
        "  ESC          quit\n"
        "  SPACE        erase everything (display file, phosphor, burn-in)\n"
        "  0            burn-in: as if the picture stayed on for days, then erase\n"
        "  1            slow motion on / off (watch the beam trace the display file)\n"
        "  + / -        slow motion factor x2 / x0.5\n"
        "  ENTER        send the picture again\n"
        "  T            refresh vector CRT / storage tube\n"
        "  C            next phosphor (P4, P31, P7, P1, P7-GRAY)\n"
        "  H            hidden lines (dashed) on / off\n"
        "  mouse, arrows, other letters: vitral camera controller\n");
}
