package vsdk.toolkit.render.glsl;

import java.util.ArrayList;
import java.util.List;

/**
Composes a GLSL shader from the partial shaders of the shader root
(`etc/glslShaders`) before it reaches the GLSL compiler, the same way in
every Vitral port (doc/commonMaterialPlan.md, section 2). Two directives
are added to GLSL:

- `#include "path/file.glsl"` inserts that file of the shader root. A file
  is inserted once per shader: a second inclusion is ignored, and a file
  that includes itself (directly or not) is an error. An included file has
  no `#version`.
- `#slot NAME TYPE FUNCTION(PARAMETERS)` declares an additive slot: the
  shader calls `FUNCTION`, whose value is the sum of the modules that the
  program binds to `NAME` (`GlslProgramComposition.addModule`). Each
  module is the file `NAME/MODULE.glsl`, inserted as an `#include`, that
  defines `TYPE FUNCTION_MODULE(PARAMETERS)`; the directive becomes those
  files followed by `FUNCTION`, which adds their values in binding order.
  A slot without a binding is an error.

So a shader names its algorithms by slot and the program chooses them:
the modules of a slot are independent files, and only the combinations
that a renderer asks for are composed, never all of them.

Each inserted file is preceded by `#line 1 N`, and the text after it by the
line where its parent continues, so the messages of the compiler name the
source string N, the N-th file of `outSourceNames`.
*/
public class GlslSourcePreprocessor {
    private static final String INCLUDE_DIRECTIVE = "#include";
    private static final String SLOT_DIRECTIVE = "#slot";
    private static final String VERSION_DIRECTIVE = "#version";

    /// BORROW: reader of the caller; must outlive this preprocessor.
    private final GlslSourceReader readerRef;

    /**
    @param reader gives the files (not copied: it must outlive the preprocessor)
    */
    public GlslSourcePreprocessor(GlslSourceReader reader)
    {
        this.readerRef = reader;
    }

    /**
    @param fileName the shader, a path under the shader root
    @param composition the modules bound to the slots
    @param outProblemRef C++ pointer output parameter (may be null):
    `outProblemRef[0]` receives the reason when the shader cannot be composed,
    and an empty string when it can
    @param outSourceNamesRef receives the files, by source string number (may be null)
    @return the composed shader, or an empty string when it cannot be composed
    */
    /// BORROW: `outProblemRef`, `outSourceNamesRef`: valid during the call.
    public String preprocess(
        String fileName,
        GlslProgramComposition composition,
        String[] outProblemRef,
        List<String> outSourceNamesRef)
    {
        Expansion expansion = new Expansion(readerRef, composition);
        boolean composed = expansion.expandFile(fileName, true, "");
        if ( outSourceNamesRef != null ) {
            outSourceNamesRef.clear();
            List<String> names = expansion.getSourceNames();
            for ( int i = 0; i < names.size(); i++ ) {
                outSourceNamesRef.add(names.get(i));
            }
        }
        if ( !composed ) {
            if ( outProblemRef != null ) {
                outProblemRef[0] = expansion.getProblem();
            }
            return "";
        }
        if ( outProblemRef != null ) {
            outProblemRef[0] = "";
        }
        return expansion.getOutput();
    }

    private static boolean contains(List<String> list, String value)
    {
        for ( int i = 0; i < list.size(); i++ ) {
            if ( list.get(i).equals(value) ) {
                return true;
            }
        }
        return false;
    }

    private static boolean isBlank(char character)
    {
        return character == ' ' || character == '\t' || character == '\r' || character == '\n';
    }

    /**
    @param text text to read
    @param positionRef C++ pointer parameter: the word is looked for from
    `positionRef[0]` on, and `positionRef[0]` is moved past it
    @return the next word of `text` (empty at the end)
    */
    /// BORROW: `positionRef`: valid during the call.
    private static String nextWord(String text, int[] positionRef)
    {
        int start = positionRef[0];
        while ( start < text.length() && isBlank(text.charAt(start)) ) {
            start++;
        }
        int end = start;
        while ( end < text.length() && !isBlank(text.charAt(end)) ) {
            end++;
        }
        positionRef[0] = end;
        return text.substring(start, end);
    }

    /**
    @param parameters a parameter list
    @return the names of the parameters of a parameter list ("vec3 a, in
    vec2 b" gives "a, b")
    */
    private static String argumentsOf(String parameters)
    {
        String arguments = "";
        int start = 0;
        while ( start <= parameters.length() ) {
            int comma = parameters.indexOf(',', start);
            int end = comma < 0 ? parameters.length() : comma;
            String parameter = parameters.substring(start, end).trim();
            if ( !parameter.isEmpty() && !parameter.equals("void") ) {
                int[] position = {0};
                String name = "";
                String word = nextWord(parameter, position);
                while ( !word.isEmpty() ) {
                    name = word;
                    word = nextWord(parameter, position);
                }
                if ( !arguments.isEmpty() ) {
                    arguments += ", ";
                }
                arguments += name;
            }
            if ( comma < 0 ) {
                break;
            }
            start = comma + 1;
        }
        return arguments;
    }

    /**
    The state of the composition of one shader
    */
    private static final class Expansion {
        /// BORROW: given by the caller of the preprocessor; valid during the expansion.
        private final GlslSourceReader readerRef;
        /// BORROW: given by the caller of the preprocessor; valid during the expansion.
        private final GlslProgramComposition compositionRef;
        // Files already inserted (each one is inserted once)
        private final ArrayList<String> inserted = new ArrayList<>();
        // Files being inserted, the outermost first
        private final ArrayList<String> inProgress = new ArrayList<>();
        private final ArrayList<String> declaredSlots = new ArrayList<>();
        private final ArrayList<String> sourceNames = new ArrayList<>();
        private final StringBuilder output = new StringBuilder();
        private String problem = "";

