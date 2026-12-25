package vsdk.toolkit.gui.controllers;

import java.util.Objects;

import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;

import vsdk.toolkit.common.VSDK;
import vsdk.toolkit.common.logging.Logger;

/**
One command of a host to a `GuiViewerController`, as it travels between
processes: one JSON object per line (NDJSON, UTF-8, `\n` after it), with its
fields in this order:

<pre>
{"command":"selectElement","elementName":"md2.triangles.triangle[66]","type":"int[][]"}
{"command":"unselectAllElements"}
</pre>

`fromJson` never throws: a line that is not a JSON object, an unknown
command or a missing field give null and a warning in `Logger`, so every
port of Vitral behaves the same with a malformed line.
*/
public final class GuiViewerCommand
{
    /** The name of `GuiViewerController.selectElement` in the messages. */
    public static final String SELECT_ELEMENT = "selectElement";
    /** The name of `GuiViewerController.unselectAllElements` in the messages. */
    public static final String UNSELECT_ALL_ELEMENTS = "unselectAllElements";

    private static final ObjectMapper MAPPER = new ObjectMapper();

    private final String command;
    private final String elementName;
    private final String type;

    private GuiViewerCommand(String command, String elementName, String type)
    {
        this.command = command;
        this.elementName = elementName;
        this.type = type;
    }

    /** The command that calls `selectElement(elementName, type)`. */
    public static GuiViewerCommand selectElement(String elementName,
        String type)
    {
        return new GuiViewerCommand(SELECT_ELEMENT, elementName, type);
    }

    /** The command that calls `unselectAllElements()`. */
    public static GuiViewerCommand unselectAllElements()
    {
        return new GuiViewerCommand(UNSELECT_ALL_ELEMENTS, null, null);
    }

    /** `SELECT_ELEMENT` or `UNSELECT_ALL_ELEMENTS`. */
    public String getCommand()
    {
        return command;
    }

    /** The path of the element; null for `UNSELECT_ALL_ELEMENTS`. */
    public String getElementName()
    {
        return elementName;
    }

    /** The type of the element; null for `UNSELECT_ALL_ELEMENTS`. */
    public String getType()
    {
        return type;
    }

    /** Calls the method of the controller this command names. */
    /// BORROW: `controllerRef`: valid during the call.
    public void applyTo(GuiViewerController controllerRef)
    {
        if ( SELECT_ELEMENT.equals(command) ) {
            controllerRef.selectElement(elementName, type);
        }
        else {
            controllerRef.unselectAllElements();
        }
    }

    /** The command as a JSON object in one line, without its line end. */
    public String toJson()
    {
        StringBuilder json = new StringBuilder(96);

        appendText(json.append("{\"command\":"), command);
        if ( SELECT_ELEMENT.equals(command) ) {
            appendText(json.append(",\"elementName\":"), elementName);
            appendText(json.append(",\"type\":"), type);
        }
        return json.append('}').toString();
    }

    /**
    @param line one line of NDJSON, with or without its line end
    @return the command of the line, or null (with a warning in `Logger`)
    when it is not a JSON object, names an unknown command or lacks a field
    */
    /// OWN (return): new object; the caller holds it.
    public static GuiViewerCommand fromJson(String line)
    {
        JsonNode root;

        try {
            root = line == null ? null : MAPPER.readTree(line);
        }
        catch ( Exception e ) {
            root = null;
        }
        if ( root == null || !root.isObject() ) {
            return reject(line, "it is not a JSON object");
        }
        JsonNode command = root.get("command");
        if ( command == null || !command.isTextual() ) {
            return reject(line, "it has no command");
        }
        if ( UNSELECT_ALL_ELEMENTS.equals(command.asText()) ) {
            return unselectAllElements();
        }
        if ( !SELECT_ELEMENT.equals(command.asText()) ) {
            return reject(line, "the command is unknown");
        }
        JsonNode elementName = root.get("elementName");
        JsonNode type = root.get("type");
        if ( elementName == null || !elementName.isTextual() ||
             type == null || !type.isTextual() ) {
            return reject(line, "elementName or type is missing");
        }
        return selectElement(elementName.asText(), type.asText());
    }

    /// BORROW (return): always null.
    private static GuiViewerCommand reject(String line, String reason)
    {
        Logger.reportMessage(null, VSDK.WARNING, "GuiViewerCommand.fromJson",
            "Ignoring the command line \"" + line + "\": " + reason);
        return null;
    }

    static void appendText(StringBuilder json, String text)
    {
        json.append('"');
        for ( int i = 0; i < text.length(); i++ ) {
            char c = text.charAt(i);
            switch ( c ) {
              case '"' -> json.append("\\\"");
              case '\\' -> json.append("\\\\");
              case '\n' -> json.append("\\n");
              case '\r' -> json.append("\\r");
              case '\t' -> json.append("\\t");
              default -> {
                if ( c < 0x20 ) {
                    json.append(String.format("\\u%04x", (int)c));
                }
                else {
                    json.append(c);
                }
              }
            }
        }
        json.append('"');
    }

    @Override
    public boolean equals(Object other)
    {
        if ( this == other ) {
            return true;
        }
        /// BORROW: `thatRef`: `other` with its type; valid in this method.
        if ( !(other instanceof GuiViewerCommand thatRef) ) {
            return false;
        }
        return command.equals(thatRef.command) &&
            Objects.equals(elementName, thatRef.elementName) &&
            Objects.equals(type, thatRef.type);
    }

    @Override
    public int hashCode()
    {
        return Objects.hash(command, elementName, type);
    }

    @Override
    public String toString()
    {
        return toJson();
    }
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
