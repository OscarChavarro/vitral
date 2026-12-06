#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/VitralTest.h"

#include <string.h>

#include "java/lang/Double.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityControlAccessor.h"
#include "vsdk/toolkit/common/EntityEvent.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"
#include "vsdk/toolkit/gui/editor/ControlSpecification.h"
#include "vsdk/toolkit/gui/editor/GenericEditor.h"
#include "vsdk/toolkit/gui/editor/GenericEditorListener.h"

/**
Turbo C++ port of
`java/base/src/test/vsdk/toolkit/gui/editor/GenericEditorTest.java`, with
the tests of the C++ port for copied and destroyed entities.
The control specifications, and the editor built from them, which reads
and writes the entity attributes through their accessors.
*/

/** Records the presentation hooks instead of creating widgets. */
class RecordingEditor : public GenericEditor {
public:
    ArrayList<String> controls;
    BOOLEAN hasMessage;
    String message;
    String clearedMessage;

    RecordingEditor() : hasMessage(FALSE)
    {
    }

    const ControlSpecification *at(long int i) const
    {
        return specifications.get(i);
    }

    /// The controls as "Label=value" texts separated by commas
    String controlsText() const
    {
        String text;
        long int i;
        for ( i = 0; i < controls.size(); i++ ) {
            if ( i > 0 ) {
                text += ",";
            }
            text += controls.get(i);
        }
        return text;
    }

protected:
    virtual void beginBuild(const String &)
    {
        controls.clear();
    }

    virtual void addControl(const ControlSpecification *specification,
                            const String &value)
    {
        controls.add(specification->getLabel() + "=" + value);
    }

    virtual void endBuild()
    {
    }

    virtual void showValidationMessage(const char *text)
    {
        hasMessage = text != NULL;
        message = text != NULL ? text : "";
    }

    virtual void setControlValue(const ControlSpecification *specification,
                                 const String &value)
    {
        String prefix = specification->getLabel() + "=";
        long int i;
        for ( i = 0; i < controls.size(); i++ ) {
            if ( controls.get(i).startsWith(prefix.c_str()) ) {
                controls.get(i) = prefix + value;
            }
        }
    }

    virtual void clearControls(const String &text)
    {
        controls.clear();
        clearedMessage = text;
    }
};

class CountingListener : public GenericEditorListener {
public:
    ArrayList<Entity *> changed;

    virtual void notifyEntityChanged(Entity *entity)
    {
        changed.add(entity);
    }
};

/**
Entity with accessors of every supported type, one of them non-const, and
specifications that the editor skips: a type that does not match the
accessors, an attribute without accessors, an unsupported type and a
malformed specification.
*/
class Counters : public Entity {
private:
    int count;
    long long total;
    float ratio;
    double weight;

public:
    static const Class CLASS;
    virtual const Class *getClass() const { return &CLASS; }

    Counters() : count(1), total(10), ratio(0.1f), weight(0.0)
    {
        // Turbo C++ 3.0 crashes with the new of a template class as an
        // argument
        MemberEntityControlAccessor<Counters, int> *countAccessor =
            new MemberEntityControlAccessor<Counters, int>(
                &Counters::getCount, &Counters::setCount);
        MemberEntityControlAccessor<Counters, long long> *totalAccessor =
            new MemberEntityControlAccessor<Counters, long long>(
                &Counters::getTotal, &Counters::setTotal);
        MemberEntityControlAccessor<Counters, float> *ratioAccessor =
            new MemberEntityControlAccessor<Counters, float>(
                &Counters::getRatio, &Counters::setRatio);
        MemberEntityControlAccessor<Counters, double> *weightAccessor =
            new MemberEntityControlAccessor<Counters, double>(
                &Counters::getWeight, &Counters::setWeight);
        addControlSpecification("int;count;[1, 10]", countAccessor);
        addControlSpecification("long;total", totalAccessor);
        addControlSpecification("float;ratio;[0, 1]", ratioAccessor);
        // Type mismatch with the accessors: skipped by the editor
        addControlSpecification("int;weight", weightAccessor);
        // No accessors registered: skipped by the editor
        getControlSpecifications().add("double;missing");
        // Unsupported type and malformed specification: skipped too
        getControlSpecifications().add("string;label");
        getControlSpecifications().add("double");
    }

    int getCount() const { return count; }
    void setCount(int value) { count = value; }
    long long getTotal() { return total; }
    void setTotal(long long value) { total = value; }
    float getRatio() const { return ratio; }
    void setRatio(float value) { ratio = value; }
    double getWeight() const { return weight; }
    void setWeight(double value) { weight = value; }
};

