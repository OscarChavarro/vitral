package interiors.mgf;

/**
What a file of MGF has.

@param lights the ones that give light: an environment without them can be written, and is dark
*/
public record MgfExport(int faces, int materials, int lights)
{
}
