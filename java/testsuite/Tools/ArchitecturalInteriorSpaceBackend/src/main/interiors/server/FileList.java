package interiors.server;

import interiors.access.Visitor;
import interiors.store.DerivedFile;
import java.util.List;

/** The files that were made from an environment */
record FileList(String name, List<DerivedFile> files)
{
    static FileList of(Visitor visitor, String name)
    {
        // An environment that does not exist is a problem, and not an empty list
        visitor.workspace().getState(name);
        return new FileList(name, visitor.files().list(name));
    }
}
