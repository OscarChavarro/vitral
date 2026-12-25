package vsdk.toolkit.io.geometry.stepCad.reader;

import java.io.InputStream;
import java.nio.charset.StandardCharsets;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

/**
Parses an ISO 10303-21 ASCII STEP file into a flat map of entity
instances keyed by their integer id.

The tokenizer:
  1. Reads the full stream into a UTF-8 string.
  2. Locates the DATA / ENDSEC delimiters.
  3. Splits the DATA section into individual entity strings by scanning
     for the `;` terminator while tracking string-literal and
     parenthesis depth, so embedded semicolons inside strings or
     aggregates never cause false splits.
  4. For each entity string, extracts the `#id`, the entity type name,
     and a list of top-level parameter tokens (split at commas at
     depth 0, outside string literals).

Compound (ANDOR) entities encoded as `#id=( ... )` are stored with
the name `_StepEntity.COMPLEX_NAME` and a single param containing the
raw body text; the solid builder ignores them.

This is an internal collaborator of `StepReader`.
*/
public class _StepTokenizer {

    private _StepTokenizer()
    {
    }

    /**
    Parses the STEP file and returns all entity instances found in
    the DATA section, keyed by entity id.
    @param inRef input stream for the STEP file; not closed by this method.
    @return map from entity id to parsed entity.
    @throws Exception on I/O errors or malformed DATA section.
    */
    /// BORROW: `inRef`: valid during the call.
    public static Map<Integer, _StepEntity> parse(InputStream inRef)
        throws Exception
    {
        byte[] bytes = inRef.readAllBytes();
        String text = new String(bytes, StandardCharsets.UTF_8);

        int dataStart = findSectionStart(text, "DATA;");
        int dataEnd = findSectionEnd(text, dataStart);

        String dataSection = text.substring(dataStart, dataEnd);
        return parseDataSection(dataSection);
    }

    //=================================================================

    private static int findSectionStart(String text, String marker)
    {
        int idx = text.indexOf(marker);
        if ( idx < 0 ) {
            throw new IllegalArgumentException(
                "STEP file is missing '" + marker + "' marker.");
        }
        return idx + marker.length();
    }

    private static int findSectionEnd(String text, int searchFrom)
    {
        int idx = text.indexOf("ENDSEC;", searchFrom);
        if ( idx < 0 ) {
            throw new IllegalArgumentException(
                "STEP file DATA section is missing closing 'ENDSEC;'.");
        }
        return idx;
    }

    private static Map<Integer, _StepEntity> parseDataSection(String section)
    {
        Map<Integer, _StepEntity> entities = new HashMap<>();
        List<String> rawEntities = splitEntities(section);
        for ( String raw : rawEntities ) {
            String trimmed = raw.strip();
            if ( trimmed.isEmpty() ) {
                continue;
            }
            /// OWN: handed to list `map`.
            _StepEntity entity = parseEntityString(trimmed);
            if ( entity != null ) {
                entities.put(entity.getId(), entity);
            }
        }
        return entities;
    }

    /**
    Splits the DATA section text into individual entity strings at the `;`
    terminators that are at depth 0 (not inside string literals or
    aggregate parentheses). Text after the last terminator is dropped.
    */
    private static List<String> splitEntities(String text)
    {
        List<String> entities = new ArrayList<>();
        int start = 0;
        for ( int end = topLevelIndexOf(text, start, ';'); end >= 0;
              end = topLevelIndexOf(text, start, ';') ) {
            entities.add(text.substring(start, end));
            start = end + 1;
        }
        return entities;
    }

    /**
    Index of the first `stop` character from `from` on that is outside
    string literals and at parenthesis depth 0, counting from `from`, or -1.
    A `)` stop is found when it closes the depth back to 0, so from an
    opening parenthesis this finds its matching close. A quote inside a
    string literal is written twice (`''`).
    */
    private static int topLevelIndexOf(String text, int from, char stop)
    {
        int depth = 0;
        boolean inString = false;
        for ( int i = from; i < text.length(); i++ ) {
            char c = text.charAt(i);
            if ( inString ) {
                if ( c == '\'' ) {
                    if ( i + 1 < text.length() && text.charAt(i + 1) == '\'' ) {
                        i++;
                    }
                    else {
                        inString = false;
                    }
                }
                continue;
            }
            if ( c == '\'' ) {
                inString = true;
            }
            else if ( c == '(' ) {
                depth++;
            }
            else if ( c == ')' ) {
                depth--;
            }
            if ( c == stop && depth == 0 ) {
                return i;
            }
        }
        return -1;
    }

