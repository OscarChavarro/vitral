package interiors.commands;

import interiors.model.Space;
import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;

final class Corners
{
    private Corners()
    {
    }

    static int indexOf(Space space, int corner)
    {
        for ( int i = 0; i < space.corners().size(); i++ ) {
            if ( space.corners().get(i).id() == corner ) {
                return i;
            }
        }
        throw new InvalidCommandException(Rule.UNKNOWN_ELEMENT,
            space.id() + " has no corner " + corner, space.id());
    }
}
