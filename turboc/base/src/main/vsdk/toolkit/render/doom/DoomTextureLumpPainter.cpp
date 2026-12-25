#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/render/doom/DoomTextureLumpPainter.h"

#include "java/lang/Math.h"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/doom/DoomPicture.h"
#include "vsdk/toolkit/media/doom/DoomPictureAnimationRange.h"
#include "vsdk/toolkit/media/doom/DoomTextureLump.h"
#include "vsdk/toolkit/render/gizmo/Gizmo2DDrawList.h"

const double DoomTextureLumpPainter::FRAME_WIDTH = 2.0;
const double DoomTextureLumpPainter::ORIGIN_ARM = 8.0;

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
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        addSpriteLabels(labels, texture);
        return labels;
    }
    if ( texture.getKind() == DoomTextureLump::HUD || texture.getKind() == DoomTextureLump::GUI ||
         texture.getKind() == DoomTextureLump::FONT ) {
        labels.add(getOffsetsLabel(texture));
    }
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

String DoomTextureLumpPainter::getOffsetsLabel(const DoomTextureLump& texture)
{
    String label("Offsets: left ");

    label += String::valueOf(texture.getPicture().getLeftOffset());
    label += ", top ";
    label += String::valueOf(texture.getPicture().getTopOffset());
    return label;
}

void DoomTextureLumpPainter::addSpriteLabels(ArrayList<String>& labels, const DoomTextureLump& texture)
{
    const String& name = texture.getName();
    String sprite("Sprite ");

    if ( texture.getAnimationName().isEmpty() ) {
        labels.add(getOffsetsLabel(texture));
        return;
    }
    sprite += texture.getAnimationName();
    sprite += ", frame ";
    sprite += name.substring(4, 5);
    if ( name.charAt(5) == '0' ) {
        sprite += ", every angle";
    }
    else {
        sprite += ", angle ";
        sprite += name.substring(5, 6);
    }
    if ( name.length() >= 8 ) {
        sprite += " and ";
        if ( name.charAt(6) != name.charAt(4) ) {
            sprite += "frame ";
            sprite += name.substring(6, 7);
            sprite += ", ";
        }
        sprite += "angle ";
        sprite += name.substring(7, 8);
        sprite += " mirrored";
    }
    labels.add(sprite);
    labels.add(getOffsetsLabel(texture));
    if ( texture.isAnimated() ) {
        String frame("Frame ");
        frame += String::valueOf(texture.getOwnFrame() + 1);
        frame += " of ";
        frame += String::valueOf(texture.getFrameCount());
        frame += " of ";
        frame += texture.getAnimationName();
        frame += " from the angle ";
        frame += String::valueOf(texture.getAngle());
        labels.add(frame);
    }
}

ArrayList<String> DoomTextureLumpPainter::getAnimationLabels(const DoomTextureLump& texture, long frame)
{
    ArrayList<String> labels;
    String animation("Animation ");
    String shown("Frame ");
    const String wallTexture = texture.getFrameTexture(frame);

    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        animation = "Sprite ";
    }
    animation += texture.getAnimationName();
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        animation += " from the angle ";
        animation += String::valueOf(texture.getAngle());
    }
    animation += ": ";
    animation += String::valueOf(texture.getFrameCount());
    animation += " frames of ";
    animation += String::valueOf((long)DoomPictureAnimationRange::TICS_PER_FRAME);
    animation += " tics";
    labels.add(animation);
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        shown += texture.getFrameLetter(frame);
        shown += ": ";
        shown += texture.getFrameName(frame);
        if ( texture.isFrameMirrored(frame) ) {
            shown += " mirrored";
        }
        labels.add(shown);
        return labels;
    }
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
                                           const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    double width = 0.0;
    long i;

    for ( i = 0; i < labels.size(); i++ ) {
        width = Math::max(width, (double)measurerRef->getTextWidth(labels.get(i), FONT_SIZE));
    }
    return width;
}

long DoomTextureLumpPainter::getMiniWidth(const DoomTextureLump& texture,
                                          const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    return (long)Math::ceil(Math::max((double)texture.getWidth(), widestLabel(getLabels(texture), measurerRef)));
}

long DoomTextureLumpPainter::getAnimationWidth(const DoomTextureLump& texture,
                                               const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    double width = 0.0;
    long frame;

    if ( !texture.isAnimated() ) {
        return 0;
    }
    if ( texture.getKind() == DoomTextureLump::SPRITE ) {
        long bounds[4];
        getSpriteBounds(texture, bounds);
        width = (double)bounds[2];
    }
    for ( frame = 0; frame < texture.getFrameCount(); frame++ ) {
        width = Math::max(width, Math::max((double)texture.getFrame(frame).getWidth(),
            widestLabel(getAnimationLabels(texture, frame), measurerRef)));
    }
    return (long)Math::ceil(width);
}