    /**
    Parses a single entity string of the form `#id=NAME(params)` or
    `#id=( NAME(...) NAME(...) )` into a `_StepEntity`.
    Returns null for lines that do not start with `#`.
    */
    /// OWN (return): new entity, or null for text that is not one; the caller holds it.
    private static _StepEntity parseEntityString(String raw)
    {
        if ( raw.isEmpty() || raw.charAt(0) != '#' ) {
            return null;
        }

        int eqPos = raw.indexOf('=');
        if ( eqPos < 0 ) {
            return null;
        }

        int id;
        try {
            id = Integer.parseInt(raw.substring(1, eqPos).strip());
        }
        catch ( NumberFormatException ignored ) {
            return null;
        }

        String body = raw.substring(eqPos + 1).strip();

        if ( body.startsWith("(") ) {
            List<String> single = new ArrayList<>();
            single.add(body);
            return new _StepEntity(id, _StepEntity.COMPLEX_NAME, single);
        }

        int parenOpen = body.indexOf('(');
        if ( parenOpen < 0 ) {
            return null;
        }

        String name = body.substring(0, parenOpen).strip().toUpperCase();
        int parenClose = topLevelIndexOf(body, parenOpen, ')');
        if ( parenClose < 0 ) {
            return null;
        }
        String paramsText = body.substring(parenOpen + 1, parenClose);
        List<String> params = splitTopLevelParams(paramsText);

        return new _StepEntity(id, name, params);
    }

    /**
    Splits the parameter text (the content between the outermost
    parentheses of an entity) into individual parameter strings at
    commas that are at depth 0 and outside string literals.
    Leading and trailing whitespace is stripped from each token.
    */
    static List<String> splitTopLevelParams(String text)
    {
        List<String> params = new ArrayList<>();
        int start = 0;
        for ( int end = topLevelIndexOf(text, start, ','); end >= 0;
              end = topLevelIndexOf(text, start, ',') ) {
            params.add(text.substring(start, end).strip());
            start = end + 1;
        }
        String last = text.substring(start).strip();
        if ( !last.isEmpty() ) {
            params.add(last);
        }
        return params;
    }

    /**
    Parses an entity reference token like `#123` into an integer id.
    @param token the raw parameter token.
    @return the referenced entity id.
    @throws IllegalArgumentException when the token is not a reference.
    */
    public static int parseRef(String token)
    {
        String t = token.strip();
        if ( t.isEmpty() || t.charAt(0) != '#' ) {
            throw new IllegalArgumentException(
                "Expected entity reference, got: '" + token + "'");
        }
        return Integer.parseInt(t.substring(1));
    }

    /**
    Parses a numeric literal token into a double.
    @param token the raw parameter token.
    @return the numeric value.
    */
    public static double parseDouble(String token)
    {
        return Double.parseDouble(token.strip());
    }

    /**
    Extracts the items from an aggregate parameter token like
    `(#1,#2,#3)` or `(1.0E0,2.0E0,3.0E0)`.
    @param token the raw aggregate token including outer parentheses.
    @return the list of top-level element strings, stripped.
    */
    public static List<String> parseAggregate(String token)
    {
        String t = token.strip();
        if ( t.isEmpty() || t.charAt(0) != '(' ) {
            throw new IllegalArgumentException(
                "Expected aggregate token starting with '(', got: '" + token + "'");
        }
        int close = topLevelIndexOf(t, 0, ')');
        if ( close < 0 ) {
            throw new IllegalArgumentException(
                "Unterminated aggregate: '" + token + "'");
        }
        String inner = t.substring(1, close);
        return splitTopLevelParams(inner);
    }
}
