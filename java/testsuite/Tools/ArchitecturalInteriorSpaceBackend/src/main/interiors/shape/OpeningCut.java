package interiors.shape;

import java.util.List;

/**
A part of an opening, which is air.

@param spaces the ones that it touches, or the one of its wall when it touches none
*/
record OpeningCut(String opening, List<String> spaces, Prism prism)
{
}
