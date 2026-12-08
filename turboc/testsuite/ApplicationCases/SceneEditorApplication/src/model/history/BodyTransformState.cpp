#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "model/BodyPlacement.h"
#include "model/history/BodyTransformState.h"

BodyTransformState::BodyTransformState(SimpleBody* body)
    : body(body), position(body->getPosition()),
      rotation(BodyPlacement::editableRotation(body)),
      scale(BodyPlacement::editableScale(body)),
      affine(!BodyPlacement::isEditable(body))
{
    if ( affine ) {
        body->queryAffinePlacement(forward, inverse);
    }
}

BodyTransformState* BodyTransformState::capture(SimpleBody* body)
{
    return new BodyTransformState(body);
}

Entity* BodyTransformState::getEntity() const
{
    return body;
}

void BodyTransformState::restore() const
{
    if ( affine ) {
        body->setAffinePlacement(forward, inverse);
        return;
    }
    if ( !BodyPlacement::isEditable(body) ) {
        body->resetAffinePlacement();
    }
    body->setScale(scale);
    // The inverse rotation is derived from this one
    body->setRotation(rotation);
    body->setPosition(position);
}

BOOLEAN BodyTransformState::isSameState(const EntityTransformState* other) const
{
    const BodyTransformState* state =
        (other != NULL && other->instanceOf(BodyTransformState::CLASS) ? (const BodyTransformState*)other : NULL);
    if ( state == NULL ) {
        return FALSE;
    }
    if ( state->affine || affine ) {
        return state->body == body && state->affine == affine &&
            state->forward.equals(forward) && state->inverse.equals(inverse);
    }
    return state->body == body &&
        state->position.equals(position) &&
        state->rotation.equals(rotation) &&
        state->scale.equals(scale);
}

EntityTransformState* BodyTransformState::clone() const
{
    return new BodyTransformState(*this);
}

const Class BodyTransformState::CLASS = { "BodyTransformState", &EntityTransformState::CLASS };

const Class *
BodyTransformState::getClass() const
{
    return &CLASS;
}
