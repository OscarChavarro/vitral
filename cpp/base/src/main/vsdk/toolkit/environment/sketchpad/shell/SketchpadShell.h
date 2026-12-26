#ifndef __SKETCHPAD_SHELL__
#define __SKETCHPAD_SHELL__

#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "jackson/databind/JsonNode.h"

#include "vsdk/toolkit/environment/sketchpad/automation/SketchpadWorkspace.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadAction.h"

class SketchpadViewSet3;

/**
The part of the application that does not know where it is shown: the keys,
the panel, the mouse and the text of the status. A shell for a device gives it
the input and shows its display file and its status.

Escape ends the program: when the drawing has changes, the second time. While
a text is written it only leaves the text. While a demo plays, an input of the
user pauses it, and backspace stops it.
*/
class SketchpadShell {
  private:
    enum Prompt { NO_PROMPT = 0, TEXT, NUMBER, SAVE_NAME, LOAD_NAME, PLOT_NAME, DEMO_NAME };

    SketchpadWorkspace &workspace;
    java::String plotFolder;
    java::String serverStatus;
    java::String deviceStatus;
    bool quitting;
    bool redrawing;
    // An action of the panel that waits for a click on the scope, or -1
    int armedAction;
    // An action that has to be repeated to be done, or -1
    int confirmingAction;

    Prompt prompt;
    java::String promptText;
    // A command that failed because it destroys something, until it is confirmed
    java::String pendingCommand;
    jackson::databind::JsonNode pendingArguments;

    // Of the button of the mouse that is down
    bool pointerDown;
    bool dragging;
    double downX;
    double downY;

    SketchpadShell(const SketchpadShell &);
    SketchpadShell &operator=(const SketchpadShell &);

    void run(const java::String &command, const jackson::databind::JsonNode &arguments);
    void finishPrompt();
    void openPrompt(Prompt kind, const char *initial);
    bool confirm(int action);
    void selectPicture(int step);
    void selectMaster();
    void selectType(int step);
    void performButton(int button);
    void performInSpace(int action);
    void makeSolid(int action, const SketchpadViewSet3 &views, int kind);
    void plot(const java::String &name);
    void describeDrawing(java::ArrayList<java::String> &outLines);

  public:
    /**
    @param inWorkspace must live longer than this object
    @param inPlotFolder where the drawings of PLOT are written
    */
    SketchpadShell(SketchpadWorkspace &inWorkspace, const java::String &inPlotFolder);

    SketchpadWorkspace &getWorkspace() { return workspace; }
    bool isQuitting() const { return quitting; }
    void quit() { quitting = true; }
    /** @return true once after the user asked to draw the page again */
    bool takeRedraw();
    int getArmedAction() const { return armedAction; }
    /** Lines of the device for the status, as its refresh rate */
    void setDeviceStatus(const java::String &value) { deviceStatus = value; }
    void setServerStatus(const java::String &value) { serverStatus = value; }

    // Input. The coordinates are of the scope, -1..1
    void movePointer(double x, double y);
    /** The pointer went out of the scope */
    void losePointer();
    /**
    A click ends a movement, or does the armed action; a drag moves what is
    under the pointer.
    */
    void pressPointer(double x, double y);
    void releasePointer(double x, double y);
    /** The other button of the mouse: STOP */
    void pressSecondPointer(double x, double y);
    void turnKnob(int knobAction, double amount);
    /** The perspective of a picture in space goes around it (radians) */
    void orbit(double azimuth, double elevation);
    /** A character from the keyboard: 13 is return, 8 and 127 delete a letter */
    void pressKey(char key);
    /** A place of the panel: the actions with a place wait for a click */
    void choose(int action);
    void perform(int action);
    /** With the time of a clock in milliseconds; also continues the solutions */
    void update(double milliseconds);
    /** @return true if `update` must be called soon, without waiting for input */
    bool isBusy();

    /** @return true for the switches that are on, and the armed action */
    bool isLit(int action);
    /** @return the value that the panel shows next to the label, or empty */
    java::String getValue(int action);
    /** @return short lines: the first is what the user must read now */
    java::ArrayList<java::String> getStatus();
};

#endif
