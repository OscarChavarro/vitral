#include <stddef.h>
#include <stdlib.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/StringBuilder.h"
#include "java/util/ArrayList.txx"
#include "jackson/databind/JsonNode.h"

/**
turboc port note: grows by 4 elements, not by the default chunk of 100, as
each JSON array would take 100 nodes at once and the GUI files (166 arrays in
english.json) do not fit in the 640 KB of real mode. The storages declare
their copy constructors, as the ones that Turbo C++ 3.0 synthesizes leave
the copies empty.
*/
class JsonNodeArrayStorage : public ArrayList<JsonNode> {
public:
    JsonNodeArrayStorage() : ArrayList<JsonNode>(4) {}
    JsonNodeArrayStorage(const JsonNodeArrayStorage& other) : ArrayList<JsonNode>(other) {}
};

/**
turboc port note: the names of the fields grow by 4 too (most objects have
up to 4 fields), to fit the GUI files in real mode.
*/
class JsonNodeFieldNames : public ArrayList<String> {
public:
    JsonNodeFieldNames() : ArrayList<String>(4) {}
    JsonNodeFieldNames(const JsonNodeFieldNames& other) : ArrayList<String>(other) {}
};

static const ArrayList<String> NO_FIELD_NAMES;

const JsonNode JsonNode::MISSING_NODE(JsonNode::MISSING);

/**
As Jackson's `NumberInput.parseAsDouble`: the number of a text around its
blanks, or the default value if it is not a number.
*/
static double
parseAsDouble(const String& text, double defaultValue)
{
    String trimmed = text.trim();
    if ( trimmed.isEmpty() ) {
        return defaultValue;
    }
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* startRef = trimmed.c_str();
    /// BORROW: place inside the parsed text; valid in this function; never deleted here.
    char* endRef = NULL;
    double value = strtod(startRef, &endRef);
    if ( (const char*)endRef != startRef + trimmed.length() ) {
        return defaultValue;
    }
    return value;
}

JsonNode::JsonNode(Type type)
    : type_(type)
    , boolValue_(FALSE)
    , numberValue_(0.0)
    , stringValue_("")
    , children_(NULL)
    , fieldNames_(NULL)
{
    if ( type_ == ARRAY || type_ == OBJECT ) {
        children_ = new JsonNodeArrayStorage();
    }
    if ( type_ == OBJECT ) {
        fieldNames_ = new JsonNodeFieldNames();
    }
}

JsonNode::JsonNode()
    : type_(NULL_VALUE)
    , boolValue_(FALSE)
    , numberValue_(0.0)
    , stringValue_("")
    , children_(NULL)
    , fieldNames_(NULL) {}

JsonNode::JsonNode(const JsonNode& other)
    : type_(NULL_VALUE)
    , boolValue_(FALSE)
    , numberValue_(0.0)
    , stringValue_("")
    , children_(NULL)
    , fieldNames_(NULL)
{
    copyFrom(other);
}

JsonNode&
JsonNode::operator=(const JsonNode& other)
{
    if ( this != &other ) {
        copyFrom(other);
    }
    return *this;
}

JsonNode::~JsonNode()
{
    disposeStorage();
}

JsonNode JsonNode::newNull() { JsonNode node(NULL_VALUE); return node; }

JsonNode
JsonNode::newBoolean(BOOLEAN value)
{
    JsonNode node(BOOLEAN_VALUE);
    node.boolValue_ = value;
    return node;
}

JsonNode
JsonNode::newNumber(double value)
{
    JsonNode node(NUMBER);
    node.numberValue_ = value;
    return node;
}

JsonNode
JsonNode::newIntegralNumber(long value)
{
    JsonNode node(NUMBER);
    node.numberValue_ = (double)value;
    StringBuilder digits;
    digits.append(value);
    node.stringValue_ = digits.toString();
    return node;
}

JsonNode
JsonNode::newString(const String& value)
{
    JsonNode node(STRING);
    node.stringValue_ = value;
    return node;
}

JsonNode JsonNode::newArray() { JsonNode node(ARRAY); return node; }
JsonNode JsonNode::newObject() { JsonNode node(OBJECT); return node; }

const JsonNode& JsonNode::missingNode() { return MISSING_NODE; }

JsonNode::Type JsonNode::type() const { return type_; }
BOOLEAN JsonNode::isNull() const { return type_ == NULL_VALUE; }
BOOLEAN JsonNode::isBoolean() const { return type_ == BOOLEAN_VALUE; }
BOOLEAN JsonNode::isNumber() const { return type_ == NUMBER; }
BOOLEAN JsonNode::isString() const { return type_ == STRING; }
BOOLEAN JsonNode::isArray() const { return type_ == ARRAY; }
BOOLEAN JsonNode::isObject() const { return type_ == OBJECT; }
BOOLEAN JsonNode::isMissingNode() const { return type_ == MISSING; }

