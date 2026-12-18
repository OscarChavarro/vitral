#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

constexpr int DoomTextureLumpPainter::MINI;
constexpr int DoomTextureLumpPainter::BIG;
constexpr int DoomTextureLumpPainter::ANIMATION;
constexpr int DoomTextureLumpPainter::MARGIN;
constexpr int DoomTextureLumpPainter::GAP;
constexpr int DoomTextureLumpPainter::FONT_SIZE;
constexpr int DoomTextureLumpPainter::LINE_HEIGHT;
constexpr double DoomTextureLumpPainter::FRAME_WIDTH;

java::ArrayList<java::String> DoomTextureLumpPainter::getLabels(const DoomTextureLump& texture)
{
    java::ArrayList<java::String> labels;
    labels.add(texture.getName());
    labels.add(java::String("Type: ") + texture.getKindName());
    labels.add(java::String::valueOf(texture.getWidth()) + " x " + java::String::valueOf(texture.getHeight()) +
               " pixels, " + java::String::valueOf(texture.getByteSize()) + " bytes");
    if ( texture.isAnimated() ) {
        labels.add(java::String("Frame ") + java::String::valueOf(texture.getOwnFrame() + 1) + " of " +
                   java::String::valueOf(texture.getFrameCount()) + " of the animation " +
                   texture.getAnimationName());
        const java::String wallTexture = texture.getFrameTexture(texture.getOwnFrame());
        if ( !wallTexture.isEmpty() ) {
            labels.add(java::String("Patch of the wall texture ") + wallTexture);
        }
    }
    return labels;
}

java::ArrayList<java::String> DoomTextureLumpPainter::getAnimationLabels(const DoomTextureLump& texture, int frame)
{
    java::ArrayList<java::String> labels;
    labels.add(java::String("Animation ") + texture.getAnimationName() + ": " +
               java::String::valueOf(texture.getFrameCount()) + " frames of " +
               java::String::valueOf(DoomPictureAnimationRangeUtil::TICS_PER_FRAME) + " tics");
    const java::String wallTexture = texture.getFrameTexture(frame);
    labels.add(java::String("Frame ") + java::String::valueOf(frame + 1) + ": " + texture.getFrameName(frame) +
               (wallTexture.isEmpty() ? java::String("") : java::String(" of ") + wallTexture));
    return labels;
}

java::String DoomTextureLumpPainter::getScaleLabel(int scale)
{
    return java::String("Scale ") + java::String::valueOf(scale) + ":1";
}

double DoomTextureLumpPainter::widestLabel(const java::ArrayList<java::String>& labels,
                                           const InputGizmo2DPainter::TextMeasurer* measurer)
{
    double width = 0.0;
    for ( int i = 0; i < labels.size(); i++ ) {
        width = java::Math::max(width, static_cast<double>(measurer->getTextWidth(labels.get(i), FONT_SIZE)));
    }
    return width;
}

int DoomTextureLumpPainter::getMiniWidth(const DoomTextureLump& texture,
                                         const InputGizmo2DPainter::TextMeasurer* measurer)
{
    return static_cast<int>(java::Math::ceil(java::Math::max(static_cast<double>(texture.getWidth()),
        widestLabel(getLabels(texture), measurer))));
}

int DoomTextureLumpPainter::getAnimationWidth(const DoomTextureLump& texture,
                                              const InputGizmo2DPainter::TextMeasurer* measurer)
{
    if ( !texture.isAnimated() ) {
        return 0;
    }
    double width = 0.0;
    for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
        width = java::Math::max(width, java::Math::max(static_cast<double>(texture.getFrame(frame).getWidth()),
            widestLabel(getAnimationLabels(texture, frame), measurer)));
    }
    return static_cast<int>(java::Math::ceil(width));
}

int DoomTextureLumpPainter::getColumnWidth(const DoomTextureLump& texture,
                                           const InputGizmo2DPainter::TextMeasurer* measurer)
{
    return java::Math::max(getMiniWidth(texture, measurer), getAnimationWidth(texture, measurer));
}

int DoomTextureLumpPainter::getAnimationTop(const DoomTextureLump& texture)
{
    return MARGIN + getLabels(texture).size() * LINE_HEIGHT + texture.getHeight() + GAP;
}

int DoomTextureLumpPainter::getScale(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurer)
{
    int room[4];
    getRoom(texture, viewportWidth, viewportHeight, measurer, room);
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return 1;
    }
    const int scale = static_cast<int>(java::Math::floor(java::Math::min(
        static_cast<double>(room[2] - room[0]) / texture.getWidth(),
        static_cast<double>(room[3] - room[1]) / texture.getHeight())));
    return java::Math::max(1, scale);
}

void DoomTextureLumpPainter::getRoom(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurer, int outRoom[4])
{
    const int left = MARGIN;
    const int right = viewportWidth - MARGIN - getColumnWidth(texture, measurer) - GAP;
    const int bottom = viewportHeight - MARGIN - LINE_HEIGHT;
    outRoom[0] = left;
    outRoom[1] = MARGIN;
    outRoom[2] = java::Math::max(left, right);
    outRoom[3] = java::Math::max(static_cast<int>(MARGIN), bottom);
}

