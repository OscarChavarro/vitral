#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/render/glsl/GlslProgramComposition.h"
#include "vsdk/toolkit/render/glsl/GlslSourcePreprocessor.h"
#include "vsdk/toolkit/render/glsl/GlslSourceReader.h"

namespace {

/// BORROW: string constant; never deleted.
const char* const INCLUDE_DIRECTIVE = "#include";
/// BORROW: string constant; never deleted.
const char* const SLOT_DIRECTIVE = "#slot";
/// BORROW: string constant; never deleted.
const char* const VERSION_DIRECTIVE = "#version";

bool contains(const java::ArrayList<java::String>& list, const java::String& value)
{
    for ( long int i = 0; i < list.size(); i++ ) {
        if ( list.get(i).equals(value) ) {
            return true;
        }
    }
    return false;
}

bool isBlank(char character)
{
    return character == ' ' || character == '\t' || character == '\r' || character == '\n';
}

/**
@return the next word of `text` from `*position` on (empty at the end), and
moves `*position` past it
*/
/// BORROW: `positionRef`: valid during the call; never deleted here.
java::String nextWord(const java::String& text, int* positionRef)
{
    int start = *positionRef;
    while ( start < text.length() && isBlank(text.charAt(start)) ) {
        start++;
    }
    int end = start;
    while ( end < text.length() && !isBlank(text.charAt(end)) ) {
        end++;
    }
    *positionRef = end;
    return text.substring(start, end);
}

/**
@return the names of the parameters of a parameter list ("vec3 a, in vec2 b"
gives "a, b")
*/
java::String argumentsOf(const java::String& parameters)
{
    java::String arguments;
    int start = 0;
    while ( start <= parameters.length() ) {
        int comma = parameters.indexOf(',', start);
        int end = comma < 0 ? parameters.length() : comma;
        java::String parameter = parameters.substring(start, end).trim();
        if ( !parameter.isEmpty() && !parameter.equals("void") ) {
            int position = 0;
            java::String name;
            java::String word = nextWord(parameter, &position);
            while ( !word.isEmpty() ) {
                name = word;
                word = nextWord(parameter, &position);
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
class Expansion {
  private:
    /// BORROW: given by the caller of the preprocessor; valid during the expansion; never deleted
    /// here.
    const GlslSourceReader* readerRef;
    /// BORROW: given by the caller of the preprocessor; valid during the expansion; never deleted
    /// here.
    const GlslProgramComposition* compositionRef;
    // Files already inserted (each one is inserted once)
    java::ArrayList<java::String> inserted;
    // Files being inserted, the outermost first
    java::ArrayList<java::String> inProgress;
    java::ArrayList<java::String> declaredSlots;
    java::ArrayList<java::String> sourceNames;
    java::StringBuilder output;
    java::String problem;

    java::String location(const java::String& fileName, int lineNumber) const
    {
        return fileName + ":" + java::String::valueOf(lineNumber);
    }

    bool fail(const java::String& reason)
    {
        problem = reason;
        return false;
    }

    void restoreLine(int lineNumber, int sourceNumber)
    {
        output.append(java::String("#line ") + java::String::valueOf(lineNumber) + " " +
            java::String::valueOf(sourceNumber) + "\n");
    }

    bool expandInclude(const java::String& line, const java::String& fileName, int lineNumber)
    {
        int open = line.indexOf('"');
        int close = open < 0 ? -1 : line.indexOf('"', open + 1);
        if ( close < 0 ) {
            return fail(java::String("Malformed #include in ") + location(fileName, lineNumber));
        }
        return expandFile(line.substring(open + 1, close), false, location(fileName, lineNumber));
    }

    bool expandSlot(const java::String& line, const java::String& fileName, int lineNumber)
    {
        int position = 0;
        nextWord(line, &position);
        java::String name = nextWord(line, &position);
        java::String type = nextWord(line, &position);
        java::String signature = line.substring(position).trim();
        int open = signature.indexOf('(');
        int close = signature.lastIndexOf(')');
        if ( name.isEmpty() || type.isEmpty() || open <= 0 || close < open ) {
            return fail(java::String("Malformed #slot in ") + location(fileName, lineNumber) +
                ": expected #slot NAME TYPE FUNCTION(PARAMETERS)");
        }
        java::String function = signature.substring(0, open).trim();
        java::String parameters = signature.substring(open + 1, close);
        if ( contains(declaredSlots, name) ) {
            return fail(java::String("Slot ") + name + " declared twice, again in " +
                location(fileName, lineNumber));
        }
        if ( !compositionRef->hasSlot(name) ) {
            return fail(java::String("Slot ") + name + " of " + location(fileName, lineNumber) +
                " has no module bound");
        }
        declaredSlots.add(name);

        java::ArrayList<java::String> modules = compositionRef->getModules(name);
        for ( long int i = 0; i < modules.size(); i++ ) {
            if ( !expandFile(name + "/" + modules.get(i) + ".glsl", false, location(fileName, lineNumber)) ) {
                return false;
            }
        }
        java::String arguments = argumentsOf(parameters);
        output.append(type + " " + function + "(" + parameters + ")\n{\n");
        output.append(java::String("    ") + type + " sum = " + type + "(0.0);\n");
        for ( long int i = 0; i < modules.size(); i++ ) {
            output.append(java::String("    sum += ") + function + "_" + modules.get(i) + "(" + arguments + ");\n");
        }
        output.append("    return sum;\n}\n");
        return true;
    }

  public:
    /// BORROW: `inReaderRef`: kept in attribute `readerRef` (see its owner); never deleted here.
    /// BORROW: `inCompositionRef`: kept in attribute `compositionRef` (see its owner); never
    /// deleted here.
    Expansion(const GlslSourceReader* inReaderRef, const GlslProgramComposition* inCompositionRef) :
        readerRef(inReaderRef), compositionRef(inCompositionRef)
    {
    }

    bool expandFile(const java::String& fileName, bool root, const java::String& includedFrom)
    {
        if ( contains(inProgress, fileName) ) {
            java::String cycle;
            for ( long int i = 0; i < inProgress.size(); i++ ) {
                cycle += inProgress.get(i) + " -> ";
            }
            return fail(java::String("Inclusion cycle: ") + cycle + fileName);
        }
        if ( contains(inserted, fileName) ) {
            return true;
        }
        java::String source;
        if ( !readerRef->read(fileName, &source) ) {
            if ( root ) {
                return fail(java::String("Shader not found: ") + fileName);
            }
            return fail(java::String("Shader not found: ") + fileName + ", included from " + includedFrom);
        }
        int sourceNumber = (int)sourceNames.size();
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
            java::String line = source.substring(start, end);
            if ( line.endsWith("\r") ) {
                line = line.substring(0, line.length() - 1);
            }
            java::String trimmed = line.trim();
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
                return fail(java::String("An included shader has no #version: ") + location(fileName, lineNumber));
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

    java::String getOutput() const { return output.toString(); }
    const java::String& getProblem() const { return problem; }
    const java::ArrayList<java::String>& getSourceNames() const { return sourceNames; }
};

}

GlslSourcePreprocessor::GlslSourcePreprocessor(const GlslSourceReader& readerIn) : readerRef(&readerIn)
{
}

java::String GlslSourcePreprocessor::preprocess(const java::String& fileName,
    const GlslProgramComposition& composition, java::String* outProblemRef,
    java::ArrayList<java::String>* outSourceNamesRef) const
{
    Expansion expansion(readerRef, &composition);
    bool composed = expansion.expandFile(fileName, true, java::String());
    if ( outSourceNamesRef != 0 ) {
        outSourceNamesRef->clear();
        const java::ArrayList<java::String>& names = expansion.getSourceNames();
        for ( long int i = 0; i < names.size(); i++ ) {
            outSourceNamesRef->add(names.get(i));
        }
    }
    if ( !composed ) {
        if ( outProblemRef != 0 ) {
            *outProblemRef = expansion.getProblem();
        }
        return java::String();
    }
    if ( outProblemRef != 0 ) {
        *outProblemRef = java::String();
    }
    return expansion.getOutput();
}
