package vsdk.toolkit.render.globalIllumination.galerkin.hierarchicalModel;

import vsdk.toolkit.common.color.ColorRgbCell;

/**
Operations over contiguous arrays of colors (Galerkin basis coefficients).
Single-color arithmetic lives in ColorRgb. Java: the arrays are views over
colour cells (ColorRgbCell), and the C++ `dest + first` pointer offset is the
first index argument.
*/
public final class ColorRgbMath {
    private ColorRgbMath() {
    }

    /// BORROW: `destRef`, `srcRef`: valid during the call.
    public static void arrayCopy(ColorRgbCell[] destRef, ColorRgbCell[] srcRef, int count) {
        for ( int i = 0; i < count; i++ ) {
            destRef[i].set(srcRef[i]);
        }
    }

    /// BORROW: `destRef`, `srcRef`: valid during the call.
    public static void arrayAdd(ColorRgbCell[] destRef, ColorRgbCell[] srcRef, int count) {
        for ( int i = 0; i < count; i++ ) {
            destRef[i].set(destRef[i].add(srcRef[i]));
        }
    }

    /// BORROW: `destRef`: valid during the call.
    public static void arrayClear(ColorRgbCell[] destRef, int count) {
        arrayClear(destRef, 0, count);
    }

    /// BORROW: `destRef`: valid during the call.
    public static void arrayClear(ColorRgbCell[] destRef, int first, int count) {
        for ( int i = 0; i < count; i++ ) {
            destRef[first + i].clear();
        }
    }
}
