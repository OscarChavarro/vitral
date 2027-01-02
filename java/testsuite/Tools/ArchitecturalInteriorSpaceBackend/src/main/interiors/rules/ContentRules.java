package interiors.rules;

import interiors.model.Element;
import interiors.model.Environment;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Orientation;
import interiors.model.Paint;
import interiors.model.Position;
import interiors.model.SoundSource;
import interiors.model.Surface;
import interiors.model.SurfacedElement;
import interiors.model.WallPoint;
import interiors.planar.Point;
import interiors.planar.Polygons;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/** What is in the spaces: furniture, lights, sound and paint */
public final class ContentRules
{
    private ContentRules()
    {
    }

    static void check(Environment environment)
    {
        for ( Element element : environment.elements() ) {
            if ( element instanceof SoundSource source ) {
                checkPosition(source.position(), source.id());
                checkOrientation(source.orientation(), source.id());
                checkSound(source);
            }
            else if ( element instanceof Microphone microphone ) {
                checkPosition(microphone.position(), microphone.id());
                checkOrientation(microphone.orientation(), microphone.id());
            }
            else if ( element instanceof Paint paint ) {
                checkPaint(environment, paint);
            }
        }
        checkSets(environment);
        FurnitureRules.check(environment);
        LightRules.check(environment);
    }

    /** The file may not be there: the folder of sounds is not of the environment */
    private static void checkSound(SoundSource source)
    {
        if ( source.sound() != null && !SoundPath.isRight(source.sound()) ) {
            throw new InvalidCommandException(Rule.MALFORMED, "The sound of " + source.id() +
                " is not a path inside the folder of sounds, with a character for each byte", source.id());
        }
    }

    private static void checkPaint(Environment environment, Paint paint)
    {
        String id = paint.id();
        SurfacedElement element = environment.find(paint.element(), SurfacedElement.class).orElseThrow(
            () -> new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
                id + " is on " + paint.element() + ", which has no surfaces", id));
        Surface surface = element.findSurface(paint.surface()).filter(Surface::isWall).orElseThrow(
            () -> new InvalidCommandException(Rule.UNKNOWN_SURFACE,
                paint.element() + " has no wall " + paint.surface() + " to paint", id, paint.element()));
        for ( WallPoint point : paint.polygon() ) {
            Range.COORDINATE.check(point.distance(), "A corner of " + id, id);
            Range.COORDINATE.check(point.height(), "A corner of " + id, id);
        }
        if ( !Polygons.isSimple(outlineOf(paint)) ) {
            throw new InvalidCommandException(Rule.OUTLINE_NOT_SIMPLE,
                "The outline of " + id + " crosses or touches itself", id);
        }
        if ( !isSeen(paint, surface) ) {
            throw new InvalidCommandException(Rule.PAINT_OUTSIDE_WALL,
                id + " is out of " + surface.name() + " of " + element.id(), id, element.id());
        }
    }

    /** @return whether some part of the paint is in its wall */
    public static boolean isSeen(Paint paint, Surface surface)
    {
        List<Point> wall = List.of(new Point(0.0, 0.0), new Point(surface.length(), 0.0),
            new Point(surface.length(), surface.height()), new Point(0.0, surface.height()));
        return Polygons.distance(wall, outlineOf(paint)) == 0.0;
    }

    private static List<Point> outlineOf(Paint paint)
    {
        return paint.polygon().stream().map(point -> new Point(point.distance(), point.height())).toList();
    }

    private static void checkSets(Environment environment)
    {
        Set<String> members = new HashSet<>();
        for ( MicrophoneSet set : environment.list(MicrophoneSet.class) ) {
            String id = set.id();
            if ( set.head() != null ) {
                checkPosition(set.head().position(), id);
                checkOrientation(set.head().orientation(), id);
            }
            for ( String member : set.members() ) {
                if ( environment.find(member, Microphone.class).isEmpty() ) {
                    throw new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
                        id + " has " + member + ", which is not a microphone", id);
                }
                if ( !members.add(member) ) {
                    throw new InvalidCommandException(Rule.DUPLICATED_ID,
                        member + " is in two sets, or twice in one", id, member);
                }
            }
        }
    }

    static void checkPosition(Position position, String id)
    {
        EnvironmentRules.checkPresent(position, "position", id);
        Range.COORDINATE.check(position.x(), "The position of " + id, id);
        Range.COORDINATE.check(position.y(), "The position of " + id, id);
        Range.NOT_NEGATIVE.check(position.z(), "The height over the floor of " + id, id);
    }

    private static void checkOrientation(Orientation orientation, String id)
    {
        EnvironmentRules.checkPresent(orientation, "orientation", id);
        Range.ANGLE.check(orientation.yaw(), "The angle of " + id, id);
        Range.ANGLE.check(orientation.pitch(), "The angle of " + id, id);
        Range.ANGLE.check(orientation.roll(), "The angle of " + id, id);
    }
}
