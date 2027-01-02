package interiors.commands;

import java.util.List;

import interiors.model.Element;
import interiors.model.Furniture;
import interiors.model.HeadPlace;
import interiors.model.Light;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Partition;
import interiors.model.PlacedElement;
import interiors.model.Position;
import interiors.model.Space;
import interiors.planar.Grid;
import interiors.rules.InvalidCommandException;
import interiors.rules.Range;
import interiors.rules.Rule;


/**
Moves an element. A room or a corridor goes with what it has inside, a piece of furniture with its lamps, and a set
with its microphones. A piece of a wall goes to the nearest one.

@param snap whether the building and the furniture stay in the grid, and near walls become one; true by default
@param join whether a space can overlap others, and be one with them
*/
public record ElementMove(
    String element,
    double offsetX,
    double offsetY,
    double offsetZ,
    Boolean snap,
    Boolean join) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Range.COORDINATE.check(offsetX, "The movement", element);
        Range.COORDINATE.check(offsetY, "The movement", element);
        Range.COORDINATE.check(offsetZ, "The movement", element);
        Element moved = editor.get(element);
        double gridX = Values.or(snap, true) ? Grid.snapped(offsetX) : offsetX;
        double gridY = Values.or(snap, true) ? Grid.snapped(offsetY) : offsetY;
        if ( moved instanceof Space space ) {
            moveSpace(editor, space, gridX, gridY);
        }
        else if ( moved instanceof Partition partition ) {
            editor.put(partition.movedBy(gridX, gridY));
        }
        else if ( moved instanceof Furniture furniture ) {
            moveFurniture(editor, furniture, offsetZ);
        }
        else if ( moved instanceof PlacedElement placed && placed.position() != null ) {
            editor.put(placed.withPosition(placed.position().plus(offsetX, offsetY, offsetZ)));
        }
        else if ( moved instanceof MicrophoneSet set ) {
            for ( String member : set.members() ) {
                movePlace(editor, editor.get(member, Microphone.class, "a microphone"), offsetX, offsetY, offsetZ);
            }
            moveHead(editor, set, offsetX, offsetY, offsetZ);
        }
        else {
            throw new InvalidCommandException(Rule.WRONG_KIND,
                element + " is in a wall: its place is changed with element_update", element);
        }
    }

    /** With the lamps that are on it */
    private void moveFurniture(EnvironmentEditor editor, Furniture furniture, double distanceZ)
    {
        List<Light> lamps = editor.listLampsOn(furniture);
        Furniture after = FurniturePlacement.placed(editor.current(),
            furniture.withPosition(furniture.position().plus(offsetX, offsetY, distanceZ)), Values.or(snap, true));
        editor.put(after);
        Position start = furniture.position();
        Position end = after.position();
        for ( Light lamp : lamps ) {
            editor.put(lamp.turned(after.yaw() - furniture.yaw()).withPosition(
                lamp.position().turnedAround(start, after.yaw() - furniture.yaw())
                    .plus(end.x() - start.x(), end.y() - start.y(), 0.0)));
        }
    }

    private void moveSpace(EnvironmentEditor editor, Space space, double gridX, double gridY)
    {
        Space after = SpacePlacement.placed(
            editor, space.movedBy(gridX, gridY), Values.or(snap, true), Values.or(join, false));
        double totalX = after.corners().get(0).x() - space.corners().get(0).x();
        double totalY = after.corners().get(0).y() - space.corners().get(0).y();
        editor.put(after);
        for ( Element content : editor.current().elements() ) {
            if ( content instanceof Partition partition && partition.space().equals(element) ) {
                editor.put(partition.movedBy(totalX, totalY));
            }
            else if ( content instanceof PlacedElement placed &&
                      EnvironmentEditor.isInside(space, placed.position()) ) {
                movePlace(editor, placed, totalX, totalY, 0.0);
            }
            else if ( content instanceof MicrophoneSet set && set.head() != null &&
                      EnvironmentEditor.isInside(space, set.head().position()) ) {
                moveHead(editor, set, totalX, totalY, 0.0);
            }
        }
    }

    private static void movePlace(
        EnvironmentEditor editor, PlacedElement placed, double distanceX, double distanceY, double distanceZ)
    {
        editor.put(placed.withPosition(placed.position().plus(distanceX, distanceY, distanceZ)));
    }

    private static void moveHead(
        EnvironmentEditor editor, MicrophoneSet set, double distanceX, double distanceY, double distanceZ)
    {
        if ( set.head() != null ) {
            editor.put(set.withHead(new HeadPlace(
                set.head().position().plus(distanceX, distanceY, distanceZ), set.head().orientation())));
        }
    }
}
