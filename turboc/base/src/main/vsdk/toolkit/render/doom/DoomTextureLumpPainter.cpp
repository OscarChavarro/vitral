#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomTextureLumpPainter::FRAME_WIDTH = 2.0;

ArrayList<String> DoomTextureLumpPainter::getLabels(const DoomTextureLump& texture)
{
    ArrayList<String> labels;
    String kind("Type: ");
    String size(String::valueOf(texture.getWidth()));

    labels.add(texture.getName());
    kind += texture.getKindName();
    labels.add(kind);
    size += " x ";
    size += String::valueOf(texture.getHeight());
    size += " pixels, ";
    size += String::valueOf(texture.getByteSize());
    size += " bytes";
    labels.add(size);
    if ( texture.isAnimated() ) {
        String frame("Frame ");
        frame += String::valueOf(texture.getOwnFrame() + 1);
        frame += " of ";
        frame += String::valueOf(texture.getFrameCount());
        frame += " of the animation ";
        frame += texture.getAnimationName();
        labels.add(frame);
        const String wallTexture = texture.getFrameTexture(texture.getOwnFrame());
        if ( !wallTexture.isEmpty() ) {
            String patch("Patch of the wall texture ");
            patch += wallTexture;
            labels.add(patch);
        }
    }
    return labels;
}

ArrayList<String> DoomTextureLumpPainter::getAnimationLabels(const DoomTextureLump& texture, long frame)
{
    ArrayList<String> labels;
    String animation("Animation ");
    String shown("Frame ");
    const String wallTexture = texture.getFrameTexture(frame);

    animation += texture.getAnimationName();
    animation += ": ";
    animation += String::valueOf(texture.getFrameCount());
    animation += " frames of ";
    animation += String::valueOf((long)DoomPictureAnimationRange::TICS_PER_FRAME);
    animation += " tics";
    labels.add(animation);
    shown += String::valueOf(frame + 1);
    shown += ": ";
    shown += texture.getFrameName(frame);
    if ( !wallTexture.isEmpty() ) {
        shown += " of ";
        shown += wallTexture;
    }
    labels.add(shown);
    return labels;
}

String DoomTextureLumpPainter::getScaleLabel(long scale)
{
    String label("Scale ");

    label += String::valueOf(scale);
    label += ":1";
    return label;
}

double DoomTextureLumpPainter::widestLabel(const ArrayList<String>& labels,
                                           const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double width = 0.0;
    long i;

    for ( i = 0; i < labels.size(); i++ ) {
        width = Math::max(width, (double)measurer->getTextWidth(labels.get(i), FONT_SIZE));
    }
    return width;
}

long DoomTextureLumpPainter::getMiniWidth(const DoomTextureLump& texture,
                                          const InputGizmo2DPainter::TextMeasurer* measurer)
{
    return (long)Math::ceil(Math::max((double)texture.getWidth(), widestLabel(getLabels(texture), measurer)));
}

long DoomTextureLumpPainter::getAnimationWidth(const DoomTextureLump& texture,
                                               const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double width = 0.0;
    long frame;

    if ( !texture.isAnimated() ) {
        return 0;
    }
    for ( frame = 0; frame < texture.getFrameCount(); frame++ ) {
        width = Math::max(width, Math::max((double)texture.getFrame(frame).getWidth(),
            widestLabel(getAnimationLabels(texture, frame), measurer)));
    }
    return (long)Math::ceil(width);
}

long DoomTextureLumpPainter::getColumnWidth(const DoomTextureLump& texture,
                                            const InputGizmo2DPainter::TextMeasurer* measurer)
{
    return Math::max(getMiniWidth(texture, measurer), getAnimationWidth(texture, measurer));
}

long DoomTextureLumpPainter::getAnimationTop(const DoomTextureLump& texture)
{
    return MARGIN + getLabels(texture).size() * LINE_HEIGHT + texture.getHeight() + GAP;
}

long DoomTextureLumpPainter::getScale(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                      const InputGizmo2DPainter::TextMeasurer* measurer)
{
    long room[4];
    long scale;

    getRoom(texture, viewportWidth, viewportHeight, measurer, room);
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return 1;
    }
    scale = (long)Math::floor(Math::min((double)(room[2] - room[0]) / texture.getWidth(),
        (double)(room[3] - room[1]) / texture.getHeight()));
    return Math::max(1L, scale);
}

void DoomTextureLumpPainter::getRoom(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurer, long outRoom[4])
{
    const long left = MARGIN;
    const long right = viewportWidth - MARGIN - getColumnWidth(texture, measurer) - GAP;
    const long bottom = (long)viewportHeight - MARGIN - LINE_HEIGHT;

    outRoom[0] = left;
    outRoom[1] = MARGIN;
    outRoom[2] = Math::max(left, right);
    outRoom[3] = Math::max((long)MARGIN, bottom);
}