void DoomTextureLumpPainter::calculateRectangle(const DoomTextureLump& texture, int image, long long tic,
                                                int viewportWidth, int viewportHeight,
                                                const InputGizmo2DPainter::TextMeasurer* measurer,
                                                int outRectangle[4])
{
    const int width = texture.getWidth();
    const int height = texture.getHeight();
    const int right = viewportWidth - MARGIN;
    if ( image == MINI ) {
        const int top = MARGIN + getLabels(texture).size() * LINE_HEIGHT;
        outRectangle[0] = right - width;
        outRectangle[1] = top;
        outRectangle[2] = right;
        outRectangle[3] = top + height;
        return;
    }
    if ( image == ANIMATION ) {
        const int frameWidth = texture.getFrame(texture.getFrameAt(tic)).getWidth();
        const int frameHeight = texture.getFrame(texture.getFrameAt(tic)).getHeight();
        const int top = getAnimationTop(texture) + 2 * LINE_HEIGHT;
        outRectangle[0] = right - frameWidth;
        outRectangle[1] = top;
        outRectangle[2] = right;
        outRectangle[3] = top + frameHeight;
        return;
    }
    int room[4];
    getRoom(texture, viewportWidth, viewportHeight, measurer, room);
    const int scale = getScale(texture, viewportWidth, viewportHeight, measurer);
    const int left = static_cast<int>(java::Math::round(room[0] +
        java::Math::max(0, room[2] - room[0] - scale * width) / 2.0));
    const int top = static_cast<int>(java::Math::round(room[1] +
        java::Math::max(0, room[3] - room[1] - scale * height) / 2.0));
    outRectangle[0] = left;
    outRectangle[1] = top;
    outRectangle[2] = left + scale * width;
    outRectangle[3] = top + scale * height;
}

void DoomTextureLumpPainter::addLabel(Gizmo2DDrawList* out, const java::String& text, double x, double top,
                                      bool alignRight, const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const double width = measurer->getTextWidth(text, FONT_SIZE);
    const double left = alignRight ? x - width : x;
    out->addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, LINE_HEIGHT - 4.0, ColorRgb(0.0, 0.0, 0.0));
    out->addOverlayLabel(left + width / 2.0, top + LINE_HEIGHT / 2.0, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomTextureLumpPainter::addFrame(Gizmo2DDrawList* out, const int r[4])
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double d = FRAME_WIDTH / 2.0;
    out->addOverlayLine(r[0] - d, r[1] - d, r[2] + d, r[1] - d, white, FRAME_WIDTH);
    out->addOverlayLine(r[2] + d, r[1] - d, r[2] + d, r[3] + d, white, FRAME_WIDTH);
    out->addOverlayLine(r[2] + d, r[3] + d, r[0] - d, r[3] + d, white, FRAME_WIDTH);
    out->addOverlayLine(r[0] - d, r[3] + d, r[0] - d, r[1] - d, white, FRAME_WIDTH);
}

void DoomTextureLumpPainter::paint(Gizmo2DDrawList* out, const DoomTextureLump& texture, long long tic,
                                   int viewportWidth, int viewportHeight,
                                   const InputGizmo2DPainter::TextMeasurer* measurer)
{
    const java::ArrayList<java::String> labels = getLabels(texture);
    for ( int i = 0; i < labels.size(); i++ ) {
        addLabel(out, labels.get(i), viewportWidth - MARGIN, MARGIN + i * LINE_HEIGHT, true, measurer);
    }
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return;
    }
    int mini[4];
    calculateRectangle(texture, MINI, tic, viewportWidth, viewportHeight, measurer, mini);
    addFrame(out, mini);
    int big[4];
    calculateRectangle(texture, BIG, tic, viewportWidth, viewportHeight, measurer, big);
    addFrame(out, big);
    const java::String scaleLabel = getScaleLabel(getScale(texture, viewportWidth, viewportHeight, measurer));
    const double scaleWidth = measurer->getTextWidth(scaleLabel, FONT_SIZE);
    addLabel(out, scaleLabel, (big[0] + big[2] - scaleWidth) / 2.0, big[3] + 4.0, false, measurer);
    if ( !texture.isAnimated() ) {
        return;
    }
    const int frame = texture.getFrameAt(tic);
    const java::ArrayList<java::String> animationLabels = getAnimationLabels(texture, frame);
    const int animationTop = getAnimationTop(texture);
    for ( int i = 0; i < animationLabels.size(); i++ ) {
        addLabel(out, animationLabels.get(i), viewportWidth - MARGIN, animationTop + i * LINE_HEIGHT, true,
            measurer);
    }
    if ( texture.getFrame(frame).getWidth() > 0 ) {
        int animation[4];
        calculateRectangle(texture, ANIMATION, tic, viewportWidth, viewportHeight, measurer, animation);
        addFrame(out, animation);
    }
}
