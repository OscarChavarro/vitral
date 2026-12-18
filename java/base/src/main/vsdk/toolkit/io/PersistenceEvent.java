package vsdk.toolkit.io;

/**
One operation of a `MonitoredPersistenceElement`: what was read, written,
skipped or labeled, and where in the data.

`toJson` gives the event as one line of the NDJSON format shared by every
Vitral port (`doc/persistenceEventFormat.md`).

@param sequence 0, 1, 2... per monitor
@param offset the first byte touched; for `SEEK`, the position before it
@param length the number of bytes touched; 0 for `SEEK` and labels
@param targetOffset for `SEEK`, the new position; -1 otherwise
@param value the decoded value as text, cut at `MAXIMUM_VALUE_LENGTH`
characters, empty for `BYTES`; null when values are not captured. For
`LABEL_END`, the text of the label (`PersistenceLabel.setText`), or null
@param labelId for `LABEL_START` and `LABEL_END`, the label; -1 otherwise
@param parentLabelId the innermost label open around the event, or -1
@param labelType for `LABEL_START` and `LABEL_END`, the type of the label
@param labelName for `LABEL_START` and `LABEL_END`, the name of the label
@param callSite the code that asked for the operation, or null when it is
not captured
@param error for `ERROR`, and for labels closed implicitly, the message
*/
public record PersistenceEvent(long sequence,
    PersistenceOperation operation, PersistenceDataType dataType,
    PersistenceByteOrder byteOrder, long offset, long length,
    long targetOffset, String value, int labelId, int parentLabelId,
    String labelType, String labelName, PersistenceCallSite callSite,
    String error)
{
    /** The longest text kept in `value`. */
    public static final int MAXIMUM_VALUE_LENGTH = 64;

    /** The event as a JSON object in one line, without its line end. */
    public String toJson()
    {
        StringBuilder json = new StringBuilder(160);

        json.append("{\"sequence\":").append(sequence)
            .append(",\"operation\":\"").append(operation.name())
            .append("\",\"dataType\":\"").append(dataType.name())
            .append("\",\"byteOrder\":\"").append(byteOrder.name())
            .append("\",\"offset\":").append(offset)
            .append(",\"length\":").append(length);
        if ( operation == PersistenceOperation.SEEK ) {
            json.append(",\"targetOffset\":").append(targetOffset);
        }
        if ( value != null ) {
            appendText(json.append(",\"value\":"), value);
        }
        json.append(",\"labelId\":").append(labelId)
            .append(",\"parentLabelId\":").append(parentLabelId);
        if ( labelType != null ) {
            appendText(json.append(",\"labelType\":"), labelType);
            appendText(json.append(",\"labelName\":"), labelName);
        }
        if ( callSite != null ) {
            appendText(json.append(",\"callSite\":{\"className\":"),
                callSite.className());
            appendText(json.append(",\"method\":"), callSite.method());
            json.append(",\"file\":");
            if ( callSite.file() == null ) {
                json.append("null");
            }
            else {
                appendText(json, callSite.file());
            }
            json.append(",\"line\":").append(callSite.line()).append('}');
        }
        if ( error != null ) {
            appendText(json.append(",\"error\":"), error);
        }
        return json.append('}').toString();
    }

    private static void appendText(StringBuilder json, String text)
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
}

//===========================================================================
//= EOF                                                                     =
//===========================================================================
