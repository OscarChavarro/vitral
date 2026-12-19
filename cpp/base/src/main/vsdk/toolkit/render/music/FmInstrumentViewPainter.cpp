#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/gui/music/PianoKeyboard.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentView.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPart.h"
#include "vsdk/toolkit/gui/music/fmsynthesis/FmInstrumentViewPartKind.h"
#include "vsdk/toolkit/gui/music/pianoroll/PianoRollBox.h"
#include "vsdk/toolkit/media/music/GeneralMidi.h"
#include "vsdk/toolkit/media/music/synthesis/FmEnvelopeCurve.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentPart.h"
#include "vsdk/toolkit/media/music/synthesis/FmInstrumentSection.h"
#include "vsdk/toolkit/media/music/synthesis/FmOperator.h"
#include "vsdk/toolkit/media/music/synthesis/FmSynthesizer.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoice.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceMonitor.h"
#include "vsdk/toolkit/media/music/synthesis/FmVoiceWave.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"
#include "vsdk/toolkit/render/gizmo/InputGizmo2DPainter.h"
#include "vsdk/toolkit/render/music/FmInstrumentViewPainter.h"

namespace
{

constexpr int FONT_SIZE = 12;
constexpr int SMALL_FONT_SIZE = 10;
/// The periods of the note in the plots of the waves, and the samples of each one
constexpr int TURNS = 2;
constexpr int SAMPLES_PER_TURN = 256;
/// The decibels from the top to the bottom of the plot of an envelope
constexpr double ENVELOPE_RANGE = 60.0;
/// The sample of what is heard that reaches the side of its plot
constexpr double FULL_SAMPLE = 0.5;
constexpr double ARROW_HEAD = 5.0;
constexpr double SMALLEST_PLOT = 12.0;
const ColorRgb BACKGROUND(0.08, 0.085, 0.10);
const ColorRgb PANEL(0.16, 0.17, 0.20);
const ColorRgb PANEL_LINE(0.28, 0.30, 0.35);
const ColorRgb BUTTON(0.27, 0.29, 0.34);
const ColorRgb HOVERED_BUTTON(0.36, 0.39, 0.46);
const ColorRgb EMPTY_BUTTON(0.20, 0.21, 0.24);
const ColorRgb ACTIVE(0.36, 0.78, 0.89);
const ColorRgb TEXT(0.90, 0.91, 0.93);
const ColorRgb DIM_TEXT(0.62, 0.65, 0.70);
const ColorRgb FAINT_TEXT(0.38, 0.40, 0.45);
const ColorRgb DARK_TEXT(0.08, 0.09, 0.11);
const ColorRgb WHITE(1.0, 1.0, 1.0);
const ColorRgb WHITE_KEY(0.92, 0.92, 0.90);
const ColorRgb BLACK_KEY(0.12, 0.12, 0.13);
const ColorRgb MODULATOR(0.97, 0.66, 0.36);
const ColorRgb CARRIER(0.45, 0.70, 1.0);
const ColorRgb SOUND(0.52, 0.88, 0.56);

} // namespace

FmInstrumentViewPainter::FmInstrumentViewPainter()
{
}

void FmInstrumentViewPainter::paint(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                    const InputGizmo2DPainter::TextMeasurer &measurer)
{
    fillArea(out, 0.0, 0.0, view.getWidth(), view.getHeight(), BACKGROUND);
    paintList(out, view, measurer);
    paintInstrumentBar(out, view, measurer);
    paintDiagram(out, view, measurer);
    paintPianoBar(out, view, measurer);
    paintSound(out, view);
    paintPiano(out, view);
}

void FmInstrumentViewPainter::fill(Gizmo2DDrawList &out, const PianoRollBox &box, const ColorRgb &color)
{
    if (box.getWidth() > 0.0 && box.getHeight() > 0.0)
    {
        out.addOverlayRectangle(box.getX(), box.getY(), box.getWidth(), box.getHeight(), color);
    }
}

void FmInstrumentViewPainter::fillArea(Gizmo2DDrawList &out, double x, double y, double width, double height,
                                       const ColorRgb &color)
{
    fill(out, PianoRollBox(x, y, width, height), color);
}

