#include <math.h>

#include "vsdk/toolkit/common/VSDK.h"
#include "vsdk/toolkit/environment/scene/SimpleBody.h"
#include "model/BodyPlacement.h"

const double BodyPlacement::ORTHOGONALITY_TOLERANCE = 1.0e-9;

BOOLEAN BodyPlacement::isEditable(const SimpleBody* body)
{
    return body->supportsDecomposedPlacement();
}

BOOLEAN BodyPlacement::decomposeIfPossible(SimpleBody* body)
{
    if ( isEditable(body) ) {
        return TRUE;
    }
    Matrix4x4d forward = body->getAffinePlacement();
    Vector3Dd axes[3];
    double scales[3];
    int j;
    for ( j = 0; j < 3; j++ ) {
        axes[j] = Vector3Dd(forward.get(0, j), forward.get(1, j), forward.get(2, j));
        scales[j] = axes[j].length();
        if ( scales[j] <= VSDK::EPSILON ) {
            return FALSE;
        }
    }
    for ( int i = 0; i < 3; i++ ) {
        for ( int j = i + 1; j < 3; j++ ) {
            if ( fabs(axes[i].dotProduct(axes[j])) >
                 ORTHOGONALITY_TOLERANCE * scales[i] * scales[j] ) {
                return FALSE;
            }
        }
    }
    if ( forward.withoutTranslation().determinant() <= 0.0 ) {
        // A mirror: no rotation with positive scales gives it
        return FALSE;
    }
    Matrix4x4d rotation;
    for ( j = 0; j < 3; j++ ) {
        rotation = rotation.withVal(0, j, axes[j].x() / scales[j]);
        rotation = rotation.withVal(1, j, axes[j].y() / scales[j]);
        rotation = rotation.withVal(2, j, axes[j].z() / scales[j]);
    }
    Vector3Dd position = forward.extractTranslation();
    body->resetAffinePlacement();
    body->setScale(Vector3Dd(scales[0], scales[1], scales[2]));
    body->setRotation(rotation);
    body->setPosition(position);
    return TRUE;
}

Matrix4x4d BodyPlacement::editableRotation(const SimpleBody* body)
{
    if ( isEditable(body) ) {
        return body->getRotation();
    }
    return Matrix4x4d();
}

Vector3Dd BodyPlacement::editableScale(const SimpleBody* body)
{
    if ( isEditable(body) ) {
        return body->getScale();
    }
    return Vector3Dd(1, 1, 1);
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
