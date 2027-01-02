package interiors.shape;

import java.io.Serial;
import java.util.List;

/** A building whose solid cannot be made, as one with two rooms that touch only along an edge */
public class ShellException extends RuntimeException
{
    @Serial private static final long serialVersionUID = 1L;

    private final List<String> elements;

    /** @param elements who causes it, or may cause it */
    public ShellException(String message, List<String> elements, Throwable cause)
    {
        super(message, cause);
        this.elements = List.copyOf(elements);
    }

    public List<String> getElements()
    {
        return elements;
    }
}