void FmInstrumentViewPainter::frame(Gizmo2DDrawList &out, const PianoRollBox &box, double width, const ColorRgb &color)
{
    fillArea(out, box.getX(), box.getY(), box.getWidth(), width, color);
    fillArea(out, box.getX(), box.getBottom() - width, box.getWidth(), width, color);
    fillArea(out, box.getX(), box.getY(), width, box.getHeight(), color);
    fillArea(out, box.getRight() - width, box.getY(), width, box.getHeight(), color);
}

void FmInstrumentViewPainter::addText(Gizmo2DDrawList &out, const java::String &text, double left, double middle,
                                      double width, const ColorRgb &color, int fontSize,
                                      const InputGizmo2DPainter::TextMeasurer &measurer)
{
    java::String shown = text;
    int length = text.length();
    while (length > 0 && measurer.getTextWidth(shown, fontSize) > width)
    {
        length--;
        shown = text.substring(0, length) + "...";
    }
    if (length > 0)
    {
        out.addOverlayLabel(left + 0.5 * measurer.getTextWidth(shown, fontSize), middle, shown, color, fontSize,
                            Gizmo2DDrawList::Alignment::CENTER);
    }
}

void FmInstrumentViewPainter::addCenteredText(Gizmo2DDrawList &out, const java::String &text, const PianoRollBox &box,
                                              const ColorRgb &color, int fontSize)
{
    out.addOverlayLabel(box.getX() + 0.5 * box.getWidth(), box.getY() + 0.5 * box.getHeight(), text, color, fontSize,
                        Gizmo2DDrawList::Alignment::CENTER);
}

ColorRgb FmInstrumentViewPainter::mix(const ColorRgb &first, const ColorRgb &second, double part)
{
    return ColorRgb(first.r() + (second.r() - first.r()) * part, first.g() + (second.g() - first.g()) * part,
                    first.b() + (second.b() - first.b()) * part);
}

bool FmInstrumentViewPainter::isHovered(const FmInstrumentView &view, FmInstrumentViewPartKind kind, int index)
{
    return view.getHovered().getKind() == kind && view.getHovered().getIndex() == index;
}

void FmInstrumentViewPainter::paintButton(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                          FmInstrumentViewPartKind kind, const java::String &text, bool active)
{
    const PianoRollBox box = view.getButtonBox(kind);
    fill(out, box, active ? ACTIVE : isHovered(view, kind, -1) ? HOVERED_BUTTON : BUTTON);
    addCenteredText(out, text, box, active ? DARK_TEXT : TEXT, FONT_SIZE);
}

void FmInstrumentViewPainter::paintArrow(Gizmo2DDrawList &out, double x0, double x1, double y, const ColorRgb &color)
{
    const double x[3] = {x1 - 2.0 * ARROW_HEAD, x1, x1 - 2.0 * ARROW_HEAD};
    const double heights[3] = {y - ARROW_HEAD, y, y + ARROW_HEAD};
    out.addOverlayLine(x0, y, x1 - ARROW_HEAD, y, color, 2.0);
    out.addOverlayPolygon(x, heights, 3, color);
}

void FmInstrumentViewPainter::paintInstrumentBar(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                                 const InputGizmo2DPainter::TextMeasurer &measurer)
{
    fillArea(out, 0.0, 0.0, view.getWidth(), FmInstrumentView::BAR_HEIGHT, PANEL);
    paintButton(out, view, FmInstrumentViewPartKind::PROGRAMS, "Programs", !view.isPercussion());
    paintButton(out, view, FmInstrumentViewPartKind::PERCUSSIONS, "Percussion", view.isPercussion());
    paintButton(out, view, FmInstrumentViewPartKind::PREVIOUS, "<", false);
    paintButton(out, view, FmInstrumentViewPartKind::NEXT, ">", false);
    for (int i = 0; i < 2; i++)
    {
        const PianoRollBox box = view.getVoiceButtonBox(i);
        const bool active = view.getVoiceIndex() == i;
        const bool played = i == 0 || view.getInstrument().isDoubleVoice();
        fill(out, box,
             active                                                ? ACTIVE
             : isHovered(view, FmInstrumentViewPartKind::VOICE, i) ? HOVERED_BUTTON
             : played                                              ? BUTTON
                                                                   : EMPTY_BUTTON);
        addCenteredText(out, java::String("Voice ") + java::String::valueOf(i + 1), box,
                        active   ? DARK_TEXT
                        : played ? TEXT
                                 : FAINT_TEXT,
                        FONT_SIZE);
    }
    const double left = view.getButtonBox(FmInstrumentViewPartKind::NEXT).getRight() + 2.0 * FmInstrumentView::GAP;
    addText(out, view.getInstrumentText(view.getInstrumentIndex()), left, 0.5 * FmInstrumentView::BAR_HEIGHT,
            view.getVoiceButtonBox(0).getX() - left - FmInstrumentView::GAP, TEXT, FONT_SIZE, measurer);
}