        /// BORROW: `readerRef`: kept in attribute `readerRef` (see its owner).
        /// BORROW: `compositionRef`: kept in attribute `compositionRef` (see its owner).
        Expansion(GlslSourceReader readerRef, GlslProgramComposition compositionRef)
        {
            this.readerRef = readerRef;
            this.compositionRef = compositionRef;
        }

        private String location(String fileName, int lineNumber)
        {
            return fileName + ":" + lineNumber;
        }

        private boolean fail(String reason)
        {
            problem = reason;
            return false;
        }

        private void restoreLine(int lineNumber, int sourceNumber)
        {
            output.append("#line " + lineNumber + " " + sourceNumber + "\n");
        }

        private boolean expandInclude(String line, String fileName, int lineNumber)
        {
            int open = line.indexOf('"');
            int close = open < 0 ? -1 : line.indexOf('"', open + 1);
            if ( close < 0 ) {
                return fail("Malformed #include in " + location(fileName, lineNumber));
            }
            return expandFile(line.substring(open + 1, close), false, location(fileName, lineNumber));
        }

        private boolean expandSlot(String line, String fileName, int lineNumber)
        {
            int[] position = {0};
            nextWord(line, position);
            String name = nextWord(line, position);
            String type = nextWord(line, position);
            String signature = line.substring(position[0]).trim();
            int open = signature.indexOf('(');
            int close = signature.lastIndexOf(')');
            if ( name.isEmpty() || type.isEmpty() || open <= 0 || close < open ) {
                return fail("Malformed #slot in " + location(fileName, lineNumber) +
                    ": expected #slot NAME TYPE FUNCTION(PARAMETERS)");
            }
            String function = signature.substring(0, open).trim();
            String parameters = signature.substring(open + 1, close);
            if ( contains(declaredSlots, name) ) {
                return fail("Slot " + name + " declared twice, again in " + location(fileName, lineNumber));
            }
            if ( !compositionRef.hasSlot(name) ) {
                return fail("Slot " + name + " of " + location(fileName, lineNumber) + " has no module bound");
            }
            declaredSlots.add(name);

            List<String> modules = compositionRef.getModules(name);
            for ( int i = 0; i < modules.size(); i++ ) {
                if ( !expandFile(name + "/" + modules.get(i) + ".glsl", false, location(fileName, lineNumber)) ) {
                    return false;
                }
            }
            String arguments = argumentsOf(parameters);
            output.append(type + " " + function + "(" + parameters + ")\n{\n");
            output.append("    " + type + " sum = " + type + "(0.0);\n");
            for ( int i = 0; i < modules.size(); i++ ) {
                output.append("    sum += " + function + "_" + modules.get(i) + "(" + arguments + ");\n");
            }
            output.append("    return sum;\n}\n");
            return true;
        }

        boolean expandFile(String fileName, boolean root, String includedFrom)
        {
            if ( contains(inProgress, fileName) ) {
                String cycle = "";
                for ( int i = 0; i < inProgress.size(); i++ ) {
                    cycle += inProgress.get(i) + " -> ";
                }
                return fail("Inclusion cycle: " + cycle + fileName);
            }
            if ( contains(inserted, fileName) ) {
                return true;
            }
            String[] sourceText = {null};
            if ( !readerRef.read(fileName, sourceText) ) {
                if ( root ) {
                    return fail("Shader not found: " + fileName);
                }
                return fail("Shader not found: " + fileName + ", included from " + includedFrom);
            }
            String source = sourceText[0];
            int sourceNumber = sourceNames.size();
            sourceNames.add(fileName);
            inserted.add(fileName);
            inProgress.add(fileName);
            if ( !root ) {
                restoreLine(1, sourceNumber);
            }

            int lineNumber = 1;
            int start = 0;
            while ( start < source.length() ) {
                int newLine = source.indexOf('\n', start);
                int end = newLine < 0 ? source.length() : newLine;
                String line = source.substring(start, end);
                if ( line.endsWith("\r") ) {
                    line = line.substring(0, line.length() - 1);
                }
                String trimmed = line.trim();
                if ( trimmed.startsWith(INCLUDE_DIRECTIVE) ) {
                    if ( !expandInclude(trimmed, fileName, lineNumber) ) {
                        return false;
                    }
                    restoreLine(lineNumber + 1, sourceNumber);
                }
                else if ( trimmed.startsWith(SLOT_DIRECTIVE) ) {
                    if ( !expandSlot(trimmed, fileName, lineNumber) ) {
                        return false;
                    }
                    restoreLine(lineNumber + 1, sourceNumber);
                }
                else if ( !root && trimmed.startsWith(VERSION_DIRECTIVE) ) {
                    return fail("An included shader has no #version: " + location(fileName, lineNumber));
                }
                else {
                    output.append(line);
                    output.append('\n');
                }
                if ( newLine < 0 ) {
                    break;
                }
                start = newLine + 1;
                lineNumber++;
            }
            inProgress.remove(inProgress.size() - 1);
            return true;
        }

        String getOutput()
        {
            return output.toString();
        }

        String getProblem()
        {
            return problem;
        }

        List<String> getSourceNames()
        {
            return sourceNames;
        }
    }
}
