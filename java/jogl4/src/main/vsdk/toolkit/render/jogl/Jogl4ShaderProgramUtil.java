package vsdk.toolkit.render.jogl;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.List;

import com.jogamp.opengl.GL4;

import vsdk.toolkit.environment.material.IndirectIlluminationModelUtil;
import vsdk.toolkit.render.glsl.GlslProgramComposition;
import vsdk.toolkit.render.glsl.GlslSourcePreprocessor;
import vsdk.toolkit.render.illumination.IndirectIlluminationComposition;
import vsdk.toolkit.render.illumination.IndirectIlluminationSelector;

/**
Builds GLSL programs from the shader files of `etc/glslShaders`, looked for
from the usual working directories of the examples and applications, after
composing their `#include` and `#slot` directives with
`GlslSourcePreprocessor`. Errors throw `IllegalStateException`.
*/
public final class Jogl4ShaderProgramUtil {
    private Jogl4ShaderProgramUtil() {
    }

    /**
    Builds the program of the two files with the default modules: the
    constant ambient term in the `indirectIllumination` slot.
    PRE: an OpenGL 4 context is current.
    @param gl the OpenGL 4 context
    @param vertexShaderFile name of the vertex shader file
    @param fragmentShaderFile name of the fragment (pixel) shader file
    @return the linked program
    */
    public static int createProgramFromFiles(GL4 gl, String vertexShaderFile, String fragmentShaderFile)
    {
        return createProgram(gl, defaultComposition(vertexShaderFile, fragmentShaderFile));
    }

    /**
    @param vertexShaderFile name of the vertex shader file
    @param fragmentShaderFile name of the fragment (pixel) shader file
    @return the composition of the two files with the default modules (see
    `createProgramFromFiles`)
    */
    public static GlslProgramComposition defaultComposition(String vertexShaderFile, String fragmentShaderFile)
    {
        GlslProgramComposition composition = new GlslProgramComposition(vertexShaderFile, fragmentShaderFile);
        IndirectIlluminationComposition indirect =
            IndirectIlluminationSelector.select(IndirectIlluminationModelUtil.DEFAULT_MODELS);
        for ( int i = 0; i < indirect.size(); i++ ) {
            composition.addModule("indirectIllumination", indirect.get(i).getName());
        }
        return composition;
    }

    /**
    Builds the program of `composition`. PRE: an OpenGL 4 context is current.
    @param gl the OpenGL 4 context
    @param composition the files and the modules of the program
    @return the linked program
    */
    public static int createProgram(GL4 gl, GlslProgramComposition composition)
    {
        String vertexFile = composition.getVertexShaderFile();
        String pixelFile = composition.getFragmentShaderFile();
        List<String> vertexSourceNames = new ArrayList<>();
        List<String> pixelSourceNames = new ArrayList<>();
        String vertexSource = composeSource(vertexFile, composition, vertexSourceNames);
        String pixelSource = composeSource(pixelFile, composition, pixelSourceNames);

        int vertexShader = compileComposedShader(
            gl, GL4.GL_VERTEX_SHADER, vertexSource, vertexFile, vertexSourceNames);
        int pixelShader;
        try {
            pixelShader = compileComposedShader(
                gl, GL4.GL_FRAGMENT_SHADER, pixelSource, pixelFile, pixelSourceNames);
        }
        catch ( IllegalStateException e ) {
            gl.glDeleteShader(vertexShader);
            throw e;
        }
        return linkProgram(gl, vertexShader, pixelShader, "link " + composition.getKey() + ": ");
    }

    /**
    @return the composed source of `fileName`
    @throws IllegalStateException when it cannot be composed
    */
    private static String composeSource(
        String fileName,
        GlslProgramComposition composition,
        List<String> outSourceNames)
    {
        GlslSourcePreprocessor preprocessor = new GlslSourcePreprocessor(Jogl4ShaderLoader.createSourceReader());
        String[] problem = {""};
        String source = preprocessor.preprocess(fileName, composition, problem, outSourceNames);
        if ( source.isEmpty() ) {
            throw new IllegalStateException(problem[0]);
        }
        return source;
    }

