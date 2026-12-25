#include <gtest/gtest.h>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/Entity.h"
#include "vsdk/toolkit/common/EntityListener.h"
#include "vsdk/toolkit/environment/geometry/volume/Cone.h"
#include "java/lang/NumberFormatException.h"
#include "vsdk/toolkit/environment/geometry/volume/Sphere.h"

namespace {

class RecordingListener : public EntityListener {
public:
    int updated = 0;
    int deleted = 0;
    Entity *lastSource = nullptr;

    virtual void notifyEntityEvent(const EntityEvent &event) override {
        lastSource = event.getSource();
        if ( event.getType() == EntityEvent::UPDATED ) {
            updated++;
        }
        else {
            deleted++;
        }
    }
};

}

TEST(EntityTest, GeometryConstructorsDeclareControlSpecifications) {
    // 1. Arrange
    Sphere sphere(1.0);
    Cone cone(1.0, 0.0, 2.0);
    Entity entity;

    // Action
    const long size1 = sphere.getControlSpecifications().size();
    const bool equal1 =
        sphere.getControlSpecifications().get(0).equals("double;radius;(0, INFINITE)");
    const long size2 = cone.getControlSpecifications().size();
    const bool equal2 =
        cone.getControlSpecifications().get(0).equals("double;bottomRadius;(0, INFINITE)");
    const bool equal3 =
        cone.getControlSpecifications().get(1).equals("double;topRadius;[0, INFINITE)");
    const bool equal4 =
        cone.getControlSpecifications().get(2).equals("double;height;(0, INFINITE)");
    const long size3 = entity.getControlSpecifications().size();

    // Assert
    ASSERT_EQ(1, size1);
    EXPECT_TRUE(equal1);
    ASSERT_EQ(3, size2);
    EXPECT_TRUE(equal2);
    EXPECT_TRUE(equal3);
    EXPECT_TRUE(equal4);
    EXPECT_EQ(0, size3);
}

TEST(EntityTest, SemanticAccessorsForSphereAndCone) {
    // 1. Arrange
    Sphere sphere(1.0);
    sphere.setRadius(2.5);
    Cone cone(1.0, 0.5, 2.0);
    cone.setBottomRadius(3.0);
    cone.setTopRadius(0.0);

    // Action
    cone.setHeight(4.0);

    // Assert
    EXPECT_DOUBLE_EQ(2.5, sphere.getRadius());
    EXPECT_DOUBLE_EQ(6.25, sphere.getRadiusSquared());
    EXPECT_DOUBLE_EQ(3.0, cone.getBottomRadius());
    EXPECT_DOUBLE_EQ(0.0, cone.getTopRadius());
    EXPECT_DOUBLE_EQ(4.0, cone.getHeight());
}

TEST(EntityTest, UpdateAndDisposeNotifySubscribers) {
    // 1. Arrange
    RecordingListener listener;
    Sphere sphere(1.0);
    sphere.addEntityListener(&listener);
    sphere.addEntityListener(&listener);

    // Action
    sphere.update();

    // Assert
    EXPECT_EQ(1, listener.updated);
    EXPECT_EQ(&sphere, listener.lastSource);

    // Action
    sphere.dispose();
    sphere.update();

    // Assert
    EXPECT_EQ(1, listener.deleted);
    EXPECT_EQ(1, listener.updated);
}

TEST(EntityTest, DestructorEmitsDeleted) {
    // 1. Arrange
    RecordingListener listener;

    // Action
    {
        Cone cone(1.0, 0.0, 2.0);
        cone.addEntityListener(&listener);
    }

    // Assert
    EXPECT_EQ(1, listener.deleted);
}

TEST(EntityTest, CopiesKeepSpecificationsButNotSubscribers) {
    // 1. Arrange
    RecordingListener listener;
    Sphere original(1.0);
    original.addEntityListener(&listener);

    Sphere copy(original);

    // Action
    copy.update();

    // Assert
    EXPECT_EQ(0, listener.updated);
    EXPECT_EQ(1, copy.getControlSpecifications().size());

    // Action
    original.removeEntityListener(&listener);
    original.update();

    // Assert
    EXPECT_EQ(0, listener.updated);
}

namespace {

/// Leaves the entity at its first notification
class LeavingListener : public EntityListener {
public:
    int notifications = 0;

    virtual void notifyEntityEvent(const EntityEvent &event) override {
        notifications++;
        event.getSource()->removeEntityListener(this);
    }
};

/// An attribute of each type that the editors know
class EditableEntity : public Entity {
private:
    long count;
    float weight;
    double radius;

public:
    EditableEntity() : count(1), weight(1.0f), radius(1.0) {
        addControlSpecification("long; count ;[0, 10]", &EditableEntity::getCount, &EditableEntity::setCount);
        addControlSpecification("float;weight", &EditableEntity::getWeight, &EditableEntity::setWeight);
        addControlSpecification("radius", &EditableEntity::getRadius, &EditableEntity::setRadius);
    }