const Class Counters::CLASS = { "Counters", &Entity::CLASS };

TEST(GenericEditorTest, ParsesOpenAndClosedIntervals)
{
    // Action
    ControlSpecification *open = ControlSpecification::parse(
        "double;radius;(0, INFINITE)");
    ControlSpecification *closed = ControlSpecification::parse(
        "int;count;[1, 10]");
    ControlSpecification *unbounded = ControlSpecification::parse(
        "double;offset");

    // Assert
    ASSERT_TRUE(open != NULL);
    EXPECT_TRUE(open->getType().equals("double"));
    EXPECT_TRUE(open->getName().equals("radius"));
    EXPECT_TRUE(open->getLabel().equals("Radius"));
    EXPECT_FALSE(open->contains(0.0));
    EXPECT_FALSE(open->contains(-1.0));
    EXPECT_TRUE(open->contains(1e-9));
    EXPECT_TRUE(open->contains(1e300));
    delete open;
    ASSERT_TRUE(closed != NULL);
    EXPECT_TRUE(closed->contains(1));
    EXPECT_TRUE(closed->contains(10));
    EXPECT_FALSE(closed->contains(0));
    EXPECT_FALSE(closed->contains(11));
    delete closed;
    ASSERT_TRUE(unbounded != NULL);
    EXPECT_TRUE(unbounded->contains(-1e300));
    delete unbounded;
}

TEST(GenericEditorTest, RejectsMalformedSpecifications)
{
    // Action
    ControlSpecification *parsed1 = ControlSpecification::parse("double");
    ControlSpecification *parsed2 =
        ControlSpecification::parse("double;radius;0, 1");
    ControlSpecification *parsed3 =
        ControlSpecification::parse("double;radius;(1, 0)");
    ControlSpecification *parsed4 =
        ControlSpecification::parse("double;radius;(a, 1)");

    // Assert
    EXPECT_TRUE(parsed1 == NULL);
    EXPECT_TRUE(parsed2 == NULL);
    EXPECT_TRUE(parsed3 == NULL);
    EXPECT_TRUE(parsed4 == NULL);
}

TEST(GenericEditorTest, EditsSphereRadiusThroughAccessors)
{
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    CountingListener listener;
    editor.setListener(&listener);

    // Action
    editor.build(&sphere);

    // Assert
    EXPECT_STREQ("Radius=1.0", editor.controlsText().c_str());

    // Action
    BOOLEAN updated1 = editor.updateValue(editor.at(0), "2.5");

    // Assert
    EXPECT_TRUE(updated1);
    EXPECT_DOUBLE_EQ(2.5, sphere.getRadius());
    EXPECT_DOUBLE_EQ(6.25, sphere.getRadiusSquared());
    EXPECT_EQ(listener.changed.size(), 1L);
    EXPECT_FALSE(editor.hasMessage);

    // Action
    BOOLEAN updated2 = editor.updateValue(editor.at(0), "0");
    BOOLEAN updated3 = editor.updateValue(editor.at(0), "-3");
    BOOLEAN updated4 = editor.updateValue(editor.at(0), "abc");

    // Assert
    EXPECT_FALSE(updated2);
    EXPECT_FALSE(updated3);
    EXPECT_FALSE(updated4);
    EXPECT_DOUBLE_EQ(2.5, sphere.getRadius());
    EXPECT_EQ(listener.changed.size(), 1L);
    EXPECT_TRUE(editor.hasMessage);
}

TEST(GenericEditorTest, EditsConeAttributesThroughAccessors)
{
    // 1. Arrange
    Cone cone(1.0, 0.0, 2.0);
    RecordingEditor editor;

    // Action
    editor.build(&cone);

    // Assert
    EXPECT_STREQ("BottomRadius=1.0,TopRadius=0.0,Height=2.0",
        editor.controlsText().c_str());

    // Action
    const ControlSpecification *bottom = editor.at(0);
    const ControlSpecification *top = editor.at(1);
    const ControlSpecification *height = editor.at(2);
    BOOLEAN updated1 = editor.updateValue(bottom, "0");
    BOOLEAN updated2 = editor.updateValue(top, "0");
    BOOLEAN updated3 = editor.updateValue(top, "0.5");
    BOOLEAN updated4 = editor.updateValue(height, "0");
    BOOLEAN updated5 = editor.updateValue(height, "3");

    // Assert
    EXPECT_FALSE(updated1);
    EXPECT_TRUE(updated2);
    EXPECT_TRUE(updated3);
    EXPECT_FALSE(updated4);
    EXPECT_TRUE(updated5);
    EXPECT_DOUBLE_EQ(1.0, cone.getBottomRadius());
    EXPECT_DOUBLE_EQ(0.5, cone.getTopRadius());
    EXPECT_DOUBLE_EQ(3.0, cone.getHeight());
}