BOOLEAN
JsonNode::isIntegralNumber() const
{
    return type_ == NUMBER && !stringValue_.isEmpty();
}

BOOLEAN
JsonNode::asBoolean(BOOLEAN defaultValue) const
{
    if ( isBoolean() ) {
        return boolValue_;
    }
    if ( isIntegralNumber() ) {
        return numberValue_ != 0.0;
    }
    if ( isString() ) {
        String text = stringValue_.trim();
        if ( text.equals("true") ) {
            return TRUE;
        }
        if ( text.equals("false") ) {
            return FALSE;
        }
    }
    return defaultValue;
}

double
JsonNode::asDouble(double defaultValue) const
{
    if ( isNumber() ) {
        return numberValue_;
    }
    if ( isBoolean() ) {
        return boolValue_ ? 1.0 : 0.0;
    }
    if ( isString() ) {
        return parseAsDouble(stringValue_, defaultValue);
    }
    return defaultValue;
}

int
JsonNode::asInt(int defaultValue) const
{
    if ( isNumber() || isBoolean() ) {
        return (int)((long)asDouble(0.0));
    }
    if ( isString() ) {
        return (int)parseAsDouble(stringValue_, defaultValue);
    }
    return defaultValue;
}

String
JsonNode::asText() const
{
    if ( type_ == STRING ) {
        return stringValue_;
    }
    if ( type_ == NUMBER ) {
        if ( isIntegralNumber() ) {
            return stringValue_;
        }
        StringBuilder text;
        text.append(numberValue_);
        return text.toString();
    }
    if ( type_ == BOOLEAN_VALUE && boolValue_ ) {
        return String("true");
    }
    if ( type_ == BOOLEAN_VALUE ) {
        return String("false");
    }
    if ( type_ == NULL_VALUE ) {
        return String("null");
    }
    return String("");
}

String
JsonNode::asText(const String& defaultValue) const
{
    if ( isNull() || isMissingNode() ) {
        return defaultValue;
    }
    return asText();
}

long
JsonNode::size() const
{
    if ( children_ == NULL ) {
        return 0;
    }
    return children_->size();
}

const JsonNode*
JsonNode::get(long index) const
{
    if ( !isArray() || index < 0 || index >= children_->size() ) {
        return NULL;
    }
    return &children_->get(index);
}

const JsonNode*
JsonNode::get(const String& fieldName) const
{
    long index = indexOfField(fieldName);
    if ( index < 0 ) {
        return NULL;
    }
    return &children_->get(index);
}

const JsonNode&
JsonNode::path(long index) const
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* nodeRef = get(index);
    return nodeRef != NULL ? *nodeRef : MISSING_NODE;
}

const JsonNode&
JsonNode::path(const String& fieldName) const
{
    /// BORROW: result of `JsonNode::get`; valid in this function; never deleted here.
    const JsonNode* nodeRef = get(fieldName);
    return nodeRef != NULL ? *nodeRef : MISSING_NODE;
}

Iterator<String>
JsonNode::fieldNames() const
{
    if ( fieldNames_ == NULL ) {
        return NO_FIELD_NAMES.iterator();
    }
    return fieldNames_->iterator();
}

void
JsonNode::add(const JsonNode& value)
{
    if ( isArray() ) {
        children_->add(value);
    }
}

void
JsonNode::put(const String& fieldName, const JsonNode& value)
{
    if ( !isObject() ) {
        return;
    }
    long index = indexOfField(fieldName);
    if ( index >= 0 ) {
        children_->set(index, value);
        return;
    }
    fieldNames_->add(fieldName);
    children_->add(value);
}

long
JsonNode::indexOfField(const String& fieldName) const
{
    if ( fieldNames_ == NULL ) {
        return -1;
    }
    for ( long i = 0; i < fieldNames_->size(); i++ ) {
        if ( fieldNames_->get(i).equals(fieldName) ) {
            return i;
        }
    }
    return -1;
}

void
JsonNode::copyFrom(const JsonNode& other)
{
    if ( this == &other ) {
        return;
    }
    disposeStorage();
    type_ = other.type_;
    boolValue_ = other.boolValue_;
    numberValue_ = other.numberValue_;
    stringValue_ = other.stringValue_;
    if ( other.children_ != NULL ) {
        children_ = new JsonNodeArrayStorage(*other.children_);
    }
    if ( other.fieldNames_ != NULL ) {
        fieldNames_ = new JsonNodeFieldNames(*other.fieldNames_);
    }
}

void
JsonNode::disposeStorage()
{
    delete children_;
    children_ = NULL;
    delete fieldNames_;
    fieldNames_ = NULL;
}
