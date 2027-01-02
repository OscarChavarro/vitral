package interiors.commands;

import interiors.rules.InvalidCommandException;
import interiors.rules.Rule;

/** The values of a command that can be missing */
final class Values
{
    private Values()
    {
    }

    static <T> T or(T value, T usual)
    {
        return value != null ? value : usual;
    }

    static <T> T needed(T value, String label)
    {
        if ( value == null ) {
            throw new InvalidCommandException(Rule.MALFORMED, "The command has no " + label);
        }
        return value;
    }
}
