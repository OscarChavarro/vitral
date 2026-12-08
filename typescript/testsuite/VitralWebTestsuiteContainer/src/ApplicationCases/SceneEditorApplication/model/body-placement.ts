import { Matrix4x4d, Vector3Dd, VSDK, type SimpleBody } from '@vitral/base';

/**
 * Port of `model.BodyPlacement`.
 *
 * The placement of the bodies as the editor edits it. Most bodies are placed
 * by position, rotation and scale, which the gizmos edit. Some imported bodies
 * (VRML 97 shapes under a non-uniform scale with a `scaleOrientation`, or
 * under nested rotated scales) have an arbitrary affine placement, with a
 * shear, which has no rotation nor scale: the editor moves them, but does not
 * rotate nor scale them.
 */
export class BodyPlacement {
  /** Relative tolerance of the orthogonality of the axes of a placement */
  private static readonly ORTHOGONALITY_TOLERANCE: number = 1.0e-9;

  private constructor() {}

  /**
   * @return true when the body has a rotation and a scale to edit
   */
  static isEditable(body: SimpleBody): boolean {
    return body.supportsDecomposedPlacement();
  }

  /**
   * Gives position, rotation and scale to a body with an affine placement
   * whose axes are orthogonal and keep their orientation (a rotation of
   * axis-aligned scales), so the editor can rotate and scale it.
   * @return true when the body has (now) a rotation and a scale
   */
  static decomposeIfPossible(body: SimpleBody): boolean {
    if (BodyPlacement.isEditable(body)) {
      return true;
    }
    const forward: Matrix4x4d = body.getAffinePlacement();
    const axes: Vector3Dd[] = [];
    const scales: number[] = [];
    for (let j = 0; j < 3; j++) {
      const axis = new Vector3Dd(forward.get(0, j), forward.get(1, j), forward.get(2, j));
      axes.push(axis);
      scales.push(axis.length());
      if (scales[j]! <= VSDK.EPSILON) {
        return false;
      }
    }
    for (let i = 0; i < 3; i++) {
      for (let j = i + 1; j < 3; j++) {
        if (
          Math.abs(axes[i]!.dotProduct(axes[j]!)) >
          BodyPlacement.ORTHOGONALITY_TOLERANCE * scales[i]! * scales[j]!
        ) {
          return false;
        }
      }
    }
    if (forward.withoutTranslation().determinant() <= 0.0) {
      // A mirror: no rotation with positive scales gives it
      return false;
    }
    let rotation: Matrix4x4d = new Matrix4x4d();
    for (let j = 0; j < 3; j++) {
      rotation = rotation.withVal(0, j, axes[j]!.x() / scales[j]!);
      rotation = rotation.withVal(1, j, axes[j]!.y() / scales[j]!);
      rotation = rotation.withVal(2, j, axes[j]!.z() / scales[j]!);
    }
    const position: Vector3Dd = forward.extractTranslation();
    body.resetAffinePlacement();
    body.setScale(new Vector3Dd(scales[0]!, scales[1]!, scales[2]!));
    body.setRotation(rotation);
    body.setPosition(position);
    return true;
  }

  /**
   * @return the rotation of the body; the identity when it has none
   */
  static editableRotation(body: SimpleBody): Matrix4x4d {
    return BodyPlacement.isEditable(body) ? body.getRotation() : new Matrix4x4d();
  }

  /**
   * @return the scale of the body; (1, 1, 1) when it has none
   */
  static editableScale(body: SimpleBody): Vector3Dd {
    return BodyPlacement.isEditable(body) ? body.getScale() : new Vector3Dd(1, 1, 1);
  }

  /**
   * Gives `to` the placement of `from`, decomposed or affine
   */
  static copy(from: SimpleBody, to: SimpleBody): void {
    if (BodyPlacement.isEditable(from)) {
      if (!BodyPlacement.isEditable(to)) {
        to.resetAffinePlacement();
      }
      to.setPosition(from.getPosition());
      to.setRotation(from.getRotation());
      to.setScale(from.getScale());
      return;
    }
    const forward: Matrix4x4d[] = [new Matrix4x4d()];
    const inverse: Matrix4x4d[] = [new Matrix4x4d()];
    from.queryAffinePlacement(forward, inverse);
    to.setAffinePlacement(forward[0]!, inverse[0]!);
  }
}