void FmInstrumentViewPainter::paintList(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                        const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox list = view.getListBox();
    fill(out, list, PANEL);
    for (int i = view.getFirstRow(); i < view.getListSize(); i++)
    {
        const int index = view.getListStart() + i;
        const PianoRollBox row = view.getRowBox(index);
        if (row.getBottom() > list.getBottom())
        {
            break;
        }
        const bool shown = index == view.getInstrumentIndex();
        if (shown || isHovered(view, FmInstrumentViewPartKind::INSTRUMENT, index))
        {
            fill(out, row, shown ? ACTIVE : HOVERED_BUTTON);
        }
        addText(out, view.getInstrumentText(index), row.getX() + FmInstrumentView::GAP,
                row.getY() + 0.5 * row.getHeight(), row.getWidth() - 2.0 * FmInstrumentView::GAP,
                shown ? DARK_TEXT : TEXT, FONT_SIZE, measurer);
    }
    fill(out, view.getListScrollBox(), EMPTY_BUTTON);
    const PianoRollBox thumb = view.getListThumbBox();
    fillArea(out, thumb.getX() + 2.0, thumb.getY() + 1.0, thumb.getWidth() - 4.0, thumb.getHeight() - 2.0,
             isHovered(view, FmInstrumentViewPartKind::LIST_SCROLL, -1) ? DIM_TEXT : FAINT_TEXT);
}

void FmInstrumentViewPainter::paintDiagram(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                           const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (view.getDiagramBox().getWidth() <= 0.0 || view.getColumnBox(FmInstrumentSection::VOICE).getWidth() <= 0.0)
    {
        return;
    }
    const FmVoice &voice = view.getVoice();
    const FmVoiceMonitor &monitor = view.getMonitor();
    const FmVoiceWave wave = monitor.isActive() ? FmVoiceWave(voice, monitor.getModulatorLoss(),
                                                              monitor.getCarrierLoss(), TURNS, SAMPLES_PER_TURN)
                                                : FmVoiceWave::atTheTop(voice, TURNS, SAMPLES_PER_TURN);
    paintConnections(out, view, measurer);
    paintOperator(out, view, FmInstrumentSection::MODULATOR, voice.getModulator(), wave, measurer);
    paintOperator(out, view, FmInstrumentSection::CARRIER, voice.getCarrier(), wave, measurer);
    paintVoice(out, view, wave, measurer);
}

ColorRgb FmInstrumentViewPainter::colorOf(const FmInstrumentView &view, FmInstrumentSection section)
{
    const ColorRgb color = section == FmInstrumentSection::CARRIER ? CARRIER
                           : section == FmInstrumentSection::VOICE || section == FmInstrumentSection::KEY_OFFSET
                               ? SOUND
                               : MODULATOR;
    return view.isVoicePlayed() ? color : mix(color, PANEL, 0.55);
}

