package interiors.server;

import interiors.access.Visitor;
import interiors.store.DerivedFile;
import interiors.store.EnvironmentEntry;
import java.util.List;

record EnvironmentList(List<Item> environments)
{
    /**
    @param modified when its description was saved, in ISO 8601
    @param files the ones that were made from it
    */
    record Item(String name, String modified, List<DerivedFile> files)
    {
    }

    static EnvironmentList of(Visitor visitor)
    {
        return new EnvironmentList(visitor.workspace().list().stream().map(entry -> itemOf(entry, visitor)).toList());
    }

    private static Item itemOf(EnvironmentEntry entry, Visitor visitor)
    {
        return new Item(entry.name(), entry.modified(), visitor.files().list(entry.name()));
    }
}
