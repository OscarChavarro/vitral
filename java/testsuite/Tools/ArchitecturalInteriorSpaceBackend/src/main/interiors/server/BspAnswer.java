package interiors.server;

import interiors.acoustics.BspExport;
import interiors.store.DerivedFile;

/** A space that was divided, what it has, and the time that it took */
record BspAnswer(String name, DerivedFile file, BspExport content, long milliseconds)
{
}