void FmInstrumentViewPainter::paintConnections(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                               const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox modulator = view.getColumnBox(FmInstrumentSection::MODULATOR);
    const PianoRollBox carrier = view.getColumnBox(FmInstrumentSection::CARRIER);
    const PianoRollBox sound = view.getColumnBox(FmInstrumentSection::VOICE);
    const PianoRollBox plot = view.getWaveBox(FmInstrumentSection::CARRIER);
    const double y = plot.getY() + 0.5 * plot.getHeight();
    const ColorRgb color = colorOf(view, FmInstrumentSection::MODULATOR);
    paintArrow(out, carrier.getRight(), sound.getX(), y, colorOf(view, FmInstrumentSection::CARRIER));
    if (view.getVoice().isAdditive())
    {
        const double low = modulator.getBottom() + 9.0;
        const double to = sound.getX() + 0.5 * sound.getWidth();
        const double from = modulator.getX() + 0.5 * modulator.getWidth();
        out.addOverlayLine(from, modulator.getBottom(), from, low, color, 2.0);
        out.addOverlayLine(from, low, to, low, color, 2.0);
        out.addOverlayLine(to, low, to, sound.getBottom() + ARROW_HEAD, color, 2.0);
        const double xs[3] = {to - ARROW_HEAD, to, to + ARROW_HEAD};
        const double ys[3] = {sound.getBottom() + 2.0 * ARROW_HEAD, sound.getBottom(),
                              sound.getBottom() + 2.0 * ARROW_HEAD};
        out.addOverlayPolygon(xs, ys, 3, color);
    }
    else
    {
        paintArrow(out, modulator.getRight(), carrier.getX(), y, color);
        addCenteredText(out, "phase",
                        PianoRollBox(modulator.getRight(), y - 18.0, carrier.getX() - modulator.getRight(), 12.0),
                        color, SMALL_FONT_SIZE);
    }
    paintFeedback(out, view, modulator, color, measurer);
}

void FmInstrumentViewPainter::paintFeedback(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            const PianoRollBox &modulator, const ColorRgb &color,
                                            const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getFeedbackBox();
    const int feedback = view.getVoice().getFeedback();
    const double y = box.getY() + 0.5 * box.getHeight();
    const java::String shortText =
        feedback == 0 ? java::String("no feedback") : java::String("feedback ") + java::String::valueOf(feedback);
    const java::String longText =
        feedback == 0 ? shortText
                      : shortText + " of " + java::String::valueOf(static_cast<int>(FmVoice::LAST_FEEDBACK));
    const bool fits = measurer.getTextWidth(longText, FONT_SIZE) < modulator.getWidth() - 40.0;
    const java::String text = fits ? longText : shortText;
    const double textWidth = measurer.getTextWidth(text, FONT_SIZE);
    const double left = modulator.getX() + 0.5 * (modulator.getWidth() - textWidth);
    if (feedback > 0)
    {
        const double front = modulator.getX() + 12.0;
        const double back = modulator.getRight() - 12.0;
        out.addOverlayLine(back, modulator.getY(), back, y, color, 2.0);
        out.addOverlayLine(back, y, java::Math::min(back, left + textWidth + 4.0), y, color, 2.0);
        out.addOverlayLine(java::Math::max(front, left - 4.0), y, front, y, color, 2.0);
        out.addOverlayLine(front, y, front, modulator.getY() - ARROW_HEAD, color, 2.0);
        const double xs[3] = {front - ARROW_HEAD, front, front + ARROW_HEAD};
        const double ys[3] = {modulator.getY() - 2.0 * ARROW_HEAD, modulator.getY(),
                              modulator.getY() - 2.0 * ARROW_HEAD};
        out.addOverlayPolygon(xs, ys, 3, color);
    }
    addText(out, text, left, y, textWidth,
            isSelected(view, FmInstrumentSection::FEEDBACK) ? WHITE
            : feedback == 0                                 ? DIM_TEXT
                                                            : color,
            FONT_SIZE, measurer);
    if (isSelected(view, FmInstrumentSection::FEEDBACK) || isPointed(view, FmInstrumentSection::FEEDBACK))
    {
        frame(out, PianoRollBox(left - 5.0, box.getY(), textWidth + 10.0, box.getHeight()), 1.0,
              isSelected(view, FmInstrumentSection::FEEDBACK) ? WHITE : DIM_TEXT);
    }
}

bool FmInstrumentViewPainter::isSelected(const FmInstrumentView &view, FmInstrumentSection section)
{
    return view.getSelected().isSection(section, view.getVoiceIndex());
}

