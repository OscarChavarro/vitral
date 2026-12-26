#include <cmath>

#include "java/lang/Math.h"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayChange.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayGenerator.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayOutput.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadButton.h"
#include "vsdk/toolkit/environment/sketchpad/interaction/SketchpadSession.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadBounds3.h"
#include "vsdk/toolkit/environment/sketchpad/threeD/SketchpadDisplayGenerator3.h"

static const double TRACKING_HALF_SIZE = 0.05;
static const double INK_HEIGHT = 0.12;
static const double INTERACTIVE_BUDGET = 50.0;

SketchpadSession::SketchpadSession()
    : pen(&document), visibilityRef(nullptr), showingTracking(false), showingInk(false), displayedRevision(-1)
{
}

void
SketchpadSession::note(const SketchpadResult &result)
{
    message = result.isOk() ? java::String() : result.getMessage();
}

void
SketchpadSession::addInk()
{
    // Not over the lines that separate the four views
    const bool divided =
        document.isThreeDimensional() && document.getViewSet().getLayout() == SketchpadViewSet3::FOUR_VIEWS;
    SketchpadStrokeBuilder builder(&displayFile, document.getDisplayOptions());
    builder.setTags(0, -1, SketchpadStrokeClass::TEXT, 1.0, false);
    builder.addText("INK", 1.0, 0.0, divided ? -0.5 : 0.0, divided ? 0.5 : 0.0, INK_HEIGHT);
    builder.finish();
}

