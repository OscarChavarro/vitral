#ifndef __JSON_NODE__
#define __JSON_NODE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.h"
#include "java/util/Iterator.h"

class JsonNodeArrayStorage;
class JsonNodeFieldNames;

/**
Emulation of Jackson's `com.fasterxml.jackson.databind.JsonNode`: a node of
the tree of a JSON document, as `ObjectMapper.readTree` gives it.

As Jackson:
- `get` gives null (here a null pointer) for an absent field or index, and
  `path` gives the missing node (`isMissingNode`), so that a chain of `path`
  calls can be checked once at its end.
- The fields of an object keep the order of the document (Jackson's
  `ObjectNode` is a `LinkedHashMap`); a repeated name keeps its first place
  and its last value.
- A number written without a decimal part or an exponent is integral (an
  `IntNode` or a `LongNode` in Jackson), and its text has no decimal part;
  the other numbers are doubles, whose text is the one of `Double.toString`
  ("1.0").
- `asText`, `asInt`, `asDouble` and `asBoolean` convert scalars between them
  as Jackson does.

C++ port note: the nodes are values (copied with their children), and `get`
and `path` give pointers and references to the nodes inside this one, valid
while it is not changed.

turboc port note: the storages of the children and of the field names are
classes defined in JsonNode.cpp, after JsonNode is complete, as Turbo C++
3.0 and gcc 2.7.2 instantiate a container of JsonNode where it is named (a
recursive container of an incomplete type).
*/
class JsonNode {
public:
    enum Type { NULL_VALUE, BOOLEAN_VALUE, NUMBER, STRING, ARRAY, OBJECT, MISSING };

    // Only used by ArrayList
    JsonNode();
    JsonNode(const JsonNode& other);
    JsonNode& operator=(const JsonNode& other);
    ~JsonNode();

    static JsonNode newNull();
    static JsonNode newBoolean(BOOLEAN value);
    /// A double number, as Jackson's `DoubleNode`
    static JsonNode newNumber(double value);
    /// An integral number, as Jackson's `IntNode` or `LongNode`
    static JsonNode newIntegralNumber(long value);
    static JsonNode newString(const String& value);
    static JsonNode newArray();
    static JsonNode newObject();

    /**
    As Jackson's `MissingNode.getInstance()`: the node that `path` gives for
    an absent field or index, and `ObjectMapper.readTree` for an empty
    document.
    */
    static const JsonNode& missingNode();

    Type type() const;
    BOOLEAN isNull() const;
    BOOLEAN isBoolean() const;
    BOOLEAN isNumber() const;
    BOOLEAN isIntegralNumber() const;
    BOOLEAN isString() const;
    BOOLEAN isArray() const;
    BOOLEAN isObject() const;
    BOOLEAN isMissingNode() const;

    /**
    @return the value of a boolean; for an integral number, if it is not
    zero; for a string, true for "true" and false for "false" (around their
    blanks); otherwise the default value
    */
    BOOLEAN asBoolean(BOOLEAN defaultValue = FALSE) const;

    /**
    @return the value of a number; for a boolean, 1 or 0; for a string, its
    number (as Java's `Double.parseDouble`); otherwise the default value
    */
    double asDouble(double defaultValue = 0.0) const;

    /**
    @return as `asDouble`, without the decimal part
    */
    int asInt(int defaultValue = 0) const;

    /**
    @return the text of a scalar: a string itself, the text of a number or a
    boolean, "null" for a null; and an empty text for an array, an object or
    the missing node
    */
    String asText() const;

    /**
    @return the default value for a null or the missing node, and `asText()`
    for the others
    */
    String asText(const String& defaultValue) const;

    /**
    @return the number of elements of an array or of fields of an object, 0
    otherwise
    */
    long size() const;

    /**
    @return the element at the index of an array, or null if this is not an
    array or the index is out of it
    */
    /// BORROW (return): child of this node, or null; valid until this node changes or ends; never
    /// deleted by the caller.
    const JsonNode* get(long index) const;

    /**
    @return the field of an object, or null if this is not an object or it
    has no such field
    */
    /// BORROW (return): child of this node, or null; valid until this node changes or ends; never
    /// deleted by the caller.
    const JsonNode* get(const String& fieldName) const;

    /**
    @return as `get`, but the missing node instead of null
    */
    const JsonNode& path(long index) const;
    const JsonNode& path(const String& fieldName) const;

    /**
    @return the names of the fields of an object, in their order, or no
    names for other nodes
    */
    Iterator<String> fieldNames() const;

    /**
    Appends an element to an array (other nodes do not change).
    */
    void add(const JsonNode& value);

    /**
    Sets a field of an object (other nodes do not change).
    */
    void put(const String& fieldName, const JsonNode& value);

private:
    static const JsonNode MISSING_NODE;

    Type type_;
    BOOLEAN boolValue_;
    double numberValue_;
    /// The value of a string, or the digits of an integral number
    String stringValue_;
    /// The elements of an array, or the values of the fields of an object
    /// OWN: deleted in `JsonNode::disposeStorage`.
    JsonNodeArrayStorage* children_;
    /// The names of the fields of an object, in the order of their values
    /// OWN: deleted in `JsonNode::disposeStorage`.
    JsonNodeFieldNames* fieldNames_;

    JsonNode(Type type);
    void copyFrom(const JsonNode& other);
    void disposeStorage();
    long indexOfField(const String& fieldName) const;
};

#endif
