#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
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
constexpr double DoomTextureLumpPainter::ORIGIN_ARM;

java::ArrayList<java::String> DoomTextureLumpPainter::getLabels(const DoomTextureLump& texture)
{
    java::ArrayList<java::String> labels;
    labels.add(texture.getName());
    labels.add(java::String("Type: ") + texture.getKindName());
    labels.add(java::String::valueOf(texture.getWidth()) + " x " + java::String::valueOf(texture.getHeight()) +
               " pixels, " + java::String::valueOf(texture.getByteSize()) + " bytes");
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        addSpriteLabels(labels, texture);
        return labels;
    }
    if ( texture.getKind() == DoomTextureLump::HUD || texture.getKind() == DoomTextureLump::GUI ||
         texture.getKind() == DoomTextureLump::FONT ) {
        labels.add(getOffsetsLabel(texture));
    }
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

java::String DoomTextureLumpPainter::getOffsetsLabel(const DoomTextureLump& texture)
{
    return java::String("Offsets: left ") + java::String::valueOf(texture.getPicture().getLeftOffset()) + ", top " +
        java::String::valueOf(texture.getPicture().getTopOffset());
}

void DoomTextureLumpPainter::addSpriteLabels(java::ArrayList<java::String>& labels, const DoomTextureLump& texture)
{
    const java::String& name = texture.getName();
    if ( texture.getAnimationName().isEmpty() ) {
        labels.add(getOffsetsLabel(texture));
        return;
    }
    const java::String angle = name.charAt(5) == '0' ? java::String("every angle") :
        java::String("angle ") + name.charAt(5);
    java::String mirror;
    if ( name.length() >= 8 ) {
        if ( name.charAt(6) != name.charAt(4) ) {
            mirror = java::String("frame ") + name.charAt(6) + ", ";
        }
        mirror = mirror + "angle " + name.charAt(7) + " mirrored";
    }
    labels.add(java::String("Sprite ") + texture.getAnimationName() + ", frame " + name.charAt(4) + ", " + angle +
               (mirror.isEmpty() ? java::String("") : java::String(" and ") + mirror));
    labels.add(getOffsetsLabel(texture));
    if ( texture.isAnimated() ) {
        labels.add(java::String("Frame ") + java::String::valueOf(texture.getOwnFrame() + 1) + " of " +
                   java::String::valueOf(texture.getFrameCount()) + " of " + texture.getAnimationName() +
                   " from the angle " + java::String::valueOf(texture.getAngle()));
    }
}

java::ArrayList<java::String> DoomTextureLumpPainter::getAnimationLabels(const DoomTextureLump& texture, int frame)
{
    java::ArrayList<java::String> labels;
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        labels.add(java::String("Sprite ") + texture.getAnimationName() + " from the angle " +
                   java::String::valueOf(texture.getAngle()) + ": " +
                   java::String::valueOf(texture.getFrameCount()) + " frames of " +
                   java::String::valueOf(DoomPictureAnimationRangeUtil::TICS_PER_FRAME) + " tics");
        labels.add(java::String("Frame ") + texture.getFrameLetter(frame) + ": " + texture.getFrameName(frame) +
                   (texture.isFrameMirrored(frame) ? " mirrored" : ""));
        return labels;
    }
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
                                           const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    double width = 0.0;
    for ( int i = 0; i < labels.size(); i++ ) {
        width = java::Math::max(width, static_cast<double>(measurerRef->getTextWidth(labels.get(i), FONT_SIZE)));
    }
    return width;
}

int DoomTextureLumpPainter::getMiniWidth(const DoomTextureLump& texture,
                                         const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    return static_cast<int>(java::Math::ceil(java::Math::max(static_cast<double>(texture.getWidth()),
        widestLabel(getLabels(texture), measurerRef))));
}

int DoomTextureLumpPainter::getAnimationWidth(const DoomTextureLump& texture,
                                              const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    if ( !texture.isAnimated() ) {
        return 0;
    }
    double width = 0.0;
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        int bounds[4];
        getSpriteBounds(texture, bounds);
        width = bounds[2];
    }
    for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
        width = java::Math::max(width, java::Math::max(static_cast<double>(texture.getFrame(frame).getWidth()),
            widestLabel(getAnimationLabels(texture, frame), measurerRef)));
    }
    return static_cast<int>(java::Math::ceil(width));
}

