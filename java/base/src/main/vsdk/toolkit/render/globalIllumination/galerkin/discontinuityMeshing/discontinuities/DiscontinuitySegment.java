package vsdk.toolkit.render.globalIllumination.galerkin.discontinuityMeshing.discontinuities;

import vsdk.toolkit.mathCore.linealAlgebra.Vector2Dd;

/**
A discontinuity segment on a patch, in the frame of the patch
(doc/discontinuityMeshing.md, "Discontinuity location"): a contact line
(D0, [BAUM1991]) or the trace of a VE or EV event of a source
([LISC1992]). It records its source polygon and level (none for D0) and
what generated it: the source vertex of a VE event, the occluder patch of an
EV event, the touching patch of a D0 line. Immutable (the ends are never
modified in place).
*/
public final class DiscontinuitySegment {
    public enum Type {
        D0,
        VE,
        EV
    }

    private final Vector2Dd start;
    private final Vector2Dd end;
    private final Type type;
    private final int level;
    private final int source;
    private final int generator;

    public DiscontinuitySegment() {
        start = new Vector2Dd();
        end = new Vector2Dd();
        type = Type.D0;
        level = 0;
        source = -1;
        generator = -1;
    }

    public DiscontinuitySegment(
        Vector2Dd inStart,
        Vector2Dd inEnd,
        Type inType,
        int inLevel,
        int inSource,
        int inGenerator) {
        start = inStart;
        end = inEnd;
        type = inType;
        level = inLevel;
        source = inSource;
        generator = inGenerator;
    }

    public Vector2Dd getStart() {
        return start;
    }

    public Vector2Dd getEnd() {
        return end;
    }

    public Type getType() {
        return type;
    }

    public int getLevel() {
        return level;
    }

    public int getSource() {
        return source;
    }

    public int getGenerator() {
        return generator;
    }

    /** The same segment with other end points */
    public DiscontinuitySegment withEnds(Vector2Dd newStart, Vector2Dd newEnd) {
        return new DiscontinuitySegment(newStart, newEnd, type, level, source, generator);
    }

    /** Canonical order: type, level, source, generator, then the coordinates of the ends */
    public int compareTo(DiscontinuitySegment other) {
        final int[] keys = {type.ordinal() - other.type.ordinal(), level - other.level,
            source - other.source, generator - other.generator};
        for ( int i = 0; i < 4; i++ ) {
            if ( keys[i] != 0 ) {
                return keys[i] < 0 ? -1 : 1;
            }
        }
        final double[] coordinates = {start.x() - other.start.x(), start.y() - other.start.y(),
            end.x() - other.end.x(), end.y() - other.end.y()};
        for ( int i = 0; i < 4; i++ ) {
            if ( coordinates[i] != 0.0 ) {
                return coordinates[i] < 0.0 ? -1 : 1;
            }
        }
        return 0;
    }
}
