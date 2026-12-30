package vsdk.toolkit.render.jogl;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.common.color.ColorRgb;
import vsdk.toolkit.mathCore.linealAlgebra.Matrix4x4d;
import vsdk.toolkit.mathCore.linealAlgebra.Vector3Dd;
import vsdk.toolkit.mathCore.linealAlgebra.Vector4Dd;

/**
Setters of the uniform variables of the shader programs of the GL4
renderers. A uniform that the program does not have (because the compiler
removed it, or the shader does not declare it) is ignored.
*/
public final class Jogl4ShaderUniforms
{
    private Jogl4ShaderUniforms()
    {
    }

    public static void setMatrix(GL4 gl, int programId, String name,
                                 Matrix4x4d matrix)
    {
        int loc = gl.glGetUniformLocation(programId, name);
        if ( loc >= 0 ) {
            gl.glUniformMatrix4fv(loc, 1, false,
                Jogl4MatrixRenderer.toColumnMajorFloatArray(matrix), 0);
        }
    }

    public static void setVector3(GL4 gl, int programId, String name,
                                  Vector3Dd value)
    {
        int loc = gl.glGetUniformLocation(programId, name);
        if ( loc >= 0 ) {
            gl.glUniform3f(loc, (float)value.x(), (float)value.y(),
                (float)value.z());
        }
    }

    public static void setVector3(GL4 gl, int programId, String name,
                                  ColorRgb value)
    {
        int loc = gl.glGetUniformLocation(programId, name);
        if ( loc >= 0 ) {
            gl.glUniform3f(loc, (float)value.r(), (float)value.g(),
                (float)value.b());
        }
    }

    public static void setVector4(GL4 gl, int programId, String name,
                                  Vector4Dd value)
    {
        int loc = gl.glGetUniformLocation(programId, name);
        if ( loc >= 0 ) {
            gl.glUniform4f(loc, (float)value.x(), (float)value.y(),
                (float)value.z(), (float)value.w());
        }
    }

    public static void setInt(GL4 gl, int programId, String name, int value)
    {
        int loc = gl.glGetUniformLocation(programId, name);
        if ( loc >= 0 ) {
            gl.glUniform1i(loc, value);
        }
    }

    public static void setFloat(GL4 gl, int programId, String name, float value)
    {
        int loc = gl.glGetUniformLocation(programId, name);
        if ( loc >= 0 ) {
            gl.glUniform1f(loc, value);
        }
    }
}
