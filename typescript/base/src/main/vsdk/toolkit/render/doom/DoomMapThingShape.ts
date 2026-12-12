/**
Port of the Java enum `vsdk.toolkit.render.doom.DoomMapThingShape`, with string members as the rest of the
TypeScript edition does for the Java enums.

The outline of the block that stands for a thing of a map of the Doom engine (DoomMapThingPainter), seen from
above: an arrow that points where the thing faces, a star of six points, a cross, a diamond, a square, an octagon
or a triangle
*/
export enum DoomMapThingShape {
    ARROW = "ARROW",
    STAR = "STAR",
    CROSS = "CROSS",
    DIAMOND = "DIAMOND",
    SQUARE = "SQUARE",
    OCTAGON = "OCTAGON",
    TRIANGLE = "TRIANGLE",
}
