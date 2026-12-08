import { Matrix4x4d, type Entity, type SimpleBody, type Vector3Dd } from '@vitral/base';
import { BodyPlacement } from '../body-placement';
import type { EntityTransformState } from './entity-transform-state';

/**
 * Port of `model.history.BodyTransformState`.
 *
 * Position, orientation and scale of a body, or its affine placement when it
 * has a shear (see `BodyPlacement`). Vectors and matrices of vitral are
 * immutable, so they are kept without copying them.
 */
export class BodyTransformState implements EntityTransformState {
  private readonly body: SimpleBody;
  private readonly position: Vector3Dd;
  private readonly rotation: Matrix4x4d | null;
  private readonly scale: Vector3Dd;
  private readonly affine: boolean;
  private readonly forward: Matrix4x4d;
  private readonly inverse: Matrix4x4d;

  private constructor(body: SimpleBody) {
    this.body = body;
    this.position = body.getPosition();
    this.rotation = BodyPlacement.editableRotation(body);
    this.scale = BodyPlacement.editableScale(body);
    this.affine = !BodyPlacement.isEditable(body);
    const forwardOut: Matrix4x4d[] = [new Matrix4x4d()];
    const inverseOut: Matrix4x4d[] = [new Matrix4x4d()];
    if (this.affine) {
      body.queryAffinePlacement(forwardOut, inverseOut);
    }
    this.forward = forwardOut[0]!;
    this.inverse = inverseOut[0]!;
  }

  /**
   * @param body body whose placement is captured
   * @return the current placement of the body
   */
  static capture(body: SimpleBody): BodyTransformState {
    return new BodyTransformState(body);
  }

  getEntity(): Entity {
    return this.body;
  }

  restore(): void {
    if (this.affine) {
      this.body.setAffinePlacement(this.forward, this.inverse);
      return;
    }
    if (!BodyPlacement.isEditable(this.body)) {
      this.body.resetAffinePlacement();
    }
    this.body.setScale(this.scale);
    if (this.rotation !== null) {
      // The inverse rotation is derived from this one
      this.body.setRotation(this.rotation);
    }
    this.body.setPosition(this.position);
  }

  isSameState(other: EntityTransformState): boolean {
    if (!(other instanceof BodyTransformState)) {
      return false;
    }
    if (other.affine || this.affine) {
      return (
        other.body === this.body &&
        other.affine === this.affine &&
        other.forward.equals(this.forward) &&
        other.inverse.equals(this.inverse)
      );
    }
    return (
      other.body === this.body &&
      BodyTransformState.equal(other.position, this.position) &&
      BodyTransformState.equal(other.rotation, this.rotation) &&
      BodyTransformState.equal(other.scale, this.scale)
    );
  }

  private static equal(
    a: { equals(other: unknown): boolean } | null,
    b: { equals(other: unknown): boolean } | null,
  ): boolean {
    return a === null ? b === null : a.equals(b);
  }
}