void DoomTextureLumpPainter::calculateRectangle(const DoomTextureLump& texture, int image, long tic,
                                                int viewportWidth, int viewportHeight,
                                                const InputGizmo2DPainter::TextMeasurer* measurer,
                                                long outRectangle[4])
{
    const long width = texture.getWidth();
    const long height = texture.getHeight();
    const long right = (long)viewportWidth - MARGIN;
    long room[4];
    long scale;
    long left;
    long top;

    if ( image == MINI ) {
        top = MARGIN + getLabels(texture).size() * LINE_HEIGHT;
        outRectangle[0] = right - width;
        outRectangle[1] = top;
        outRectangle[2] = right;
        outRectangle[3] = top + height;
        return;
    }
    if ( image == ANIMATION ) {
        const DoomPicture& frame = texture.getFrame(texture.getFrameAt(tic));
        top = getAnimationTop(texture) + 2 * LINE_HEIGHT;
        outRectangle[0] = right - frame.getWidth();
        outRectangle[1] = top;
        outRectangle[2] = right;
        outRectangle[3] = top + frame.getHeight();
        return;
    }
    getRoom(texture, viewportWidth, viewportHeight, measurer, room);
    scale = getScale(texture, viewportWidth, viewportHeight, measurer);
    left = Math::round(room[0] + Math::max(0L, room[2] - room[0] - scale * width) / 2.0);
    top = Math::round(room[1] + Math::max(0L, room[3] - room[1] - scale * height) / 2.0);
    outRectangle[0] = left;
    outRectangle[1] = top;
    outRectangle[2] = left + scale * width;
    outRectangle[3] = top + scale * height;
}

void DoomTextureLumpPainter::addLabel(Gizmo2DDrawList* out, const String& text, double x, double top,
                                      BOOLEAN alignRight, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const double width = measurer->getTextWidth(text, FONT_SIZE);
    double left = x;

    if ( alignRight ) {
        left = x - width;
    }
    out->addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, LINE_HEIGHT - 4.0, ColorRgb(0.0, 0.0, 0.0));
    out->addOverlayLabel(left + width / 2.0, top + LINE_HEIGHT / 2.0, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomTextureLumpPainter::addFrame(Gizmo2DDrawList* out, const long r[4])
{
    const double d = FRAME_WIDTH / 2.0;
    const ColorRgb white(1.0, 1.0, 1.0);

    out->addOverlayLine(r[0] - d, r[1] - d, r[2] + d, r[1] - d, white, FRAME_WIDTH);
    out->addOverlayLine(r[2] + d, r[1] - d, r[2] + d, r[3] + d, white, FRAME_WIDTH);
    out->addOverlayLine(r[2] + d, r[3] + d, r[0] - d, r[3] + d, white, FRAME_WIDTH);
    out->addOverlayLine(r[0] - d, r[3] + d, r[0] - d, r[1] - d, white, FRAME_WIDTH);
}

void DoomTextureLumpPainter::paint(Gizmo2DDrawList* out, const DoomTextureLump& texture, long tic,
                                   int viewportWidth, int viewportHeight,
                                   const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const ArrayList<String> labels = getLabels(texture);
    long mini[4];
    long big[4];
    long animation[4];
    long frame;
    long i;

    for ( i = 0; i < labels.size(); i++ ) {
        addLabel(out, labels.get(i), viewportWidth - MARGIN, MARGIN + i * LINE_HEIGHT, TRUE, measurer);
    }
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return;
    }
    calculateRectangle(texture, MINI, tic, viewportWidth, viewportHeight, measurer, mini);
    addFrame(out, mini);
    calculateRectangle(texture, BIG, tic, viewportWidth, viewportHeight, measurer, big);
    addFrame(out, big);
    const String scaleLabel = getScaleLabel(getScale(texture, viewportWidth, viewportHeight, measurer));
    const double scaleWidth = measurer->getTextWidth(scaleLabel, FONT_SIZE);
    addLabel(out, scaleLabel, (big[0] + big[2] - scaleWidth) / 2.0, big[3] + 4.0, FALSE, measurer);
    if ( !texture.isAnimated() ) {
        return;
    }
    frame = texture.getFrameAt(tic);
    const ArrayList<String> animationLabels = getAnimationLabels(texture, frame);
    const long animationTop = getAnimationTop(texture);
    for ( i = 0; i < animationLabels.size(); i++ ) {
        addLabel(out, animationLabels.get(i), viewportWidth - MARGIN, animationTop + i * LINE_HEIGHT, TRUE,
            measurer);
    }
    if ( texture.getFrame(frame).getWidth() > 0 ) {
        calculateRectangle(texture, ANIMATION, tic, viewportWidth, viewportHeight, measurer, animation);
        addFrame(out, animation);
    }
}
