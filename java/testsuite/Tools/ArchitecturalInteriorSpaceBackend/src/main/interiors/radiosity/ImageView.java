package interiors.radiosity;

import interiors.model.Position;

/**
From where an image is taken.

@param target the point in the middle of the image
@param fieldOfView angle of the shorter side of the image, in degrees
@param width in pixels, as `height`
*/
public record ImageView(Position position, Position target, double fieldOfView, int width, int height)
{
    private static final double SMALLEST_SLOPE = 1.0e-3;

    /** @return where the image has its upper side: north, for who looks down */
    Position up()
    {
        double distance = Math.hypot(target.x() - position.x(), target.y() - position.y());
        boolean isVertical = distance < SMALLEST_SLOPE * Math.abs(target.z() - position.z());
        return isVertical ? new Position(0.0, 1.0, 0.0) : new Position(0.0, 0.0, 1.0);
    }
}