void DoomTextureLumpPainter::getSpriteBounds(const DoomTextureLump& texture, long outBoundsRef[4])
{
    long left = 0;
    long right = 0;
    long top = 0;
    long bottom = 0;
    long frame;

    for ( frame = 0; frame < texture.getFrameCount(); frame++ ) {
        const DoomPicture& picture = texture.getFrame(frame);
        left = Math::max(left, picture.getLeftOffset());
        right = Math::max(right, picture.getWidth() - picture.getLeftOffset());
        top = Math::max(top, picture.getTopOffset());
        bottom = Math::max(bottom, picture.getHeight() - picture.getTopOffset());
    }
    outBoundsRef[0] = left;
    outBoundsRef[1] = top;
    outBoundsRef[2] = left + right;
    outBoundsRef[3] = top + bottom;
}

long DoomTextureLumpPainter::getColumnWidth(const DoomTextureLump& texture,
                                            const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    return Math::max(getMiniWidth(texture, measurerRef), getAnimationWidth(texture, measurerRef));
}

long DoomTextureLumpPainter::getAnimationTop(const DoomTextureLump& texture)
{
    return MARGIN + getLabels(texture).size() * LINE_HEIGHT + texture.getHeight() + GAP;
}

long DoomTextureLumpPainter::getScale(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                      const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    long room[4];
    long scale;

    getRoom(texture, viewportWidth, viewportHeight, measurerRef, room);
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return 1;
    }
    scale = (long)Math::floor(Math::min((double)(room[2] - room[0]) / texture.getWidth(),
        (double)(room[3] - room[1]) / texture.getHeight()));
    return Math::max(1L, scale);
}

void DoomTextureLumpPainter::getRoom(const DoomTextureLump& texture, int viewportWidth, int viewportHeight,
                                     const InputGizmo2DPainter::TextMeasurer* measurerRef, long outRoomRef[4])
{
    const long left = MARGIN;
    const long right = viewportWidth - MARGIN - getColumnWidth(texture, measurerRef) - GAP;
    const long bottom = (long)viewportHeight - MARGIN - LINE_HEIGHT;

    outRoomRef[0] = left;
    outRoomRef[1] = MARGIN;
    outRoomRef[2] = Math::max(left, right);
    outRoomRef[3] = Math::max((long)MARGIN, bottom);
}

void DoomTextureLumpPainter::calculateRectangle(const DoomTextureLump& texture, int image, long tic,
                                                int viewportWidth, int viewportHeight,
                                                const InputGizmo2DPainter::TextMeasurer* measurerRef,
                                                long outRectangleRef[4])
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
        outRectangleRef[0] = right - width;
        outRectangleRef[1] = top;
        outRectangleRef[2] = right;
        outRectangleRef[3] = top + height;
        return;
    }
    if ( image == ANIMATION && texture.getKind() == DoomTextureLump::SPRITE ) {
        const DoomPicture& picture = texture.getFrame(texture.getFrameAt(tic));
        long origin[2];
        getAnimationOrigin(texture, viewportWidth, origin);
        outRectangleRef[0] = origin[0] - picture.getLeftOffset();
        outRectangleRef[1] = origin[1] - picture.getTopOffset();
        outRectangleRef[2] = outRectangleRef[0] + picture.getWidth();
        outRectangleRef[3] = outRectangleRef[1] + picture.getHeight();
        return;
    }
    if ( image == ANIMATION ) {
        const DoomPicture& frame = texture.getFrame(texture.getFrameAt(tic));
        top = getAnimationTop(texture) + 2 * LINE_HEIGHT;
        outRectangleRef[0] = right - frame.getWidth();
        outRectangleRef[1] = top;
        outRectangleRef[2] = right;
        outRectangleRef[3] = top + frame.getHeight();
        return;
    }
    getRoom(texture, viewportWidth, viewportHeight, measurerRef, room);
    scale = getScale(texture, viewportWidth, viewportHeight, measurerRef);
    left = Math::round(room[0] + Math::max(0L, room[2] - room[0] - scale * width) / 2.0);
    top = Math::round(room[1] + Math::max(0L, room[3] - room[1] - scale * height) / 2.0);
    outRectangleRef[0] = left;
    outRectangleRef[1] = top;
    outRectangleRef[2] = left + scale * width;
    outRectangleRef[3] = top + scale * height;
}

void DoomTextureLumpPainter::getAnimationOrigin(const DoomTextureLump& texture, int viewportWidth, long outOriginRef[2])
{
    const long right = (long)viewportWidth - MARGIN;
    long bounds[4];

    getSpriteBounds(texture, bounds);
    outOriginRef[0] = right - bounds[2] + bounds[0];
    outOriginRef[1] = getAnimationTop(texture) + 2 * LINE_HEIGHT + bounds[1];
}