void DoomTextureLumpPainter::getSpriteBounds(const DoomTextureLump& texture, int outBoundsRef[4])
{
    int left = 0;
    int right = 0;
    int top = 0;
    int bottom = 0;
    for ( int frame = 0; frame < texture.getFrameCount(); frame++ ) {
        const DoomPicture& picture = texture.getFrame(frame);
        left = java::Math::max(left, picture.getLeftOffset());
        right = java::Math::max(right, picture.getWidth() - picture.getLeftOffset());
        top = java::Math::max(top, picture.getTopOffset());
        bottom = java::Math::max(bottom, picture.getHeight() - picture.getTopOffset());
    }
    outBoundsRef[0] = left;
    outBoundsRef[1] = top;
    outBoundsRef[2] = left + right;
    outBoundsRef[3] = top + bottom;
}

int DoomTextureLumpPainter::getColumnWidth(const DoomTextureLump& texture,
                                           const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    return java::Math::max(getMiniWidth(texture, measurerRef), getAnimationWidth(texture, measurerRef));
}

int DoomTextureLumpPainter::getAnimationTop(const DoomTextureLump& texture)
{
    return MARGIN + getLabels(texture).size() * LINE_HEIGHT + texture.getHeight() + GAP;
}

int DoomTextureLumpPainter::getScale(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    int room[4];
    getRoom(texture, viewportWidth, viewportHeight, measurerRef, room);
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return 1;
    }
    const int scale = static_cast<int>(java::Math::floor(java::Math::min(
        static_cast<double>(room[2] - room[0]) / texture.getWidth(),
        static_cast<double>(room[3] - room[1]) / texture.getHeight())));
    return java::Math::max(1, scale);
}

void DoomTextureLumpPainter::getRoom(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurerRef, int outRoomRef[4])
{
    const int left = MARGIN;
    const int right = viewportWidth - MARGIN - getColumnWidth(texture, measurerRef) - GAP;
    const int bottom = viewportHeight - MARGIN - LINE_HEIGHT;
    outRoomRef[0] = left;
    outRoomRef[1] = MARGIN;
    outRoomRef[2] = java::Math::max(left, right);
    outRoomRef[3] = java::Math::max(static_cast<int>(MARGIN), bottom);
}

void DoomTextureLumpPainter::calculateRectangle(const DoomTextureLump& texture, int image, long long tic,
                                                int viewportWidth, int viewportHeight,
                                                const InputGizmo2DPainter::TextMeasurer* measurerRef,
                                                int outRectangleRef[4])
{
    const int width = texture.getWidth();
    const int height = texture.getHeight();
    const int right = viewportWidth - MARGIN;
    if ( image == MINI ) {
        const int top = MARGIN + getLabels(texture).size() * LINE_HEIGHT;
        outRectangleRef[0] = right - width;
        outRectangleRef[1] = top;
        outRectangleRef[2] = right;
        outRectangleRef[3] = top + height;
        return;
    }
    if ( image == ANIMATION && texture.getKind() == DoomTextureLump::SPRITE ) {
        const DoomPicture& picture = texture.getFrame(texture.getFrameAt(tic));
        int origin[2];
        getAnimationOrigin(texture, viewportWidth, origin);
        outRectangleRef[0] = origin[0] - picture.getLeftOffset();
        outRectangleRef[1] = origin[1] - picture.getTopOffset();
        outRectangleRef[2] = outRectangleRef[0] + picture.getWidth();
        outRectangleRef[3] = outRectangleRef[1] + picture.getHeight();
        return;
    }
    if ( image == ANIMATION ) {
        const int frameWidth = texture.getFrame(texture.getFrameAt(tic)).getWidth();
        const int frameHeight = texture.getFrame(texture.getFrameAt(tic)).getHeight();
        const int top = getAnimationTop(texture) + 2 * LINE_HEIGHT;
        outRectangleRef[0] = right - frameWidth;
        outRectangleRef[1] = top;
        outRectangleRef[2] = right;
        outRectangleRef[3] = top + frameHeight;
        return;
    }
    int room[4];
    getRoom(texture, viewportWidth, viewportHeight, measurerRef, room);
    const int scale = getScale(texture, viewportWidth, viewportHeight, measurerRef);
    const int left = static_cast<int>(java::Math::round(room[0] +
        java::Math::max(0, room[2] - room[0] - scale * width) / 2.0));
    const int top = static_cast<int>(java::Math::round(room[1] +
        java::Math::max(0, room[3] - room[1] - scale * height) / 2.0));
    outRectangleRef[0] = left;
    outRectangleRef[1] = top;
    outRectangleRef[2] = left + scale * width;
    outRectangleRef[3] = top + scale * height;
}

