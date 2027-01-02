package interiors.commands;

import interiors.model.HeadPlace;
import interiors.model.Microphone;
import interiors.model.MicrophoneSet;
import interiors.model.Orientation;
import interiors.model.Position;
import interiors.rules.Range;
import java.util.List;

/**
A set of two microphones, which are the ears of a head.

@param position the point between its ears
@param yaw where it looks to, in degrees from +X
*/
public record HeadAdd(Position position, Double yaw, String name) implements Command
{
    /** From the middle of the head to each ear */
    private static final double EAR_DISTANCE = 0.0875;
    private static final double QUARTER_TURN = 90.0;

    @Override
    public void apply(EnvironmentEditor editor)
    {
        Position place = Values.needed(position, "position");
        double angle = Values.or(yaw, 0.0);
        Range.ANGLE.check(angle, "The angle");
        String id = editor.newId("set");
        List<String> ears = List.of(
            addEar(editor, place, "Left ear", angle + QUARTER_TURN),
            addEar(editor, place, "Right ear", angle - QUARTER_TURN));
        editor.put(new MicrophoneSet(id, editor.nameOr(name, "Head"), ears,
            new HeadPlace(place, Orientation.FRONT.turned(angle))));
    }

    private static String addEar(EnvironmentEditor editor, Position head, String name, double angle)
    {
        Microphone ear = new Microphone(editor.newId("microphone"), name,
            head.plus(EAR_DISTANCE, 0.0, 0.0).turnedAround(head, angle), Orientation.FRONT.turned(angle));
        editor.put(ear);
        return ear.id();
    }
}
