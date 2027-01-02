package interiors.server;

import interiors.mgf.MgfExport;
import interiors.store.DerivedFile;

/** A model that was made, and what it has */
record ExportAnswer(String name, DerivedFile file, MgfExport content)
{
}
