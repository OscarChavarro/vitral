package interiors.store;

import java.util.List;

/**
@param revision the one without a solid
@param elements who causes it, or may cause it
@param isUndone whether its command is undone. It cannot be when the file was already so
*/
public record MeshFailure(String name, long revision, String message, List<String> elements, boolean isUndone)
{
}
