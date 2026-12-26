#include <cmath>

#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"

#include "vsdk/toolkit/environment/sketchpad/display/SketchpadStrokeRaster.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadPanel.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/media/image/RGBImageUncompressed.h"

typedef SketchpadAction A;
typedef SketchpadStrokeRaster R;

static const int MINIMUM_MARGIN = 100;
static const int BACKGROUND[3] = {38, 41, 44};
static const int BUTTON_COLOR[3] = {62, 67, 72};
static const int LIT_COLOR[3] = {196, 124, 32};
static const int INK[3] = {226, 226, 214};
static const int WEAK_INK[3] = {150, 156, 160};
static const int ALERT_INK[3] = {255, 196, 96};
// Rows of two buttons, by blocks; -1 begins a block
static const int LEFT_ROWS[] = {
    SketchpadButton::DRAW, SketchpadButton::CIRCLE_CENTER, SketchpadButton::MOVE, SketchpadButton::STOP,
    SketchpadButton::DELETE_ENTITY, SketchpadButton::GARBAGE, -1,
    SketchpadButton::CONSTRAINT, SketchpadButton::HORV, SketchpadButton::FIX, SketchpadButton::UNFIX,
    SketchpadButton::SNAPSHOT, SketchpadButton::TRANSPARENT, -1,
    SketchpadButton::INSTANCE, SketchpadButton::CHANGE_INSTANCE, SketchpadButton::DISMEMBER, SketchpadButton::TIE,
    SketchpadButton::COPY_1, SketchpadButton::COPY_2, SketchpadButton::COPY_3, SketchpadButton::COPY_4,
    SketchpadButton::DESIGNATE, SketchpadButton::HOLD, -1,
    SketchpadButton::TEXT, SketchpadButton::NUMBER, A::ENTER_TEXT, A::ENTER_NUMBER, -1,
    A::SAVE, A::LOAD, A::PLOT, A::QUIT, A::UNDO, A::REDO, -1,
    A::DELETE_CONSTRAINTS, A::DELETE_POINTS, A::DELETE_PICTURE, A::CANCEL};
static const int RIGHT_ROWS[] = {
    A::TOGGLE_SOLVE, A::TOGGLE_CONSTRAINTS, A::TOGGLE_CONSTRUCTION, A::TOGGLE_FRAMES, -1,
    A::NEXT_PICTURE, A::NEXT_MASTER, A::NEW_PICTURE, A::NEW_PICTURE_3D, -1,
    A::DEFINE_1, A::DEFINE_2, A::DEFINE_3, A::DEFINE_4, -1,
    A::NEXT_LAYOUT, A::NEXT_PRESENTATION, A::ORBIT_LEFT, A::ORBIT_RIGHT, A::ORBIT_UP, A::ORBIT_DOWN,
    A::CONVERGE_MORE, A::CONVERGE_LESS, A::NEXT_CANDIDATE, A::TOGGLE_ALONG_RAY,
    A::NEW_BOX, A::NEW_FACE, A::NEW_SOLID, A::CHECK_SOLIDS, -1,
    A::SHOW_ALL, A::REDRAW, A::DEMO_START, A::DEMO_PAUSE, A::DEMO_PREVIOUS, A::DEMO_NEXT};
// Registers with a long value: the full width
static const int WIDE_ITEMS[] = {A::NEXT_TYPE, A::NEXT_MODE};
static const int LEFT_LINES = 25;

void
SketchpadPanel::setWindowSize(int inWidth, int inHeight)
{
    width = inWidth;
    height = inHeight;
    items.clear();
    const int margin = (width - getScopeSize()) / 2;
    if ( margin < MINIMUM_MARGIN ) {
        return;
    }
    const int gap = java::Math::max(2, margin / 60);
    const int half = (margin - 3 * gap) / 2;
    const int row = java::Math::min(height / LEFT_LINES, half / 3);
    letterHeight = java::Math::max(6.0, java::Math::min(0.38 * (row - gap), half / 12.0));
    for ( int side = 0; side < 2; side++ ) {
        const int *rowsRef = side == 0 ? LEFT_ROWS : RIGHT_ROWS;
        const long count = side == 0 ? sizeof(LEFT_ROWS) / sizeof(int) : sizeof(RIGHT_ROWS) / sizeof(int);
        const int left = side == 0 ? gap : width - margin + gap;
        int y = gap;
        int column = 0;
        for ( long i = 0; i < count; i++ ) {
            if ( rowsRef[i] == -1 ) {
                y += (column == 1 ? row : 0) + row / 3;
                column = 0;
                continue;
            }
            items.add(Item(rowsRef[i], left + column * (half + gap), y, half, row - gap));
            y += column == 1 ? row : 0;
            column = 1 - column;
        }
        if ( side == 1 ) {
            y += row / 3;
            for ( long i = 0; i < static_cast<long>(sizeof(WIDE_ITEMS) / sizeof(int)); i++ ) {
                items.add(Item(WIDE_ITEMS[i], left, y, margin - 2 * gap, row - gap));
                y += row;
            }
            y += row / 3;
            const int knob = (margin - 5 * gap) / 4;
            for ( int i = 0; i < 4; i++ ) {
                items.add(Item(A::KNOB_X + i, left + i * (knob + gap), y, knob, knob + static_cast<int>(2 *
                    letterHeight)));
            }
            y += knob + static_cast<int>(2 * letterHeight);
        }
        else {
            y += column == 1 ? row : 0;
        }
        statusX[side] = left;
        statusY[side] = y + static_cast<int>(1.5 * letterHeight);
        statusWidth = margin - 2 * gap;
    }
}