void DoomTextureLumpPainter::addOrigin(Gizmo2DDrawList* outRef, double x, double y)
{
    const ColorRgb cyan(0.0, 1.0, 1.0);

    outRef->addOverlayLine(x - ORIGIN_ARM, y, x + ORIGIN_ARM, y, cyan, FRAME_WIDTH);
    outRef->addOverlayLine(x, y - ORIGIN_ARM, x, y + ORIGIN_ARM, cyan, FRAME_WIDTH);
}

void DoomTextureLumpPainter::addLabel(Gizmo2DDrawList* outRef, const String& text, double x, double top,
                                      BOOLEAN alignRight, const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const double width = measurerRef->getTextWidth(text, FONT_SIZE);
    double left = x;

    if ( alignRight ) {
        left = x - width;
    }
    outRef->addOverlayRectangle(left - 4.0, top + 2.0, width + 8.0, LINE_HEIGHT - 4.0, ColorRgb(0.0, 0.0, 0.0));
    outRef->addOverlayLabel(left + width / 2.0, top + LINE_HEIGHT / 2.0, text, ColorRgb(1.0, 1.0, 1.0), FONT_SIZE,
        Gizmo2DDrawList::Alignment::CENTER);
}

void DoomTextureLumpPainter::addFrame(Gizmo2DDrawList* outRef, const long rRef[4])
{
    const double d = FRAME_WIDTH / 2.0;
    const ColorRgb white(1.0, 1.0, 1.0);

    outRef->addOverlayLine(rRef[0] - d, rRef[1] - d, rRef[2] + d, rRef[1] - d, white, FRAME_WIDTH);
    outRef->addOverlayLine(rRef[2] + d, rRef[1] - d, rRef[2] + d, rRef[3] + d, white, FRAME_WIDTH);
    outRef->addOverlayLine(rRef[2] + d, rRef[3] + d, rRef[0] - d, rRef[3] + d, white, FRAME_WIDTH);
    outRef->addOverlayLine(rRef[0] - d, rRef[3] + d, rRef[0] - d, rRef[1] - d, white, FRAME_WIDTH);
}

void DoomTextureLumpPainter::paint(Gizmo2DDrawList* outRef, const DoomTextureLump& texture, long tic,
                                   int viewportWidth, int viewportHeight,
                                   const InputGizmo2DPainter::TextMeasurer* measurerRef)
{
    const ArrayList<String> labels = getLabels(texture);
    const BOOLEAN sprite = texture.getKind() == DoomTextureLump::SPRITE;
    long mini[4];
    long big[4];
    long animation[4];
    long frame;
    long i;

    for ( i = 0; i < labels.size(); i++ ) {
        addLabel(outRef, labels.get(i), viewportWidth - MARGIN, MARGIN + i * LINE_HEIGHT, TRUE, measurerRef);
    }
    if ( texture.getWidth() <= 0 || texture.getHeight() <= 0 ) {
        return;
    }
    calculateRectangle(texture, MINI, tic, viewportWidth, viewportHeight, measurerRef, mini);
    addFrame(outRef, mini);
    calculateRectangle(texture, BIG, tic, viewportWidth, viewportHeight, measurerRef, big);
    addFrame(outRef, big);
    const String scaleLabel = getScaleLabel(getScale(texture, viewportWidth, viewportHeight, measurerRef));
    const double scaleWidth = measurerRef->getTextWidth(scaleLabel, FONT_SIZE);
    addLabel(outRef, scaleLabel, (big[0] + big[2] - scaleWidth) / 2.0, big[3] + 4.0, FALSE, measurerRef);
    if ( sprite ) {
        const long scale = getScale(texture, viewportWidth, viewportHeight, measurerRef);
        addOrigin(outRef, (double)(big[0] + scale * texture.getPicture().getLeftOffset()),
            (double)(big[1] + scale * texture.getPicture().getTopOffset()));
    }
    if ( !texture.isAnimated() ) {
        return;
    }
    frame = texture.getFrameAt(tic);
    const ArrayList<String> animationLabels = getAnimationLabels(texture, frame);
    const long animationTop = getAnimationTop(texture);
    for ( i = 0; i < animationLabels.size(); i++ ) {
        addLabel(outRef, animationLabels.get(i), viewportWidth - MARGIN, animationTop + i * LINE_HEIGHT, TRUE,
            measurerRef);
    }
    if ( texture.getFrame(frame).getWidth() > 0 ) {
        calculateRectangle(texture, ANIMATION, tic, viewportWidth, viewportHeight, measurerRef, animation);
        addFrame(outRef, animation);
    }
    if ( sprite ) {
        long origin[2];
        getAnimationOrigin(texture, viewportWidth, origin);
        addOrigin(outRef, (double)origin[0], (double)origin[1]);
    }
}