void DoomTextureLumpPainter::getAnimationOrigin(const DoomTextureLump& texture, int viewportWidth, int outOriginRef[2])
{
    int bounds[4];
    getSpriteBounds(texture, bounds);
    const int right = viewportWidth - MARGIN;
    outOriginRef[0] = right - bounds[2] + bounds[0];
    outOriginRef[1] = getAnimationTop(texture) + 2 * LINE_HEIGHT + bounds[1];
}

void DoomTextureLumpPainter::addOrigin(Gizmo2DDrawList* outRef, double x, double y)
{
    const ColorRgb cyan(0.0, 1.0, 1.0);
    outRef->addOverlayLine(x - ORIGIN_ARM, y, x + ORIGIN_ARM, y, cyan, FRAME_WIDTH);
    outRef->addOverlayLine(x, y - ORIGIN_ARM, x, y + ORIGIN_ARM, cyan, FRAME_WIDTH);
}

void DoomTextureLumpPainter::addLabel(Gizmo2DDrawList* outRef, const java::String& text, double x, double top,
                                      bool alignRight, const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const double width = measurerRef->getTextWidth(text, FONT_SIZE);
    const double left = alignRight ? x - width : x;
    outRef->addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, LINE_HEIGHT - 4.0, ColorRgb(0.0, 0.0, 0.0));
    outRef->addOverlayLabel(left + width / 2.0, top + LINE_HEIGHT / 2.0, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomTextureLumpPainter::addFrame(Gizmo2DDrawList* outRef, const int rRef[4])
{
    const ColorRgb white(1.0, 1.0, 1.0);
    const double d = FRAME_WIDTH / 2.0;
    outRef->addOverlayLine(rRef[0] - d, rRef[1] - d, rRef[2] + d, rRef[1] - d, white, FRAME_WIDTH);
    outRef->addOverlayLine(rRef[2] + d, rRef[1] - d, rRef[2] + d, rRef[3] + d, white, FRAME_WIDTH);
    outRef->addOverlayLine(rRef[2] + d, rRef[3] + d, rRef[0] - d, rRef[3] + d, white, FRAME_WIDTH);
    outRef->addOverlayLine(rRef[0] - d, rRef[3] + d, rRef[0] - d, rRef[1] - d, white, FRAME_WIDTH);
}

void DoomTextureLumpPainter::paint(Gizmo2DDrawList* outRef, const DoomTextureLump& texture, long long tic,
                                   int viewportWidth, int viewportHeight,
                                   const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const java::ArrayList<java::String> labels = getLabels(texture);
    for ( int i = 0; i < labels.size(); i++ ) {
        addLabel(outRef, labels.get(i), viewportWidth - MARGIN, MARGIN + i * LINE_HEIGHT, true, measurerRef);
    }
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return;
    }
    int mini[4];
    calculateRectangle(texture, MINI, tic, viewportWidth, viewportHeight, measurerRef, mini);
    addFrame(outRef, mini);
    int big[4];
    calculateRectangle(texture, BIG, tic, viewportWidth, viewportHeight, measurerRef, big);
    addFrame(outRef, big);
    const java::String scaleLabel = getScaleLabel(getScale(texture, viewportWidth, viewportHeight, measurerRef));
    const double scaleWidth = measurerRef->getTextWidth(scaleLabel, FONT_SIZE);
    addLabel(outRef, scaleLabel, (big[0] + big[2] - scaleWidth) / 2.0, big[3] + 4.0, false, measurerRef);
    const bool sprite = texture.getKind() == DoomTextureLump::SPRITE;
    if ( sprite ) {
        const int scale = getScale(texture, viewportWidth, viewportHeight, measurerRef);
        addOrigin(outRef, big[0] + scale * texture.getPicture().getLeftOffset(),
            big[1] + scale * texture.getPicture().getTopOffset());
    }
    if ( !texture.isAnimated() ) {
        return;
    }
    const int frame = texture.getFrameAt(tic);
    const java::ArrayList<java::String> animationLabels = getAnimationLabels(texture, frame);
    const int animationTop = getAnimationTop(texture);
    for ( int i = 0; i < animationLabels.size(); i++ ) {
        addLabel(outRef, animationLabels.get(i), viewportWidth - MARGIN, animationTop + i * LINE_HEIGHT, true,
            measurerRef);
    }
    if ( texture.getFrame(frame).getWidth() > 0 ) {
        int animation[4];
        calculateRectangle(texture, ANIMATION, tic, viewportWidth, viewportHeight, measurerRef, animation);
        addFrame(outRef, animation);
    }
    if ( sprite ) {
        int origin[2];
        getAnimationOrigin(texture, viewportWidth, origin);
        addOrigin(outRef, origin[0], origin[1]);
    }
}
