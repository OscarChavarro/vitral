#ifdef __APPLE__
#include <OpenGL/gl3.h>
#else
#include <glad/gl.h>
#include <GL/gl.h>
#endif

#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Matrix4x4d.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector3Dd.h"
#include "vsdk/toolkit/mathCore/linealAlgebra/Vector4Dd.h"
#include "vsdk/toolkit/render/opengl4/OpenGL4ShaderUniforms.h"

OpenGL4ShaderUniforms::OpenGL4ShaderUniforms()
{
}

void OpenGL4ShaderUniforms::setMatrix(unsigned int programId,
    const char* name, const Matrix4x4d& matrix)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) {
        float* m = matrix.exportToFloatArrayColumnOrder();
        glUniformMatrix4fv(loc, 1, GL_FALSE, m);
        delete[] m;
    }
}

void OpenGL4ShaderUniforms::setVector3(unsigned int programId,
    const char* name, const Vector3Dd& value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) {
        glUniform3f(loc, (float)value.x(), (float)value.y(), (float)value.z());
    }
}

void OpenGL4ShaderUniforms::setVector3(unsigned int programId,
    const char* name, const ColorRgb& value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) {
        glUniform3f(loc, (float)value.r(), (float)value.g(), (float)value.b());
    }
}

void OpenGL4ShaderUniforms::setVector4(unsigned int programId,
    const char* name, const Vector4Dd& value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) {
        glUniform4f(loc, (float)value.x(), (float)value.y(), (float)value.z(),
                    (float)value.w());
    }
}

void OpenGL4ShaderUniforms::setInt(unsigned int programId, const char* name,
                                   int value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) {
        glUniform1i(loc, value);
    }
}

void OpenGL4ShaderUniforms::setFloat(unsigned int programId,
                                     const char* name, float value)
{
    int loc = glGetUniformLocation(programId, name);
    if ( loc >= 0 ) {
        glUniform1f(loc, value);
    }
}