bool FmInstrumentViewPainter::isPointed(const FmInstrumentView &view, FmInstrumentSection section)
{
    const FmInstrumentViewPart hovered = view.getHovered();
    return hovered.getKind() == FmInstrumentViewPartKind::DIAGRAM &&
           hovered.getElement().isSection(section, view.getVoiceIndex());
}

void FmInstrumentViewPainter::paintColumn(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                          FmInstrumentSection section, const java::String &title,
                                          const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getColumnBox(section);
    const ColorRgb color = colorOf(view, section);
    fill(out, box, PANEL);
    addText(out, title, box.getX() + FmInstrumentView::GAP, box.getY() + 0.5 * FmInstrumentView::TITLE_HEIGHT,
            box.getWidth() - 2.0 * FmInstrumentView::GAP, color, FONT_SIZE, measurer);
    const bool selected = isSelected(view, section) && view.getSelected().getField() == FmInstrumentPart::NONE;
    frame(out, box, selected ? 2.0 : 1.0, selected ? WHITE : isPointed(view, section) ? color : mix(PANEL, color, 0.5));
}

void FmInstrumentViewPainter::paintOperator(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            FmInstrumentSection section, const FmOperator &data,
                                            const FmVoiceWave &wave, const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const bool first = section == FmInstrumentSection::MODULATOR;
    const ColorRgb color = colorOf(view, section);
    paintColumn(out, view, section, first ? "Modulator" : "Carrier", measurer);
    paintWave(out, view.getWaveBox(section), wave, section, 1.0, color);
    paintEnvelope(out, view, section, data, color, measurer);
    for (int i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        const bool selected = isSelected(view, section) && view.getSelected().getField() == i;
        const bool pointed = isPointed(view, section) && view.getHovered().getElement().getField() == i;
        paintField(out, view.getFieldBox(section, i), FmInstrumentView::getFieldTitle(i), view.getFieldText(section, i),
                   selected, pointed, measurer);
    }
}

void FmInstrumentViewPainter::paintField(Gizmo2DDrawList &out, const PianoRollBox &box, const java::String &name,
                                         const java::String &text, bool selected, bool pointed,
                                         const InputGizmo2DPainter::TextMeasurer &measurer)
{
    if (pointed)
    {
        fill(out, box, HOVERED_BUTTON);
    }
    const double middle = box.getY() + 0.5 * box.getHeight();
    const double nameWidth = name.isEmpty() ? 0.0 : java::Math::min(0.5 * box.getWidth(), 88.0);
    addText(out, name, box.getX() + 4.0, middle, nameWidth - 4.0, DIM_TEXT, SMALL_FONT_SIZE, measurer);
    addText(out, text, box.getX() + 4.0 + nameWidth, middle, box.getWidth() - nameWidth - 8.0, TEXT, SMALL_FONT_SIZE,
            measurer);
    if (selected)
    {
        frame(out, box, 1.0, WHITE);
    }
}

void FmInstrumentViewPainter::paintVoice(Gizmo2DDrawList &out, const FmInstrumentView &view, const FmVoiceWave &wave,
                                         const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const FmInstrumentSection section = FmInstrumentSection::VOICE;
    const bool additive = view.getVoice().isAdditive();
    paintColumn(out, view, section, additive ? "Sound: both added" : "Sound: the carrier moved", measurer);
    paintWave(out, view.getWaveBox(section), wave, section, additive ? 2.0 : 1.0, colorOf(view, section));
    for (int i = 0; i < FmInstrumentPart::FIELDS; i++)
    {
        const java::String text = view.getSoundText(i);
        if (!text.isEmpty())
        {
            paintField(out, view.getFieldBox(section, i), "", text,
                       i == 1 && isSelected(view, FmInstrumentSection::KEY_OFFSET),
                       i == 1 && isPointed(view, FmInstrumentSection::KEY_OFFSET), measurer);
        }
    }
}

