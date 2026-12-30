package vsdk.toolkit.render.jogl;

// JOGL classes
import com.jogamp.opengl.GL2;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.render.MatrixAxesPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;
import vsdk.toolkit.render.jogl.gizmo.Jogl2Gizmo3DDrawListRenderer;

/**
This class is meant to support rendering operations in the JOGL API from
vitral internal representation of a matrix containing an homogeneous
coordinates geometrical transformation represented in the 
`vsdk.toolkit.common.Matrix4x4d` class.
 */
public class Jogl2MatrixRenderer extends Jogl2Renderer {

    /**
    matrixId must be one of the internal JOGL/OpenGL variable names associated
    with matrices, like GL2.GL_PROJECTION_MATRIX or GL2.GL_MODELVIEW_MATRIX
    */
    public static Matrix4x4d importJOGL(GL2 gl, int matrixId) {
        double Mgl[] = new double[16];
        double[][] data = new double[4][4];

        int row, column, pos;

        gl.glGetDoublev(matrixId, Mgl, 0);
        for ( pos = 0, column = 0; column < 4; column++ ) {
            for ( row = 0; row < 4; row++, pos++ ) {
                data[row][column] = Mgl[pos];
            }
        }
        return Matrix4x4d.copyOf(data);
    }

    /**
    This method accumulates the matrix represented in `A` in the currently
    selected matrix stack inside the JOGL state machine.
    @param gl
    @param A
    */
    public static void activate(GL2 gl, Matrix4x4d A)
    {
        double Mgl[] = new double[16];
        int row, column, pos;

        for ( pos = 0, column = 0; column < 4; column++ ) {
            for ( row = 0; row < 4; row++, pos++ ) {
                Mgl[pos] = A.get(row, column);
            }
        }

        gl.glMultMatrixd(Mgl, 0);
    }

    /**
    This method is designed to provide a 3D graphical representation of
    a transformation matrix, in terms of 3 vectors. The vectors are drawn
    in the order `i'`, `j'`, `k'`, with corresponding colors red, green
    and blue, and each vector is represented as an arrow. If the matrix
    `A` is an identity matrix, then the vectors correspond to the
    orthogonal i, j, k vectors. If `A` is any orthogonal rotation matrix,
    the vectors drawn will correspond to a reference frame of unit vectors.
    In a similar fashion, the transformation components of the matrix
    will determine the center of the represented reference frame, and
    the scale components will change its state. The 3d graphical 
    representation of the reference frame determined by the `A` matrix
    will reflect any inconsistent state, as null vectors or non-ortogonal
    vectors, by making different red marks.

    THIS METHOD WILL BE CHANGED TO ALLOW CUSTOMIZATION
    */
    /**
    Draws the axes of a matrix (see `MatrixAxesPainter`) with the current
    matrices of OpenGL.
    @param gl OpenGL context
    @param A the matrix
    */
    public static void draw(GL2 gl, Matrix4x4d A)
    {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        MatrixAxesPainter.paint(lines, A);
        Jogl2Gizmo3DDrawListRenderer.drawWithCurrentMatrices(gl, lines);
    }
    
}
