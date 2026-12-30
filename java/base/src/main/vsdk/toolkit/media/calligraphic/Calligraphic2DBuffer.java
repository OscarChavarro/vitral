package vsdk.toolkit.media.calligraphic;
import java.io.Serial;

import vsdk.toolkit.common.dataStructures.ArrayListOfDoubles;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.media.MediaEntity;

/**
The Calligraphic2DBuffer class represents a set of elements suitable for a
vector graphics device, like calligraphic CRT, vectorized postscript
and conventional/legacy pen-plotters.

This class is to calligraphic devices like the Image class is to raster
devices.

The nature of this class is structurally 2D, so must not be treated as a
Geometry as doesn't live in 3D space. Nevertheless, could be use as an
argument or modifier for 3D Geometry, in the same way an Image could be
used as a map (i.e. texture or colormap, depthmap, bumpmap, etc).

This class doen' t impose any interpretation on coordinates, but it is
suggested that internal double coordinates be mapped to the range 
<-1, -1, -1> to <1, 1, 1>.
*/
public class Calligraphic2DBuffer extends MediaEntity {
    @Serial private static final long serialVersionUID = 20060502L;

    private ArrayListOfDoubles lineData;

    public Calligraphic2DBuffer()
    {
        lineData = new ArrayListOfDoubles(80000); // 10000 lines
    }

    /**
    Creates an empty buffer with room for the given number of lines before
    it grows, for the many small buffers of a computation split in parts
    (the default one reserves room for 10000 lines).
    @param initialNumberOfLines lines the buffer holds before growing
    */
    public Calligraphic2DBuffer(int initialNumberOfLines)
    {
        lineData = new ArrayListOfDoubles(8 * Math.max(1, initialNumberOfLines));
    }

    /**
    Erases all of internal calligraphy contents
    */
    public void init()
    {
        lineData.clean();
    }

    /**
    Adds a 2D line to the calligraphic buffer. Note that z components in
    Vector coordinates are discarged.
    */
    public void add2DLine(Vector3Dd p0, Vector3Dd p1) {
        add2DLine(p0.x(), p0.y(), p1.x(), p1.y());
    }

    /**
    Adds a 2D line to the calligraphic buffer.
    */
    public void add2DLine(double x0, double y0, double x1, double y1) {
        lineData.add(x0);
        lineData.add(y0);
        lineData.add(x1);
        lineData.add(y1);
        lineData.add(0);  // R
        lineData.add(0);  // G
        lineData.add(0);  // B
        lineData.add(1.0); // Width
    }

    public Vector3Dd[] get2DLine(int i)
    {
        Vector3Dd outP0 = new Vector3Dd(lineData.get(8*i), lineData.get(8*i+1), 0.0);
        Vector3Dd outP1 = new Vector3Dd(lineData.get(8*i+2), lineData.get(8*i+3), 0.0);
        return new Vector3Dd[] { outP0, outP1 };
    }

    public int getNumLines()
    {
        return lineData.size()/8;
    }

    /**
    Adds, after the lines of this buffer, the lines of another one, in their
    order and with their values.
    @param other buffer whose lines are copied (it is not modified)
    */
    public void append(Calligraphic2DBuffer other)
    {
        int i;
        int n = other.lineData.size();

        for ( i = 0; i < n; i++ ) {
            lineData.add(other.lineData.get(i));
        }
    }

}
