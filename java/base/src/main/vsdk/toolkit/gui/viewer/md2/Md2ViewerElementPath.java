package vsdk.toolkit.gui.viewer.md2;

import java.util.ArrayList;
import java.util.List;
import java.util.regex.Matcher;
import java.util.regex.Pattern;

import vsdk.toolkit.environment.geometry.surface.Md2Mesh;

/**
The element paths an MD2 viewer understands (see `GuiViewerController`):

<pre>
| Path (prefix)                                                                      | Selection |
|------------------------------------------------------------------------------------|---|
| `md2`                                                                              | the whole model (nothing to highlight) |
| `md2.triangles.triangle[k]`, `md2.triangles[k]`                                    | triangle k |
| `md2.triangles.triangle[k].vertexIndices.<any>[j]`, `...texCoordIndices.<any>[j]` | triangle k, corner j |
| `md2.glCommands.glCommand[k]`, `md2.glCommands[k]`                                 | OpenGL command k, in the order of the file |
</pre>

A path that goes deeper than a triangle or a command selects that triangle or
command; any other path selects nothing.
*/
public final class Md2ViewerElementPath
{
    public static final String ROOT = "md2";

    private static final Pattern SEGMENT =
        Pattern.compile("^([A-Za-z_]\\w*)(?:\\[(\\d+)\\])?$");
    private static final List<String> CORNER_ARRAYS =
        List.of("vertexIndices", "texCoordIndices");

    /** A name and the index after it, -1 when it has none. */
    private static final class Segment
    {
        private final String name;
        private final int index;

        private Segment(String name, int index)
        {
            this.name = name;
            this.index = index;
        }
    }

    /** The index of an element and the segments after it. */
    private static final class Element
    {
        private final int index;
        private final List<Segment> rest;

        private Element(int index, List<Segment> rest)
        {
            this.index = index;
            this.rest = rest;
        }
    }

    private Md2ViewerElementPath()
    {
    }

    /** True for the path of the whole model. */
    public static boolean isRoot(String elementName)
    {
        return ROOT.equals(elementName);
    }

    /**
    @param elementName an element path
    @param type the type of the element given by the host
    @param mesh the model, to check the indices
    @return the selection the path names, or null when it names nothing the
    viewer can show
    */
    public static Md2ViewerSelection parse(String elementName, String type,
        Md2Mesh mesh)
    {
        List<Segment> segments = segments(elementName);
        if ( segments == null || segments.size() < 2 ||
             !segments.get(0).name.equals(ROOT) ) {
            return null;
        }
        Element element = element(segments, "triangles", "triangle");
        if ( element != null ) {
            if ( element.index >= mesh.getNumTriangles() ||
                 mesh.getTriangles() == null ) {
                return null;
            }
            int corner = corner(element.rest);
            return new Md2ViewerSelection(Md2ViewerSelectionKind.TRIANGLE,
                element.index, corner, elementName, type);
        }
        Element command = element(segments, "glCommands", "glCommand");
        if ( command != null && command.index < mesh.getGlCmdIsStrip().size() ) {
            return selection(Md2ViewerSelectionKind.GL_COMMAND,
                command.index, elementName, type);
        }
        return null;
    }

    private static Md2ViewerSelection selection(Md2ViewerSelectionKind kind,
        int index, String elementName, String type)
    {
        return new Md2ViewerSelection(kind, index, -1, elementName, type);
    }

    private static List<Segment> segments(String elementName)
    {
        if ( elementName == null ) {
            return null;
        }
        List<Segment> segments = new ArrayList<>();
        for ( String text : elementName.split("\\.", -1) ) {
            Matcher match = SEGMENT.matcher(text);
            if ( !match.matches() ) {
                return null;
            }
            segments.add(new Segment(match.group(1),
                match.group(2) == null ? -1 : indexOf(match.group(2))));
        }
        return segments;
    }

    /** The value of the digits; one larger than any index when it overflows. */
    private static int indexOf(String digits)
    {
        try {
            return Integer.parseInt(digits);
        }
        catch ( NumberFormatException e ) {
            return Integer.MAX_VALUE;
        }
    }

    /**
    The index of `md2.<list>.<element>[k]` or `md2.<list>[k]`, and the
    segments after it.
    */
    private static Element element(List<Segment> segments, String list,
        String element)
    {
        Segment first = segments.get(1);
        if ( !first.name.equals(list) ) {
            return null;
        }
        if ( first.index >= 0 ) {
            return new Element(first.index,
                segments.subList(2, segments.size()));
        }
        Segment second = segments.size() > 2 ? segments.get(2) : null;
        if ( second == null || !second.name.equals(element) ||
             second.index < 0 ) {
            return null;
        }
        return new Element(second.index, segments.subList(3, segments.size()));
    }

    private static int corner(List<Segment> rest)
    {
        Segment array = rest.isEmpty() ? null : rest.get(0);
        if ( array == null || !CORNER_ARRAYS.contains(array.name) ) {
            return -1;
        }
        int index = array.index >= 0 ? array.index :
            (rest.size() > 1 ? rest.get(1).index : -1);
        return index >= 0 && index < 3 ? index : -1;
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
