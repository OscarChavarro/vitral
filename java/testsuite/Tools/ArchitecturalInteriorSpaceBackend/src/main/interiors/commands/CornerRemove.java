package interiors.commands;

import interiors.model.Corner;
import interiors.model.Corridor;
import interiors.model.Space;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;
import java.util.ArrayList;
import java.util.List;

/** Joins the two walls that meet in a corner */
public record CornerRemove(String element, int corner) implements Command
{
    @Override
    public void apply(EnvironmentEditor editor)
    {
        Space space = editor.get(element, Space.class, "a room nor a corridor");
        List<Corner> corners = new ArrayList<>(space.corners());
        corners.remove(Corners.indexOf(space, corner));
        if ( corners.size() < (space instanceof Corridor ? 2 : 3) ) {
            throw new InvalidCommandException(Rule.OUT_OF_RANGE, element + " needs all its corners", element);
        }
        editor.reshape(space, space.withCorners(corners, space.nextCorner()));
    }
}
