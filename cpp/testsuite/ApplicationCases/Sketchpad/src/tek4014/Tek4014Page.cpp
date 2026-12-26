#include "java/lang/Math.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayChange.h"
#include "vsdk/toolkit/environment/sketchpad/display/SketchpadDisplayFile.h"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"

#include "tek4014/Tek4014Page.h"

typedef Tektronix4014ScopeMapping Mapping;

static const Tektronix4014CharacterSize LETTERS = Tektronix4014CharacterSize::TINY;
static const int ROW_HEIGHT = 48;
static const int LETTER_WIDTH = 31;
static const int ROWS = Mapping::PAGE_HEIGHT / ROW_HEIGHT;
static const int RIGHT_MARGIN = Mapping::SQUARE_LEFT + Mapping::SQUARE_SIZE;
static const int MARGIN_CELLS = (Mapping::PAGE_WIDTH - RIGHT_MARGIN) / LETTER_WIDTH;
static const int LEFT_TEXT = 8;
static const int RIGHT_TEXT = RIGHT_MARGIN + 12;
/** Actions of the left margin; the others, without the knobs, are in the right one */
static const int LEFT_ACTIONS = 60;
static const int RIGHT_ACTIONS = SketchpadAction::KNOB_X - LEFT_ACTIONS;
/** Kept for a text that the user types */
static const int PROMPT_ROWS = 4;
static const int STATUS_ROW = RIGHT_ACTIONS + 1;

static void
drawStroke(Tektronix4014Encoder &encoder, const SketchpadStroke &stroke)
{
    encoder.setLineType(stroke.getStrokeClass() == SketchpadStrokeClass::HIDDEN ?
        Tektronix4014LineType::SHORT_DASH : Tektronix4014LineType::SOLID);
    encoder.drawLine(Mapping::toAddressX(stroke.getStartX()), Mapping::toAddressY(stroke.getStartY()),
        Mapping::toAddressX(stroke.getEndX()), Mapping::toAddressY(stroke.getEndY()));
}

Tek4014Page::Tek4014Page(Tektronix4014Encoder &inEncoder)
    : encoder(inEncoder), textNeeded(true), freeRow(STATUS_ROW), messageRow(STATUS_ROW)
{
    capabilities.setRetention(SketchpadOutputCapabilities::STORAGE);
    capabilities.setPointer(SketchpadOutputCapabilities::POINT_AND_CLICK);
    capabilities.setShowingMovement(false);
    capabilities.setDashingLines(true);
    capabilities.setIntensityLevels(1);
    capabilities.setGridSize(encoder.isHighResolution() ? Mapping::SQUARE_SIZE : Mapping::SQUARE_SIZE / 4);
}

int
Tek4014Page::getRowY(int row)
{
    return Mapping::PAGE_HEIGHT - ROW_HEIGHT * (row + 1);
}

void
Tek4014Page::present(const SketchpadDisplayFile &file, const SketchpadDisplayChange &change)
{
    const java::ArrayList<SketchpadStroke> &strokes = file.getStrokes();
    if ( change.getRemoved().isEmpty() && !textNeeded && change.getAdded().size() < strokes.size() ) {
        for ( long i = 0; i < change.getAdded().size(); i++ ) {
            drawStroke(encoder, strokes.get(change.getAdded().get(i)));
        }
        return;
    }
    encoder.erasePage();
    textNeeded = true;
    for ( long i = 0; i < strokes.size(); i++ ) {
        drawStroke(encoder, strokes.get(i));
    }
}

