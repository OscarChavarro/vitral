package interiors.rules;

import java.io.Serial;
import java.util.List;

/** A command, or a file, that breaks a rule. The environment does not change */
public class InvalidCommandException extends RuntimeException
{
    @Serial private static final long serialVersionUID = 1L;

    private final Rule rule;
    private final String[] elements;

    /** @param elements ids of the elements that break the rule */
    public InvalidCommandException(Rule rule, String message, String... elements)
    {
        super(message);
        this.rule = rule;
        this.elements = elements.clone();
    }

    /** @param note who has to correct it, when that is not in the message */
    public InvalidCommandException withNote(String note)
    {
        return new InvalidCommandException(rule, getMessage() + " (" + note + ")", elements);
    }

    public Rule getRule()
    {
        return rule;
    }

    public List<String> getElements()
    {
        return List.of(elements);
    }
}
