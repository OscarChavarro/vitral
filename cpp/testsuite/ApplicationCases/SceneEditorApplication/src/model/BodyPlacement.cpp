#include <cmath>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "model/BodyPlacement.h"

const double BodyPlacement::ORTHOGONALITY_TOLERANCE = 1.0e-9;

bool BodyPlacement::isEditable(const SimpleBody* body)
{
    return body->supportsDecomposedPlacement();
}

bool BodyPlacement::decomposeIfPossible(SimpleBody* body)
{
    if ( isEditable(body) ) {
        return true;
    }
    Matrix4x4d forward = body->getAffinePlacement();
    Vector3Dd axes[3];
    double scales[3];
    for ( int j = 0; j < 3; j++ ) {
        axes[j] = Vector3Dd(forward.get(0, j), forward.get(1, j), forward.get(2, j));
        scales[j] = axes[j].length();
        if ( scales[j] <= VSDK::EPSILON ) {
            return false;
        }
    }
    for ( int i = 0; i < 3; i++ ) {
        for ( int j = i + 1; j < 3; j++ ) {
            if ( std::fabs(axes[i].dotProduct(axes[j])) >
                 ORTHOGONALITY_TOLERANCE * scales[i] * scales[j] ) {
                return false;
            }
        }
    }
    if ( forward.withoutTranslation().determinant() <= 0.0 ) {
        // A mirror: no rotation with positive scales gives it
        return false;
    }
    Matrix4x4d rotation;
    for ( int j = 0; j < 3; j++ ) {
        rotation = rotation.withVal(0, j, axes[j].x() / scales[j]);
        rotation = rotation.withVal(1, j, axes[j].y() / scales[j]);
        rotation = rotation.withVal(2, j, axes[j].z() / scales[j]);
    }
    Vector3Dd position = forward.extractTranslation();
    body->resetAffinePlacement();
    body->setScale(Vector3Dd(scales[0], scales[1], scales[2]));
    body->setRotation(rotation);
    body->setPosition(position);
    return true;
}

Matrix4x4d BodyPlacement::editableRotation(const SimpleBody* body)
{
    return isEditable(body) ? body->getRotation() : Matrix4x4d();
}

Vector3Dd BodyPlacement::editableScale(const SimpleBody* body)
{
    return isEditable(body) ? body->getScale() : Vector3Dd(1, 1, 1);
}

void BodyPlacement::copy(const SimpleBody* from, SimpleBody* to)
{
    if ( isEditable(from) ) {
        if ( !isEditable(to) ) {
            to->resetAffinePlacement();
        }
        to->setPosition(from->getPosition());
        to->setRotation(from->getRotation());
        to->setScale(from->getScale());
        return;
    }
    Matrix4x4d forward;
    Matrix4x4d inverse;
    from->queryAffinePlacement(forward, inverse);
    to->setAffinePlacement(forward, inverse);
}
