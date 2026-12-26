#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/sketchpad/shell/SketchpadShell.h"
#include "vsdk/toolkit/render/tektronix4014/Tektronix4014ScopeMapping.h"

#include "tek4014/Tek4014Session.h"

typedef Tektronix4014ScopeMapping Mapping;

Tek4014Session::Tek4014Session(SketchpadShell &inShell, java::OutputStream *outputRef, bool highResolution)
    : shell(inShell), encoder(outputRef, highResolution), page(encoder), presentedRef(nullptr)
{
}

void
Tek4014Session::begin()
{
    encoder.enterTekMode();
    refresh();
}

void
Tek4014Session::end()
{
    encoder.erasePage();
    encoder.leaveTekMode();
    encoder.flush();
}

void
Tek4014Session::receive(int value)
{
    if ( decoder.feed(value) ) {
        encoder.graphicInputReceived();
        handleReport(decoder.getReport());
    }
}

void
Tek4014Session::handleReport(const Tektronix4014GraphicInputReport &report)
{
    const bool inside = Mapping::isInsideSquare(report.getX(), report.getY());
    const double x = Mapping::toScopeX(report.getX());
    const double y = Mapping::toScopeY(report.getY());
    switch ( report.getButton() ) {
      case Tektronix4014PointerButton::LEFT:
        if ( inside ) {
            shell.pressPointer(x, y);
            shell.releasePointer(x, y);
        }
        else {
            shell.choose(Tek4014Page::findAction(report.getX(), report.getY()));
        }
        return;
      case Tektronix4014PointerButton::MIDDLE:
        if ( inside ) {
            // The place goes to the middle
            shell.turnKnob(SketchpadAction::KNOB_X, x);
            shell.turnKnob(SketchpadAction::KNOB_Y, y);
        }
        return;
      case Tektronix4014PointerButton::RIGHT:
        if ( inside ) {
            shell.pressSecondPointer(x, y);
        }
        return;
      default:
        break;
    }
    if ( inside ) {
        shell.movePointer(x, y);
    }
    if ( report.hasKey() ) {
        shell.pressKey(static_cast<char>(report.getKeyCode()));
    }
}

void
Tek4014Session::refresh()
{
    SketchpadSession &session = shell.getWorkspace().getVisibleSession();
    const bool again = shell.takeRedraw() || &session != presentedRef;
    presentedRef = &session;
    session.present(page, again);
    if ( !page.writeTexts(shell) ) {
        session.present(page, true);
        page.writeTexts(shell);
    }
    if ( !encoder.isGraphicInputRequested() ) {
        encoder.requestGraphicInput();
        if ( !decoder.hasPartialReport() ) {
            decoder.expect(Tektronix4014GraphicInputExpectation::GRAPHIC_INPUT);
        }
    }
    encoder.flush();
}
