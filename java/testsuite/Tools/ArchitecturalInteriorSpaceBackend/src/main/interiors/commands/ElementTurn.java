package interiors.commands;

import interiors.catalog.FurniturePlace;
import interiors.model.Element;
import interiors.model.Furniture;
import interiors.model.HeadPlace;
import interiors.model.Light;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Orientation;
import interiors.model.PlacedElement;
import interiors.model.Position;
import interiors.model.SoundSource;
import interiors.model.Turn;
import interiors.planar.Grid;
import interiors.rules.InvalidCommandException;
import interiors.rules.Range;
import interiors.rules.Rule;
import java.util.List;

/**
Turns an element around its place, or a set of microphones as one body.

@param angle in degrees, counterclockwise for who sees the axis come
@param axis its direction; the vertical one by default. Only sources, microphones and their sets turn around others
*/
public record ElementTurn(String element, double angle, Position axis) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Range.ANGLE.check(angle, "The angle", element);
        Element turned = editor.get(element);
        checkAxis(turned);
        if ( turned instanceof Furniture furniture ) {
            turnFurniture(editor, furniture);
        }
        else if ( axis != null && turned instanceof SoundSource source ) {
            editor.put(source.withOrientation(Turn.around(axis, angle).applyTo(source.orientation())));
        }
        else if ( axis != null && turned instanceof Microphone microphone ) {
            editor.put(microphone.withOrientation(Turn.around(axis, angle).applyTo(microphone.orientation())));
        }
        else if ( turned instanceof PlacedElement placed && placed.position() != null ) {
            editor.put(placed.turned(angle));
        }
        else if ( turned instanceof MicrophoneSet set ) {
            turnSet(editor, set);
        }
        else {
            throw new InvalidCommandException(Rule.WRONG_KIND, element + " does not turn", element);
        }
    }

    private void checkAxis(Element turned)
    {
        if ( axis == null ) {
            return;
        }
        Range.COORDINATE.check(axis.x(), "The axis", element);
        Range.COORDINATE.check(axis.y(), "The axis", element);
        Range.COORDINATE.check(axis.z(), "The axis", element);
        if ( Math.sqrt(axis.x() * axis.x() + axis.y() * axis.y() + axis.z() * axis.z()) < Grid.TOLERANCE ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE, "The axis has no direction", element);
        }
        if ( !(turned instanceof SoundSource || turned instanceof Microphone || turned instanceof MicrophoneSet) ) {
            throw new InvalidCommandException(
                Rule.WRONG_KIND, element + " turns only around a vertical axis", element);
        }
    }

    private void turnFurniture(EnvironmentEditor editor, Furniture furniture)
    {
        if ( furniture.findKind().filter(kind -> kind.place() == FurniturePlace.WALL).isPresent() ) {
            throw new InvalidCommandException(Rule.WRONG_KIND, element + " looks where its wall does", element);
        }
        List<Light> lamps = editor.listLampsOn(furniture);
        editor.put(furniture.turned(angle));
        lamps.forEach(lamp -> editor.put(lamp.turned(angle)
            .withPosition(lamp.position().turnedAround(furniture.position(), angle))));
    }

    private void turnSet(EnvironmentEditor editor, MicrophoneSet set)
    {
        List<Microphone> members = set.members().stream()
            .map(member -> editor.get(member, Microphone.class, "a microphone")).toList();
        Position center = set.head() != null ? set.head().position() : middleOf(members);
        Turn turn = axis == null ? null : Turn.around(axis, angle);
        for ( Microphone member : members ) {
            editor.put(turn == null ?
                member.turned(angle).withPosition(member.position().turnedAround(center, angle)) :
                member.withOrientation(turn.applyTo(member.orientation()))
                    .withPosition(turn.applyTo(member.position(), center)));
        }
        if ( set.head() != null ) {
            Orientation front = set.head().orientation();
            editor.put(set.withHead(new HeadPlace(center, turn == null ? front.turned(angle) : turn.applyTo(front))));
        }
    }

    private static Position middleOf(List<Microphone> members)
    {
        return new Position(
            members.stream().mapToDouble(member -> member.position().x()).average().orElse(0.0),
            members.stream().mapToDouble(member -> member.position().y()).average().orElse(0.0),
            members.stream().mapToDouble(member -> member.position().z()).average().orElse(0.0));
    }
}
