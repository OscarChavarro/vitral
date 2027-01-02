package interiors.rules;

import interiors.model.Element;
import interiors.model.Environment;
import java.util.HashSet;
import java.util.Set;

/** What every environment fulfills, after a command and when it is read from a file */
public final class EnvironmentRules
{
    private EnvironmentRules()
    {
    }

    /** @throws InvalidCommandException for the first rule that is broken */
    public static void check(Environment environment)
    {
        checkSettings(environment);
        MaterialRules.check(environment);
        checkIds(environment);
        SpaceRules.check(environment);
        PartitionRules.check(environment);
        OpeningRules.check(environment);
        ContentRules.check(environment);
    }

    private static void checkSettings(Environment environment)
    {
        if ( environment.schemaVersion() != Environment.SCHEMA_VERSION ) {
            throw new InvalidCommandException(Rule.MALFORMED, "The schema version is " +
                environment.schemaVersion() + ", and this program knows the " + Environment.SCHEMA_VERSION);
        }
        checkName(environment.name(), "The environment");
        Range.THICKNESS.check(environment.wallThickness(), "The thickness of the walls");
        Range.THICKNESS.check(environment.floorThickness(), "The thickness of the floor");
        Range.THICKNESS.check(environment.ceilingThickness(), "The thickness of the ceiling");
        Range.HEIGHT.check(environment.defaultHeight(), "The default height");
    }

    private static void checkIds(Environment environment)
    {
        Set<String> ids = new HashSet<>();
        for ( Element element : environment.elements() ) {
            String id = element.id();
            if ( id == null || !id.matches("[a-z]+-[0-9]{1,9}") ) {
                throw new InvalidCommandException(Rule.MALFORMED, "An element has the id " + id);
            }
            if ( !ids.add(id) ) {
                throw new InvalidCommandException(Rule.DUPLICATED_ID, "Two elements are " + id, id);
            }
            if ( Integer.parseInt(id.substring(id.indexOf('-') + 1)) >= environment.nextId() ) {
                throw new InvalidCommandException(Rule.MALFORMED,
                    "The next id, " + environment.nextId() + ", is not after " + id, id);
            }
            checkName(element.name(), id);
        }
    }

    static void checkName(String name, String owner)
    {
        if ( name == null || name.isBlank() || name.length() > 200 ) {
            throw new InvalidCommandException(Rule.MALFORMED, owner + " needs a name of 1 to 200 letters");
        }
    }

    /** @throws InvalidCommandException when a value that is needed was not given */
    static void checkPresent(Object value, String label, String element)
    {
        if ( value == null ) {
            throw new InvalidCommandException(Rule.MALFORMED, element + " has no " + label, element);
        }
    }
}