    private static int compileComposedShader(
        GL4 gl,
        int shaderType,
        String source,
        String fileName,
        List<String> sourceNames)
    {
        try {
            return compileShader(gl, shaderType, source);
        }
        catch ( IllegalStateException e ) {
            StringBuilder message = new StringBuilder(fileName + ": " + e.getMessage());
            for ( int i = 0; i < sourceNames.size(); i++ ) {
                message.append("\n    source ").append(i).append(": ").append(sourceNames.get(i));
            }
            throw new IllegalStateException(message.toString(), e);
        }
    }

    public static int createProgramFromPaths(GL4 gl, Path vertexShaderPath, Path fragmentShaderPath)
    {
        try {
            String vertexSource = Files.readString(vertexShaderPath, StandardCharsets.UTF_8);
            String fragmentSource = Files.readString(fragmentShaderPath, StandardCharsets.UTF_8);
            return createProgramFromSources(gl, vertexSource, fragmentSource);
        }
        catch ( IOException e ) {
            throw new IllegalStateException(
                "Failed to read shader paths: " + vertexShaderPath + ", " + fragmentShaderPath, e);
        }
    }

    public static int createProgramFromSources(GL4 gl, String vertexSource, String fragmentSource)
    {
        int vertexShader = compileShader(gl, GL4.GL_VERTEX_SHADER, vertexSource);
        int fragmentShader = compileShader(gl, GL4.GL_FRAGMENT_SHADER, fragmentSource);
        return linkProgram(gl, vertexShader, fragmentShader, "");
    }

    private static int linkProgram(GL4 gl, int vertexShader, int fragmentShader, String context)
    {
        int program = gl.glCreateProgram();
        gl.glAttachShader(program, vertexShader);
        gl.glAttachShader(program, fragmentShader);
        gl.glBindFragDataLocation(program, 0, "fragColor");
        gl.glLinkProgram(program);

        int[] linkStatus = new int[1];
        gl.glGetProgramiv(program, GL4.GL_LINK_STATUS, linkStatus, 0);
        if ( linkStatus[0] == GL4.GL_FALSE ) {
            String log = getProgramInfoLog(gl, program);
            gl.glDeleteShader(vertexShader);
            gl.glDeleteShader(fragmentShader);
            gl.glDeleteProgram(program);
            throw new IllegalStateException("Program link error: " + context + log);
        }

        gl.glDetachShader(program, vertexShader);
        gl.glDetachShader(program, fragmentShader);
        gl.glDeleteShader(vertexShader);
        gl.glDeleteShader(fragmentShader);

        return program;
    }

    public static int compileShader(GL4 gl, int shaderType, String source)
    {
        int shader = gl.glCreateShader(shaderType);
        String[] sources = new String[] { source };
        int[] lengths = new int[] { source.length() };
        gl.glShaderSource(shader, 1, sources, lengths, 0);
        gl.glCompileShader(shader);

        int[] compileStatus = new int[1];
        gl.glGetShaderiv(shader, GL4.GL_COMPILE_STATUS, compileStatus, 0);
        if ( compileStatus[0] == GL4.GL_FALSE ) {
            String log = getShaderInfoLog(gl, shader);
            gl.glDeleteShader(shader);
            throw new IllegalStateException("Shader compile error: " + log);
        }

        return shader;
    }

    public static String getShaderInfoLog(GL4 gl, int shader)
    {
        int[] length = new int[1];
        gl.glGetShaderiv(shader, GL4.GL_INFO_LOG_LENGTH, length, 0);
        if ( length[0] <= 1 ) {
            return "(no log)";
        }
        byte[] data = new byte[length[0]];
        gl.glGetShaderInfoLog(shader, data.length, length, 0, data, 0);
        return new String(data, 0, Math.max(0, length[0] - 1));
    }

    public static String getProgramInfoLog(GL4 gl, int program)
    {
        int[] length = new int[1];
        gl.glGetProgramiv(program, GL4.GL_INFO_LOG_LENGTH, length, 0);
        if ( length[0] <= 1 ) {
            return "(no log)";
        }
        byte[] data = new byte[length[0]];
        gl.glGetProgramInfoLog(program, data.length, length, 0, data, 0);
        return new String(data, 0, Math.max(0, length[0] - 1));
    }
}