TEST(GenericEditorTest, EditsEveryAccessorType)
{
    // 1. Arrange
    Counters counters;
    RecordingEditor editor;

    // Action
    editor.build(&counters);

    // Assert
    EXPECT_STREQ("Count=1,Total=10,Ratio=0.1", editor.controlsText().c_str());

    // Action
    // C++ port note: a `long long` of Turbo C++ 3.0 has 32 bits, so the
    // total there is the largest negative value of Java that fits in them
#ifdef VSDK_HAS_LONG_LONG
    const char *totalText = "-9000000000";
#else
    const char *totalText = "-900000000";
#endif
    BOOLEAN updated1 = editor.updateValue(editor.at(0), " 7 ");
    BOOLEAN updated2 = editor.updateValue(editor.at(0), "11");
    String outOfInterval = editor.message;
    BOOLEAN updated3 = editor.updateValue(editor.at(0), "2.5");
    String notAnInt = editor.message;
    BOOLEAN updated4 = editor.updateValue(editor.at(1), totalText);
    BOOLEAN updated5 = editor.updateValue(editor.at(2), "0.25");
    BOOLEAN updated6 = editor.updateValue(editor.at(2), "2");

    // Assert
    EXPECT_TRUE(updated1);
    EXPECT_FALSE(updated2);
    EXPECT_STREQ("Count must be in [1, 10].", outOfInterval.c_str());
    EXPECT_FALSE(updated3);
    EXPECT_STREQ("Count: \"2.5\" is not a valid int.", notAnInt.c_str());
    EXPECT_TRUE(updated4);
    EXPECT_TRUE(updated5);
    EXPECT_FALSE(updated6);
    EXPECT_EQ(counters.getCount(), 7);
    EXPECT_TRUE(String::valueOf(counters.getTotal()).equals(totalText));
    EXPECT_FLOAT_EQ(0.25f, counters.getRatio());
    EXPECT_STREQ((String("Count=7,Total=") + totalText + ",Ratio=0.25").c_str(),
        editor.controlsText().c_str());
}

TEST(GenericEditorTest, CopiedEntitiesKeepTheirAccessors)
{
    // 1. Arrange
    Sphere original(1.0);
    Sphere copy(original);
    copy.setRadius(3.0);
    RecordingEditor editor;

    // Action
    editor.build(&copy);

    // Assert
    EXPECT_STREQ("Radius=3.0", editor.controlsText().c_str());

    // Action
    BOOLEAN updated = editor.updateValue(editor.at(0), "4");

    // Assert
    EXPECT_TRUE(updated);
    EXPECT_DOUBLE_EQ(4.0, copy.getRadius());
    EXPECT_DOUBLE_EQ(1.0, original.getRadius());
}

TEST(GenericEditorTest, RefreshesControlsWhenEntityIsUpdated)
{
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;

    // Action
    editor.build(&sphere);

    // A change made by another tool, announced with update()
    sphere.setRadius(4.0);
    sphere.update();

    // Assert
    EXPECT_STREQ("Radius=4.0", editor.controlsText().c_str());
}

TEST(GenericEditorTest, ClearsControlsWhenEntityIsDisposed)
{
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    ControlSpecification *radius = ControlSpecification::parse(
        "double;radius;(0, INFINITE)");

    // Action
    editor.build(&sphere);

    sphere.dispose();

    // Assert
    EXPECT_TRUE(editor.isEntityDeleted());
    EXPECT_TRUE(editor.getEntity() == NULL);
    EXPECT_TRUE(editor.controls.isEmpty());
    EXPECT_STREQ("Entity deleted (Sphere).", editor.clearedMessage.c_str());

    // Action
    BOOLEAN updated = editor.updateValue(radius, "2");

    // Assert
    EXPECT_FALSE(updated);
    delete radius;
}

TEST(GenericEditorTest, ClearsControlsWhenEntityIsDestroyed)
{
    // 1. Arrange
    RecordingEditor editor;

    // Action
    {
        Cone cone(1.0, 0.0, 2.0);
        editor.build(&cone);
    }

    // Assert
    EXPECT_TRUE(editor.isEntityDeleted());
    EXPECT_STREQ("Entity deleted (Cone).", editor.clearedMessage.c_str());
}

TEST(GenericEditorTest, StopsListeningToPreviousEntity)
{
    // 1. Arrange
    Sphere first(1.0);
    Sphere second(2.0);
    RecordingEditor editor;

    // Action
    editor.build(&first);
    editor.build(&second);

    first.dispose();

    // Assert
    EXPECT_FALSE(editor.isEntityDeleted());
    EXPECT_STREQ("Radius=2.0", editor.controlsText().c_str());
}