void FmInstrumentViewPainter::paintWave(Gizmo2DDrawList &out, const PianoRollBox &box, const FmVoiceWave &wave,
                                        FmInstrumentSection section, double limit, const ColorRgb &color)
{
    if (box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const double middle = box.getY() + 0.5 * box.getHeight();
    const double scale = (0.5 * box.getHeight() - 2.0) / limit;
    fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
    fillArea(out, box.getX() + 0.5 * box.getWidth(), box.getY(), 1.0, box.getHeight(), PANEL_LINE);
    double lastX = 0.0;
    double lastY = 0.0;
    for (int i = 0; i < wave.getSampleCount(); i++)
    {
        const double sample = section == FmInstrumentSection::MODULATOR ? wave.getModulator(i)
                              : section == FmInstrumentSection::CARRIER ? wave.getCarrier(i)
                                                                        : wave.getSound(i);
        const double x = box.getX() + box.getWidth() * i / (wave.getSampleCount() - 1);
        const double y = middle - sample * scale;
        if (i > 0)
        {
            out.addOverlayLine(lastX, lastY, x, y, color, 1.5);
        }
        lastX = x;
        lastY = y;
    }
}

void FmInstrumentViewPainter::paintEnvelope(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            FmInstrumentSection section, const FmOperator &data, const ColorRgb &color,
                                            const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const PianoRollBox box = view.getEnvelopeBox(section);
    if (box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    fill(out, box, BACKGROUND);
    const double seconds = FmInstrumentView::PRESSED_SECONDS + FmInstrumentView::RELEASED_SECONDS;
    const double release = box.getX() + box.getWidth() * FmInstrumentView::PRESSED_SECONDS / seconds;
    fillArea(out, release, box.getY(), 1.0, box.getHeight(), PANEL_LINE);
    const int points = java::Math::max(2, static_cast<int>(java::Math::floor(box.getWidth())));
    const FmEnvelopeCurve curve =
        FmEnvelopeCurve(data, FmSynthesizer::frequencyOf(view.getPitch()), FmInstrumentView::PRESSED_SECONDS,
                        FmInstrumentView::RELEASED_SECONDS, points);
    double lastY = 0.0;
    for (int i = 0; i < points; i++)
    {
        const double y = heightOf(box, curve.getLoss(i));
        if (i > 0)
        {
            out.addOverlayLine(box.getX() + i - 1.0, lastY, box.getX() + i, y, color, 1.5);
        }
        lastY = y;
    }
    if (box.getHeight() >= 30.0)
    {
        addText(out, "released", release + 4.0, box.getY() + 8.0, box.getRight() - release - 6.0, FAINT_TEXT,
                SMALL_FONT_SIZE, measurer);
    }
    const FmVoiceMonitor &monitor = view.getMonitor();
    if (monitor.isActive())
    {
        const double moment = monitor.isReleased() ? FmInstrumentView::PRESSED_SECONDS + monitor.getReleasedSeconds()
                                                   : monitor.getPressedSeconds();
        const double limit = monitor.isReleased() ? seconds : FmInstrumentView::PRESSED_SECONDS;
        const double x = box.getX() + box.getWidth() * java::Math::min(limit, moment) / seconds;
        const double y = heightOf(box, section == FmInstrumentSection::MODULATOR ? monitor.getModulatorLoss()
                                                                                 : monitor.getCarrierLoss());
        fillArea(out, x, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
        fillArea(out, java::Math::min(x, box.getRight() - 3.0) - 3.0, y - 3.0, 6.0, 6.0, WHITE);
    }
}

double FmInstrumentViewPainter::heightOf(const PianoRollBox &box, double loss)
{
    return box.getY() + 2.0 + (box.getHeight() - 4.0) * java::Math::min(1.0, loss / ENVELOPE_RANGE);
}

void FmInstrumentViewPainter::paintPianoBar(Gizmo2DDrawList &out, const FmInstrumentView &view,
                                            const InputGizmo2DPainter::TextMeasurer &measurer)
{
    const double top = view.getMiddle();
    const double middle = top + 0.5 * FmInstrumentView::BAR_HEIGHT;
    fillArea(out, 0.0, top, view.getWidth(), FmInstrumentView::BAR_HEIGHT, PANEL);
    fillArea(out, 0.0, top, view.getWidth(), 1.0, PANEL_LINE);
    paintButton(out, view, FmInstrumentViewPartKind::OCTAVE_DOWN, "<", false);
    paintButton(out, view, FmInstrumentViewPartKind::OCTAVE_UP, ">", false);
    const double left = view.getButtonBox(FmInstrumentViewPartKind::OCTAVE_UP).getRight() + FmInstrumentView::GAP;
    addText(out, "Z plays " + GeneralMidi::getNoteName(view.getTypingOctave()), left, middle, 80.0, TEXT, FONT_SIZE,
            measurer);
    addText(out, view.describe(), left + 86.0, middle, view.getWidth() - left - 86.0 - FmInstrumentView::GAP, DIM_TEXT,
            FONT_SIZE, measurer);
}

void FmInstrumentViewPainter::paintSound(Gizmo2DDrawList &out, const FmInstrumentView &view)
{
    const PianoRollBox box = view.getSoundBox();
    if (box.getHeight() < SMALLEST_PLOT || box.getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    const double middle = box.getY() + 0.5 * box.getHeight();
    fillArea(out, box.getX(), middle, box.getWidth(), 1.0, PANEL_LINE);
    const double *wave = view.getWave();
    const int first = view.getFirstShownSample();
    const double scale = (0.5 * box.getHeight() - 2.0) / FULL_SAMPLE;
    double lastX = 0.0;
    double lastY = 0.0;
    for (int i = 0; i < FmInstrumentView::SHOWN_SAMPLES; i++)
    {
        const double sample = java::Math::max(-FULL_SAMPLE, java::Math::min(FULL_SAMPLE, wave[first + i]));
        const double x = box.getX() + box.getWidth() * i / (FmInstrumentView::SHOWN_SAMPLES - 1);
        const double y = middle - sample * scale;
        if (i > 0)
        {
            out.addOverlayLine(lastX, lastY, x, y, SOUND, 1.5);
        }
        lastX = x;
        lastY = y;
    }
}

void FmInstrumentViewPainter::paintPiano(Gizmo2DDrawList &out, const FmInstrumentView &view)
{
    const PianoKeyboard keyboard = view.getKeyboard();
    if (keyboard.getBox().getHeight() < SMALLEST_PLOT || keyboard.getBox().getWidth() < SMALLEST_PLOT)
    {
        return;
    }
    for (int pass = 0; pass < 2; pass++)
    {
        for (int key = keyboard.getFirstKey(); key <= keyboard.getLastKey(); key++)
        {
            if (GeneralMidi::isBlackKey(key) == (pass == 1))
            {
                paintKey(out, view, key, keyboard.getKeyBox(key));
            }
        }
    }
}

void FmInstrumentViewPainter::paintKey(Gizmo2DDrawList &out, const FmInstrumentView &view, int key,
                                       const PianoRollBox &box)
{
    const bool black = GeneralMidi::isBlackKey(key);
    ColorRgb color = black ? BLACK_KEY : WHITE_KEY;
    if (!view.hasSound(key))
    {
        color = mix(color, FAINT_TEXT, 0.7);
    }
    else if (view.isSounding(key))
    {
        color = SOUND;
    }
    else if (view.isPercussion() && key == view.getPercussionKey())
    {
        color = ACTIVE;
    }
    else if (isHovered(view, FmInstrumentViewPartKind::KEY, key))
    {
        color = mix(color, ACTIVE, 0.35);
    }
    fill(out, box, color);
    if (!black)
    {
        fillArea(out, box.getRight() - 1.0, box.getY(), 1.0, box.getHeight(), FAINT_TEXT);
    }
    const java::String letter = view.getTypingLetter(key);
    if (!letter.isEmpty() && box.getHeight() > 40.0 && box.getWidth() >= 8.0)
    {
        addCenteredText(out, letter, PianoRollBox(box.getX(), box.getBottom() - 30.0, box.getWidth(), 12.0),
                        view.isSounding(key) || !black ? DARK_TEXT : DIM_TEXT, SMALL_FONT_SIZE);
    }
    if (key % 12 == 0 && box.getHeight() > 24.0)
    {
        addCenteredText(out, GeneralMidi::getNoteName(key),
                        PianoRollBox(box.getX(), box.getBottom() - 15.0, box.getWidth(), 12.0), DARK_TEXT,
                        SMALL_FONT_SIZE);
    }
}