int
SketchpadPanel::find(double x, double y) const
{
    for ( long i = 0; i < items.size(); i++ ) {
        if ( items.get(i).isInside(x, y) ) {
            return items.get(i).getAction();
        }
    }
    return -1;
}

void
SketchpadPanel::drawButton(RGBImageUncompressed &image, SketchpadShell &shell, const Item &item) const
{
    const int action = item.getAction();
    R::fillRectangle(image, item.getX(), item.getY(), item.getWidth(), item.getHeight(),
        shell.isLit(action) ? LIT_COLOR : BUTTON_COLOR);
    const double middle = item.getY() + 0.5 * item.getHeight();
    const char key = A::getKey(action);
    const char keyText[2] = {key, '\0'};
    const java::String keyName = key == ' ' ? java::String("SPC") : key == 27 ? java::String("ESC") :
        key == 8 ? java::String("BS") :         java::String(keyText);
    const double keyWidth = R::getTextWidth(keyName, 0.8 * letterHeight);
    const double right = item.getX() + item.getWidth() - 0.6 * letterHeight;
    java::String label = A::getLabel(action);
    const java::String value = action == A::ENTER_TEXT || action == A::ENTER_NUMBER ? java::String("") :
        shell.getValue(action);
    if ( value.length() > 0 ) {
        label = label + " " + value;
    }
    // Long texts are drawn smaller
    const double free = right - keyWidth - item.getX() - 1.4 * letterHeight;
    const double size = java::Math::min(letterHeight, letterHeight * free /
        java::Math::max(1.0, R::getTextWidth(label, letterHeight)));
    R::drawText(image, label, item.getX() + 0.7 * letterHeight, middle, size, 1.2, INK);
    // The font has only capitals: a line under the keys that are small letters
    R::drawText(image, keyName, right - keyWidth, middle, 0.8 * letterHeight, 1.0, WEAK_INK);
    if ( key >= 'A' && key <= 'Z' ) {
        const double under = middle + 0.7 * letterHeight;
        R::drawLine(image, right - keyWidth, under, right, under, 1.0, WEAK_INK, 1.0);
    }
}

void
SketchpadPanel::drawKnob(RGBImageUncompressed &image, const Item &item) const
{
    static const int SIDES = 40;
    const double radius = 0.42 * item.getWidth();
    const double centerX = item.getX() + 0.5 * item.getWidth();
    const double centerY = item.getY() + 0.5 * item.getWidth();
    for ( int i = 0; i < SIDES; i++ ) {
        const double a = 2.0 * java::Math::PI * i / SIDES;
        const double b = 2.0 * java::Math::PI * (i + 1) / SIDES;
        R::drawLine(image, centerX + radius * std::cos(a), centerY + radius * std::sin(a),
            centerX + radius * std::cos(b), centerY + radius * std::sin(b), 2.0, INK, 1.0);
    }
    R::drawLine(image, centerX, centerY - 0.35 * radius, centerX, centerY - 0.85 * radius, 2.5, ALERT_INK, 1.0);
    const java::String label = A::getLabel(item.getAction());
    R::drawText(image, label, centerX - 0.5 * R::getTextWidth(label, 0.9 * letterHeight),
        item.getY() + item.getWidth() + 0.8 * letterHeight, 0.9 * letterHeight, 1.1, INK);
}

// @return where a line of text ends: before a word that does not fit, if it can be
static int
findBreak(const java::String &text, int start, int perLine)
{
    const int limit = java::Math::min(text.length(), start + perLine);
    if ( limit == text.length() || text.charAt(limit) == ' ' ) {
        return limit;
    }
    int end = limit;
    while ( end > start && text.charAt(end - 1) != ' ' ) {
        end--;
    }
    return end > start ? end : limit;
}

void
SketchpadPanel::draw(RGBImageUncompressed &image, SketchpadShell &shell) const
{
    const int margin = (width - getScopeSize()) / 2;
    R::fillRectangle(image, 0, 0, margin, height, BACKGROUND);
    R::fillRectangle(image, width - margin, 0, margin, height, BACKGROUND);
    for ( long i = 0; i < items.size(); i++ ) {
        if ( items.get(i).getAction() >= A::KNOB_X ) {
            drawKnob(image, items.get(i));
        }
        else {
            drawButton(image, shell, items.get(i));
        }
    }
    if ( items.isEmpty() ) {
        return;
    }
    R::drawText(image, "UNDER A LINE: WITH SHIFT", letterHeight, height - 1.5 * letterHeight, 0.8 * letterHeight, 1.0,
        WEAK_INK);
    const java::ArrayList<java::String> lines = shell.getStatus();
    const int perLine = java::Math::max(1, static_cast<int>(statusWidth /
        (R::getTextWidth("00", letterHeight) - R::getTextWidth("0", letterHeight))));
    int side = 0;
    double y = statusY[0];
    for ( long i = 0; i < lines.size(); i++ ) {
        // Long lines continue in the next one
        for ( int start = 0; start == 0 || start < lines.get(i).length(); ) {
            const int end = findBreak(lines.get(i), start, perLine);
            if ( side == 0 && y > height - 3.0 * letterHeight ) {
                side = 1;
                y = statusY[1];
            }
            R::drawText(image, lines.get(i).substring(start, end), statusX[side], y, letterHeight, 1.2,
                i == 0 ? ALERT_INK : INK);
            start = end == start ? end + 1 : end;
            while ( start < lines.get(i).length() && lines.get(i).charAt(start) == ' ' ) {
                start++;
            }
            y += 1.6 * letterHeight;
        }
        y += 0.2 * letterHeight;
    }
}
