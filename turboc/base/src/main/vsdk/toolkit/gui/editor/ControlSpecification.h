#ifndef __CONTROL_SPECIFICATION__
#define __CONTROL_SPECIFICATION__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"

/**
Parsed form of one control specification string, as stored in
`Entity::getControlSpecifications()`. The string format is
"type;name;valid interval", for example "double;radius;(0, INFINITE)".

The name identifies the pair of accessors the entity registered for the
attribute with `Entity::addControlSpecification` (in Java, the methods
`getRadius()` and `setRadius(value)` found by reflection). In the interval,
"[" and "]" denote inclusive limits, while "(" and ")" denote exclusive
limits. The words "INFINITE" and "-INFINITE" denote unbounded limits. The
interval part may be omitted, meaning that any value is valid.
*/
class ControlSpecification {
public:
    /// BORROW: string constant; never deleted.
    static const char *const INFINITE;

private:
    String type;
    String name;
    String intervalText;
    double lowerBound;
    double upperBound;
    BOOLEAN lowerInclusive;
    BOOLEAN upperInclusive;

    ControlSpecification(const String &type, const String &name,
        const String &intervalText, double lowerBound,
        double upperBound, BOOLEAN lowerInclusive, BOOLEAN upperInclusive);

    /// BORROW: `reasonRef`: valid during the call; never deleted here.
    static void reportMalformed(const String &specification,
                                const char *reasonRef);

public:
    /**
    Parses a control specification string.
    @param specification string in "type;name;valid interval" format
    @return the parsed specification (owned by the caller), or null if the
    string is malformed
    */
    /// OWN (return): new object; the caller deletes it.
    static ControlSpecification *parse(const String &specification);

    /**
    @return the type name, for example "double"
    */
    const String &getType() const { return type; }

    /**
    @return the attribute name, for example "radius"
    */
    const String &getName() const { return name; }

    /**
    @return the attribute name with its first letter in upper case, as used
    in accessor names and GUI labels, for example "Radius"
    */
    String getLabel() const;

    /**
    @return the interval as written in the specification, or an empty string
    when the value is unbounded
    */
    const String &getIntervalText() const { return intervalText; }

    /**
    @param value value to test
    @return true if the value lies inside the valid interval
    */
    BOOLEAN contains(double value) const;
};

#endif