void
SketchpadSession::addTracking()
{
    // A cross with a gap in the middle, where the drawing is seen
    const double x = pen.getScopeX();
    const double y = pen.getScopeY();
    static const double ARMS[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    for ( int i = 0; i < 4; i++ ) {
        displayFile.getStrokes().add(SketchpadStroke(x + 0.4 * TRACKING_HALF_SIZE * ARMS[i][0],
            y + 0.4 * TRACKING_HALF_SIZE * ARMS[i][1], x + TRACKING_HALF_SIZE * ARMS[i][0],
            y + TRACKING_HALF_SIZE * ARMS[i][1], 0, -1, SketchpadStrokeClass::TRACKING, 1.0, true));
    }
}

const SketchpadDisplayFile &
SketchpadSession::getDisplayFile()
{
    if ( displayedRevision != document.getRevision() ) {
        if ( document.isThreeDimensional() ) {
            SketchpadDisplayGenerator3(document.getModel(), document.getViewSet(), document.getDisplayOptions(),
                pen.getMoved(), visibilityRef, displayFile).generate(document.getCurrentPictureId());
        }
        else {
            SketchpadDisplayGenerator::generate(document.getModel(), document.getCurrentPictureId(),
                document.getWindow(), document.getDisplayOptions(), pen.getMoved(), displayFile);
        }
        if ( showingInk &&
             document.getModel().getPicture(document.getCurrentPictureId())->getEntities().isEmpty() ) {
            addInk();
        }
        picker.build(displayFile);
        displayedRevision = document.getRevision();
        if ( showingTracking ) {
            addTracking();
        }
    }
    return displayFile;
}

void
SketchpadSession::setShowingTracking(bool value)
{
    if ( showingTracking != value ) {
        showingTracking = value;
        refreshDisplay();
    }
}

bool
SketchpadSession::present(SketchpadDisplayOutput &output, bool again)
{
    if ( !again && !output.getCapabilities().isShowingMovement() && pen.isMoving() ) {
        return false;
    }
    if ( document.getDisplayOptions().isDashedByDevice() != output.getCapabilities().isDashingLines() ) {
        SketchpadDisplayOptions options = document.getDisplayOptions();
        options.setDashedByDevice(output.getCapabilities().isDashingLines());
        // This is of the device, and not a change that the user has to save
        const bool modified = document.isModified();
        document.setDisplayOptions(options);
        if ( !modified ) {
            document.setSaved();
        }
    }
    if ( !showingInk ) {
        showingInk = true;
        refreshDisplay();
    }
    const SketchpadDisplayFile &file = getDisplayFile();
    if ( again ) {
        presentedFile.clear();
    }
    const SketchpadDisplayChange change(presentedFile, file);
    if ( change.isEmpty() && !again ) {
        return false;
    }
    output.present(file, change);
    presentedFile = file;
    return true;
}

void
SketchpadSession::movePen(double scopeX, double scopeY, double milliseconds)
{
    getDisplayFile();
    document.getSolver().getOptions().setTimeBudgetMilliseconds(milliseconds > 0.0 ? INTERACTIVE_BUDGET : 0.0);
    pen.moveTo(scopeX, scopeY, milliseconds, picker);
    document.getSolver().getOptions().setTimeBudgetMilliseconds(0.0);
    if ( showingTracking ) {
        refreshDisplay();
    }
}

void
SketchpadSession::losePen()
{
    note(pen.lose());
}

SketchpadResult
SketchpadSession::press(int button)
{
    const SketchpadResult result = pen.press(button);
    note(result);
    return result;
}

SketchpadResult
SketchpadSession::pressAt(int button, double scopeX, double scopeY)
{
    movePen(scopeX, scopeY, 0.0);
    return press(button);
}

void
SketchpadSession::cancel()
{
    pen.cancel();
    message = java::String();
}

void
SketchpadSession::moveWindow(double scopeDx, double scopeDy)
{
    if ( document.isThreeDimensional() ) {
        SketchpadViewSet3 viewSet = document.getViewSet();
        const int view = viewSet.findView(pen.getScopeX(), pen.getScopeY());
        double centerX;
        double centerY;
        double half;
        viewSet.getViewport(view, centerX, centerY, half);
        viewSet.move(view, scopeDx / half, scopeDy / half);
        document.setViewSet(viewSet);
        return;
    }
    SketchpadWindow window = document.getWindow();
    window.setCenter(window.toPageX(scopeDx), window.toPageY(scopeDy));
    document.setWindow(window);
}

void
SketchpadSession::zoomWindow(double amount, double scopeX, double scopeY)
{
    if ( document.isThreeDimensional() ) {
        SketchpadViewSet3 viewSet = document.getViewSet();
        const int view = viewSet.findView(scopeX, scopeY);
        double u;
        double v;
        viewSet.toView(view, scopeX, scopeY, u, v);
        viewSet.zoom(view, amount, u, v);
        document.setViewSet(viewSet);
        return;
    }
    SketchpadWindow window = document.getWindow();
    const double pageX = window.toPageX(scopeX);
    const double pageY = window.toPageY(scopeY);
    window.setHalfSize(window.getHalfSize() * std::exp(amount));
    window.setCenter(pageX - scopeX * window.getHalfSize(), pageY - scopeY * window.getHalfSize());
    document.setWindow(window);
}

void
SketchpadSession::showAll()
{
    if ( document.isThreeDimensional() ) {
        SketchpadViewSet3 viewSet = document.getViewSet();
        viewSet.showAll(SketchpadBounds3(document.getModel(), document.getCurrentPictureId()));
        document.setViewSet(viewSet);
        return;
    }
    double minX;
    double minY;
    double maxX;
    double maxY;
    if ( !document.getModel().getBounds(document.getCurrentPictureId(), minX, minY, maxX, maxY) ) {
        document.setWindow(SketchpadWindow());
        return;
    }
    const double extent = java::Math::max(maxX - minX, maxY - minY);
    document.setWindow(SketchpadWindow(0.5 * (minX + maxX), 0.5 * (minY + maxY),
        extent > 0.0 ? 0.55 * extent : SketchpadUnits::DEFAULT_SCOPE_HALF_SIZE));
}

void
SketchpadSession::turnView(double azimuth, double elevation)
{
    if ( !document.isThreeDimensional() ) {
        return;
    }
    SketchpadViewSet3 viewSet = document.getViewSet();
    viewSet.turn(azimuth, elevation);
    document.setViewSet(viewSet);
}

void
SketchpadSession::changeConvergence(double amount)
{
    if ( !document.isThreeDimensional() ) {
        return;
    }
    SketchpadViewSet3 viewSet = document.getViewSet();
    viewSet.converge(amount);
    document.setViewSet(viewSet);
}

void
SketchpadSession::setVisibility(SketchpadVisibility3 *inVisibilityRef)
{
    visibilityRef = inVisibilityRef;
    refreshDisplay();
}

SketchpadResult
SketchpadSession::turnKnob(double sizeFactor, double angle)
{
    const SketchpadResult result = pen.turnKnob(sizeFactor, angle);
    note(result);
    return result;
}

bool
SketchpadSession::idle()
{
    if ( !document.isSolving() || document.getReport().getStatus() != SketchpadSolveReport::UNFINISHED ) {
        return false;
    }
    document.getSolver().getOptions().setTimeBudgetMilliseconds(INTERACTIVE_BUDGET);
    document.solve(pen.getMoved());
    document.getSolver().getOptions().setTimeBudgetMilliseconds(0.0);
    return true;
}
