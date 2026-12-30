package vsdk.toolkit.render.jogl;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.render.MatrixAxesPainter;
import vsdk.toolkit.render.gizmo.Gizmo3DDrawList;

public class Jogl4MatrixRenderer extends Jogl4Renderer {

    public static Matrix4x4d importJOGL(GL4 gl, int matrixId)
    {
        double[] Mgl = new double[16];
        double[][] data = new double[4][4];

        int row;
        int column;
        int pos;

        gl.glGetDoublev(matrixId, Mgl, 0);
        for ( pos = 0, column = 0; column < 4; column++ ) {
            for ( row = 0; row < 4; row++, pos++ ) {
                data[row][column] = Mgl[pos];
            }
        }
        return Matrix4x4d.copyOf(data);
    }

    public static float[] activate(GL4 gl, Matrix4x4d A)
    {
        return toColumnMajorFloatArray(A);
    }

    public static float[] toColumnMajorFloatArray(Matrix4x4d A)
    {
        float[] out = new float[16];
        int pos = 0;

        for ( int column = 0; column < 4; column++ ) {
            for ( int row = 0; row < 4; row++ ) {
                out[pos++] = (float)A.get(row, column);
            }
        }

        return out;
    }

    public static void draw(GL4 gl, Matrix4x4d A)
    {
        draw(gl, Matrix4x4d.identityMatrix(), A);
    }

    /**
    Draws the axes of a matrix (see `MatrixAxesPainter`).
    @param gl OpenGL context
    @param modelViewProjection matrix that takes them to clip space
    @param A the matrix
    */
    public static void draw(GL4 gl, Matrix4x4d modelViewProjection, Matrix4x4d A)
    {
        Gizmo3DDrawList lines = new Gizmo3DDrawList();

        MatrixAxesPainter.paint(lines, A);
        Jogl4LineRenderer.drawLineList(gl, modelViewProjection, lines);
    }

    static void release(GL4 gl)
    {
        Jogl4LineRenderer.release(gl);
    }
}