    long getCount() const { return count; }
    void setCount(long value) { count = value; }
    // Not constant: this kind of accessor is supported, too
    float getWeight() { return weight; }
    void setWeight(float value) { weight = value; }
    double getRadius() const { return radius; }
    void setRadius(double value) { radius = value; }
};

}

TEST(EntityTest, given_newEntity_when_queried_then_documentedDefaultsAreReturned) {
    // 1. Arrange
    Entity entity;

    // Action
    const int size = entity.getSizeInBytes();
    java::ArrayList<java::String> &specifications = entity.getControlSpecifications();
    specifications.add("double;Radius;(0, 1]");

    // Assert
    EXPECT_EQ(0, size);
    EXPECT_EQ(&specifications, &entity.getControlSpecifications());
    ASSERT_EQ(1, entity.getControlSpecifications().size());
    EXPECT_STREQ("double;Radius;(0, 1]", entity.getControlSpecifications().get(0).c_str());
    EXPECT_EQ(nullptr, entity.getControlAccessor("Radius"));
}

TEST(EntityTest, given_controlSpecifications_when_replacedAndAssigned_then_theyAreCopied) {
    // 1. Arrange
    Entity entity;
    Entity assigned;
    java::ArrayList<java::String> replacement;
    replacement.add("int;Sides;[3, 10]");

    // Action
    entity.setControlSpecifications(replacement);
    replacement.add("int;Other;[3, 10]");
    assigned = entity;
    Entity &same = assigned;
    assigned = same;
    entity.getControlSpecifications().clear();

    // Assert
    ASSERT_EQ(1, assigned.getControlSpecifications().size());
    EXPECT_STREQ("int;Sides;[3, 10]", assigned.getControlSpecifications().get(0).c_str());
    EXPECT_EQ(0, entity.getControlSpecifications().size());
}

TEST(EntityTest, given_listenerThatLeavesWhileNotified_when_updated_then_theOthersAreStillNotified) {
    // 1. Arrange
    Entity entity;
    LeavingListener leaving;
    RecordingListener staying;
    entity.addEntityListener(&leaving);
    entity.addEntityListener(&staying);

    // Action
    entity.update();
    entity.update();

    // Assert
    EXPECT_EQ(1, leaving.notifications);
    EXPECT_EQ(2, staying.updated);
    entity.removeEntityListener(&staying);
}

TEST(EntityTest, given_removedOrUnknownListener_when_updated_then_nothingIsNotified) {
    // 1. Arrange
    Entity entity;
    RecordingListener listener;

    // Action
    entity.removeEntityListener(&listener);
    entity.addEntityListener(nullptr);
    entity.addEntityListener(&listener);
    entity.removeEntityListener(&listener);
    entity.update();

    // Assert
    EXPECT_EQ(0, listener.updated);
}

/// The name of an attribute is written without the spaces around it
TEST(EntityTest, given_controlAccessor_when_written_then_theAttributeChanges) {
    // 1. Arrange
    EditableEntity entity;
    Entity other;
    java::String text;
    const EntityControlAccessor *count = entity.getControlAccessor("count");
    const EntityControlAccessor *weight = entity.getControlAccessor("weight");
    ASSERT_NE(nullptr, count);
    ASSERT_NE(nullptr, weight);

    // Action
    const bool countWritten = count->writeValue(entity, "9000000000");
    const bool weightWritten = weight->writeValue(entity, "0.5");
    const bool countRead = count->readValue(entity, text);

    // Assert
    EXPECT_TRUE(countWritten);
    EXPECT_TRUE(weightWritten);
    EXPECT_TRUE(countRead);
    EXPECT_STREQ("9000000000", text.c_str());
    EXPECT_EQ(9000000000L, entity.getCount());
    EXPECT_EQ(0.5f, entity.getWeight());
    EXPECT_STREQ("long", count->getType());
    EXPECT_STREQ("float", weight->getType());
    EXPECT_EQ(12.0, count->parseValue("12"));
    // An entity of another class does not have the attribute
    EXPECT_FALSE(count->writeValue(other, "1"));
    EXPECT_FALSE(count->readValue(other, text));
    EXPECT_THROW(count->writeValue(entity, "1.5"), java::NumberFormatException);
    // A specification without a name has no attribute
    EXPECT_EQ(nullptr, entity.getControlAccessor("radius"));
}