TEST(GenericEditorTest, ReportsEntitiesWithoutSpecifications)
{
    // 1. Arrange
    RecordingEditor editor;
    Entity entity;

    // Action
    editor.build(&entity);

    // Assert
    EXPECT_TRUE(editor.controls.isEmpty());
    EXPECT_TRUE(editor.hasMessage);
}

TEST(GenericEditorTest, RejectsMoreMalformedSpecifications)
{
    // Action
    // C++ port note: a string is a value, so the null specification of Java
    // is not parsed here
    ControlSpecification *fourParts =
        ControlSpecification::parse("double;radius;[0, 1];x");
    ControlSpecification *emptyType = ControlSpecification::parse(" ;radius");
    ControlSpecification *emptyName =
        ControlSpecification::parse("double; ;[0, 1]");
    ControlSpecification *oneLimit =
        ControlSpecification::parse("double;radius;(0)");
    ControlSpecification *threeLimits =
        ControlSpecification::parse("double;radius;[0, 1, 2]");

    // Assert
    EXPECT_TRUE(fourParts == NULL);
    EXPECT_TRUE(emptyType == NULL);
    EXPECT_TRUE(emptyName == NULL);
    EXPECT_TRUE(oneLimit == NULL);
    EXPECT_TRUE(threeLimits == NULL);
}

TEST(GenericEditorTest, AcceptsNegativeInfinityAndRejectsNotANumber)
{
    // Action
    ControlSpecification *below = ControlSpecification::parse(
        "double;offset;[-INFINITE, 0]");
    ControlSpecification *above = ControlSpecification::parse(
        "double;offset;(0, +INFINITE)");
    ControlSpecification *unbounded = ControlSpecification::parse(
        "double;offset;");

    // Assert
    ASSERT_TRUE(below != NULL);
    EXPECT_STREQ("[-INFINITE, 0]", below->getIntervalText().c_str());
    EXPECT_TRUE(below->contains(-1e300));
    EXPECT_TRUE(below->contains(0));
    EXPECT_FALSE(below->contains(1));
    EXPECT_FALSE(below->contains(Double::NaN));
    delete below;
    ASSERT_TRUE(above != NULL);
    EXPECT_TRUE(above->contains(1e300));
    delete above;
    ASSERT_TRUE(unbounded != NULL);
    EXPECT_STREQ("", unbounded->getIntervalText().c_str());
    EXPECT_FALSE(unbounded->contains(Double::NaN));
    delete unbounded;
}

TEST(GenericEditorTest, BuildsAnEmptyEditorForANullEntity)
{
    // 1. Arrange
    RecordingEditor editor;

    // Action
    editor.build(NULL);

    // Assert
    EXPECT_TRUE(editor.controls.isEmpty());
    EXPECT_STREQ("No object to edit.", editor.message.c_str());
    EXPECT_TRUE(editor.getEntity() == NULL);
}

TEST(GenericEditorTest, ReportsAttributesThatCannotBeChanged)
{
    // 1. Arrange
    Sphere sphere(1.0);
    RecordingEditor editor;
    editor.build(&sphere);
    ControlSpecification *mass =
        ControlSpecification::parse("double;mass;[0, 10]");

    // Action
    // C++ port note: the text is a value, so the null text of Java is not
    // tried here
    BOOLEAN withoutSetter = editor.updateValue(mass, "1");
    String message = editor.message;
    BOOLEAN withoutSpecification = editor.updateValue(NULL, "1");

    // Assert
    EXPECT_FALSE(withoutSetter);
    EXPECT_STREQ("Mass cannot be changed.", message.c_str());
    EXPECT_FALSE(withoutSpecification);
    EXPECT_DOUBLE_EQ(1.0, sphere.getRadius());
    delete mass;
}

TEST(GenericEditorTest, IgnoresEventsOfOtherEntities)
{
    // 1. Arrange
    Sphere sphere(1.0);
    Sphere other(2.0);
    RecordingEditor editor;
    editor.build(&sphere);

    // Action
    // C++ port note: events are passed by reference, so the null event of
    // Java is not sent here
    editor.notifyEntityEvent(EntityEvent(&other, EntityEvent::DELETED));

    // Assert
    EXPECT_FALSE(editor.isEntityDeleted());
    EXPECT_TRUE(editor.getEntity() == &sphere);
    EXPECT_STREQ("Radius=1.0", editor.controlsText().c_str());
}

VITRAL_TEST_MAIN()