void
Tek4014Page::drawMenu()
{
    encoder.setLineType(Tektronix4014LineType::SOLID);
    for ( int i = 0; i < SketchpadAction::KNOB_X; i++ ) {
        const char key = SketchpadAction::getKey(i);
        const char keyText[3] = {key, ' ', '\0'};
        const java::String name = key == 27 ? java::String("ESC ") : key == ' ' ? java::String("SP ") :
            key == 8 ? java::String("BS ") : java::String(keyText);
        java::String line = name + SketchpadAction::getLabel(i);
        line = line.substring(0, java::Math::min(line.length(), static_cast<int>(MARGIN_CELLS)));
        encoder.drawText(i < LEFT_ACTIONS ? LEFT_TEXT : RIGHT_TEXT,
            getRowY(i < LEFT_ACTIONS ? i : i - LEFT_ACTIONS), line);
    }
}

/** The same text with blanks where a word does not fit at the end of a row */
static java::String
wrapWords(const java::String &text)
{
    java::String result;
    int start = 0;
    while ( start < text.length() ) {
        const int limit = start + MARGIN_CELLS;
        int end = java::Math::min(limit, text.length());
        if ( text.length() > limit && text.charAt(limit) != ' ' ) {
            int blank = limit - 1;
            while ( blank > start && text.charAt(blank) != ' ' ) {
                blank--;
            }
            end = blank > start ? blank : limit;
        }
        result = result + text.substring(start, end);
        start = end;
        while ( start < text.length() && text.charAt(start) == ' ' ) {
            start++;
        }
        while ( start < text.length() && result.length() % MARGIN_CELLS != 0 ) {
            result = result + " ";
        }
    }
    return result;
}

void
Tek4014Page::writeCells(const java::String &text, int row, int firstCell)
{
    for ( int cell = firstCell; cell < text.length(); ) {
        const int column = cell % MARGIN_CELLS;
        const int end = java::Math::min(text.length(), cell - column + static_cast<int>(MARGIN_CELLS));
        encoder.drawText(RIGHT_TEXT + column * LETTER_WIDTH, getRowY(row + cell / MARGIN_CELLS),
            text.substring(cell, end));
        cell = end;
    }
}

/** Only the lines that were not there; the first continues, while the user types it */
bool
Tek4014Page::writeStatus(const java::ArrayList<java::String> &lines)
{
    for ( long i = 0; i < lines.size(); i++ ) {
        const java::String &line = lines.get(i);
        if ( shownStatus.contains(line) || line.length() == 0 ) {
            continue;
        }
        const bool typing = i == 0 && line.endsWith("_");
        if ( typing && shownStatus.size() > 0 && shownStatus.get(0L).endsWith("_") ) {
            const java::String &before = shownStatus.get(0L);
            const int typed = before.length() - 1;
            if ( line.startsWith(before.substring(0, typed).c_str()) && line.length() <= PROMPT_ROWS * MARGIN_CELLS ) {
                writeCells(line.substring(0, line.length() - 1), messageRow, typed);
                continue;
            }
        }
        const java::String text = typing ? line.substring(0, line.length() - 1) : wrapWords(line);
        const int rows = typing ? static_cast<int>(PROMPT_ROWS) : (text.length() + MARGIN_CELLS - 1) / MARGIN_CELLS;
        if ( freeRow + rows > ROWS ) {
            return false;
        }
        if ( i == 0 ) {
            messageRow = freeRow;
        }
        writeCells(text, freeRow, 0);
        freeRow += rows;
    }
    shownStatus = lines;
    return true;
}

bool
Tek4014Page::writeTexts(SketchpadShell &shell)
{
    encoder.setCharacterSize(LETTERS);
    if ( textNeeded ) {
        drawMenu();
        shownStatus.clear();
        freeRow = STATUS_ROW;
        textNeeded = false;
        writeStatus(shell.getStatus());
        return true;
    }
    return writeStatus(shell.getStatus());
}

int
Tek4014Page::findAction(int x, int y)
{
    const int row = (Mapping::PAGE_HEIGHT - 1 - y) / ROW_HEIGHT;
    if ( x < Mapping::SQUARE_LEFT ) {
        return row < LEFT_ACTIONS ? row : -1;
    }
    return x >= RIGHT_MARGIN && row < RIGHT_ACTIONS ? LEFT_ACTIONS + row : -1;
}
