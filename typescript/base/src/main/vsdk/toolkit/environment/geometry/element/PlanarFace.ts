import { FundamentalEntity } from "../../../common/FundamentalEntity.js";
import { Vector2Dd } from "../../../mathCore/linealAlgebra/Vector2Dd.js";
import { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import { Logger } from "../../../common/logging/Logger.js";
import { PlanarFaceParametrization } from "./PlanarFaceParametrization.js";
import { String as JavaString } from "../../../../../java/lang/String.js";

/**
A planar triangle or quadrilateral in double precision, as used by the
radiosity solvers: the face of a polygonal mesh with its plane, area,
parametrization and uniform (area preserving) sampling.

The face copies its three or four vertex positions when it is built and
never changes afterwards, so a face can be shared by concurrent readers.

Every quantity is computed in double precision, in source operation order and
with IEEE semantics; do not rewrite it with vector helpers.

Parametrizations:
- triangle: barycentric, point = p0 + u (p1 - p0) + v (p2 - p0)
- quadrilateral: bi-linear, point = p0 + (u - uv) (p1 - p0) + uv (p2 - p0)
  + (v - uv) (p3 - p0)
The Jacobian of the quadrilateral mapping is J(u, v) = A + B u + C v; for
triangles and parallelograms it is constant and equal to the area, and the
face reports that it has no Jacobian.
*/
export class PlanarFace extends FundamentalEntity {
    public static readonly MAXIMUM_VERTICES = 4;
    public static readonly EPSILON = PlanarFaceParametrization.EPSILON;
    private static readonly TOLERANCE = 1e-5;

    // Coordinates kept as plain doubles
    private readonly positionX = new Float64Array(PlanarFace.MAXIMUM_VERTICES);
    private readonly positionY = new Float64Array(PlanarFace.MAXIMUM_VERTICES);
    private readonly positionZ = new Float64Array(PlanarFace.MAXIMUM_VERTICES);
    private normalX = 0;
    private normalY = 0;
    private normalZ = 0;
    private midPointX = 0;
    private midPointY = 0;
    private midPointZ = 0;
    private planeConstant = 0;
    private tolerance = 0;
    private area = 0;
    private jacobianA = 0;
    private jacobianB = 0;
    private jacobianC = 0;
    private numberOfVertices = 0;
    private dominantAxis = 0; // 0: x, 1: y, 2: z
    private jacobianPresent = false;
    private status: PlanarFace.BuildStatus = PlanarFace.BuildStatus.UNSUPPORTED_VERTEX_COUNT;

    // Double precision helpers, written out so that the operation order is the
    // one documented by PlanarFace and does not depend on Vector3Dd's methods

    private static difference(a: Vector3Dd, b: Vector3Dd): Vector3Dd {
        return new Vector3Dd(a.x() - b.x(), a.y() - b.y(), a.z() - b.z());
    }

    private static cross(a: Vector3Dd, b: Vector3Dd): Vector3Dd {
        return new Vector3Dd(
            a.y() * b.z() - a.z() * b.y(),
            a.z() * b.x() - a.x() * b.z(),
            a.x() * b.y() - a.y() * b.x(),
        );
    }

    private static dot(a: Vector3Dd, b: Vector3Dd): number {
        return a.x() * b.x() + a.y() * b.y() + a.z() * b.z();
    }

    private static norm(a: Vector3Dd): number {
        return Math.sqrt(a.x() * a.x() + a.y() * a.y() + a.z() * a.z());
    }

    // (1 / s) v, or v when s is within epsilon of zero
    private static inverseScaled(s: number, v: Vector3Dd, epsilon: number): Vector3Dd {
        const factor = s < -epsilon || s > epsilon ? 1.0 / s : 1.0;
        return new Vector3Dd(factor * v.x(), factor * v.y(), factor * v.z());
    }

    private static positionTolerance(p: Vector3Dd, epsilon: number): number {
        return epsilon * (Math.abs(p.x()) + Math.abs(p.y()) + Math.abs(p.z()));
    }

    private static pointInTriangle(v0: Vector3Dd, v1: Vector3Dd, v2: Vector3Dd, u: number, v: number): Vector3Dd {
        return new Vector3Dd(
            v0.x() + u * (v1.x() - v0.x()) + v * (v2.x() - v0.x()),
            v0.y() + u * (v1.y() - v0.y()) + v * (v2.y() - v0.y()),
            v0.z() + u * (v1.z() - v0.z()) + v * (v2.z() - v0.z()),
        );
    }

    private static pointInQuadrilateral(
        v0: Vector3Dd,
        v1: Vector3Dd,
        v2: Vector3Dd,
        v3: Vector3Dd,
        u: number,
        v: number,
    ): Vector3Dd {
        const c = u * v;
        const b = u - c;
        const d = v - c;
        return new Vector3Dd(
            v0.x() + b * (v1.x() - v0.x()) + c * (v2.x() - v0.x()) + d * (v3.x() - v0.x()),
            v0.y() + b * (v1.y() - v0.y()) + c * (v2.y() - v0.y()) + d * (v3.y() - v0.y()),
            v0.z() + b * (v1.z() - v0.z()) + c * (v2.z() - v0.z()) + d * (v3.z() - v0.z()),
        );
    }

    public constructor();
    /**
    Builds the face of the given three or four positions, in order. The face is
    invalid (see getStatus) for any other vertex count or when the polygon is
    degenerate (its normal cannot be computed)
    */
    /// BORROW: `inPositionsRef`: valid during the call
    public constructor(inNumberOfVertices: number, inPositionsRef: Vector3Dd[]);
    public constructor(inNumberOfVertices?: number, inPositionsRef?: Vector3Dd[]) {
        super();
        if (inNumberOfVertices === undefined || inPositionsRef === undefined) {
            return;
        }
        if (inNumberOfVertices !== 3 && inNumberOfVertices !== 4) {
            this.status = PlanarFace.BuildStatus.UNSUPPORTED_VERTEX_COUNT;
            return;
        }
        this.numberOfVertices = inNumberOfVertices;
        for (let i = 0; i < this.numberOfVertices; i++) {
            this.positionX[i] = inPositionsRef[i]!.x();
            this.positionY[i] = inPositionsRef[i]!.y();
            this.positionZ[i] = inPositionsRef[i]!.z();
        }

        if (!this.computeNormal()) {
            this.status = PlanarFace.BuildStatus.DEGENERATE_NORMAL;
            return;
        }
        this.computeAreaAndJacobian();
        this.computeMidPoint();
        this.planeConstant = -PlanarFace.dot(this.getNormal(), this.getMidPoint());
        this.tolerance = this.computeTolerance();
        this.dominantAxis = PlanarFace.dominantCoordinate(this.getNormal());
        this.status = PlanarFace.BuildStatus.VALID;
    }

    public getStatus(): PlanarFace.BuildStatus {
        return this.status;
    }

    public isValid(): boolean {
        return this.status === PlanarFace.BuildStatus.VALID;
    }

    public getNumberOfVertices(): number {
        return this.numberOfVertices;
    }

    public getPosition(i: number): Vector3Dd {
        return new Vector3Dd(this.positionX[i]!, this.positionY[i]!, this.positionZ[i]!);
    }

    public getNormal(): Vector3Dd {
        return new Vector3Dd(this.normalX, this.normalY, this.normalZ);
    }

    public getMidPoint(): Vector3Dd {
        return new Vector3Dd(this.midPointX, this.midPointY, this.midPointZ);
    }

    public getPlaneConstant(): number {
        return this.planeConstant;
    }

    public getTolerance(): number {
        return this.tolerance;
    }

    public getArea(): number {
        return this.area;
    }

    public getDominantAxis(): number {
        return this.dominantAxis;
    }

    public hasJacobian(): boolean {
        return this.jacobianPresent;
    }

    public getJacobianA(): number {
        return this.jacobianA;
    }

    public getJacobianB(): number {
        return this.jacobianB;
    }

    public getJacobianC(): number {
        return this.jacobianC;
    }

    /**
    Newell's method; false for a degenerate polygon
    */
    private computeNormal(): boolean {
        let nx = 0.0;
        let ny = 0.0;
        let nz = 0.0;
        const last = this.numberOfVertices - 1;
        let currentX = this.positionX[last]! - this.positionX[0]!;
        let currentY = this.positionY[last]! - this.positionY[0]!;
        let currentZ = this.positionZ[last]! - this.positionZ[0]!;
        for (let i = 0; i < this.numberOfVertices; i++) {
            const previousX = currentX;
            const previousY = currentY;
            const previousZ = currentZ;
            currentX = this.positionX[i]! - this.positionX[0]!;
            currentY = this.positionY[i]! - this.positionY[0]!;
            currentZ = this.positionZ[i]! - this.positionZ[0]!;
            nx = nx + (previousY - currentY) * (previousZ + currentZ);
            ny = ny + (previousZ - currentZ) * (previousX + currentX);
            nz = nz + (previousX - currentX) * (previousY + currentY);
        }

        const sum = new Vector3Dd(nx, ny, nz);
        const localNorm = PlanarFace.norm(sum);
        if (localNorm < PlanarFace.EPSILON) {
            return false;
        }
        const unit = PlanarFace.inverseScaled(localNorm, sum, PlanarFace.EPSILON);
        this.normalX = unit.x();
        this.normalY = unit.y();
        this.normalZ = unit.z();
        return true;
    }

    /**
    Area and Jacobian J(u, v) = A + B.u + C.v of the mapping from the unit square
    (quadrilaterals) or the standard triangle (0, 0), (1, 0), (0, 1). The area of a
    quadrilateral is A + (B + C) / 2; B = C = 0 for parallelograms, and the
    coefficients are only kept when they are not negligible. Requires the normal
    */
    private computeAreaAndJacobian(): void {
        this.jacobianPresent = false;
        if (this.numberOfVertices === 3) {
            const d1 = PlanarFace.difference(this.getPosition(1), this.getPosition(0));
            const d2 = PlanarFace.difference(this.getPosition(2), this.getPosition(1));
            this.area = 0.5 * PlanarFace.norm(PlanarFace.cross(d1, d2));
            return;
        }

        const normal = this.getNormal();
        const d1 = PlanarFace.difference(this.getPosition(1), this.getPosition(0));
        const d2 = PlanarFace.difference(this.getPosition(2), this.getPosition(1));
        const d3 = PlanarFace.difference(this.getPosition(2), this.getPosition(3));
        const d4 = PlanarFace.difference(this.getPosition(3), this.getPosition(0));
        const a = PlanarFace.dot(PlanarFace.cross(d1, d4), normal);
        let b = PlanarFace.dot(PlanarFace.cross(d1, d3), normal);
        let c = PlanarFace.dot(PlanarFace.cross(d2, d4), normal);

        this.area = a + 0.5 * (b + c);
        if (this.area < 0.0) {
            // Normal direction and vertex order are not consistent
            b = -b;
            c = -c;
            this.area = -this.area;
        }

        if (!(Math.abs(b) / this.area < PlanarFace.EPSILON && Math.abs(c) / this.area < PlanarFace.EPSILON)) {
            this.jacobianPresent = true;
            this.jacobianA = a;
            this.jacobianB = b;
            this.jacobianC = c;
        }
    }

    private computeMidPoint(): void {
        let x = 0.0;
        let y = 0.0;
        let z = 0.0;
        for (let i = 0; i < this.numberOfVertices; i++) {
            x = x + this.positionX[i]!;
            y = y + this.positionY[i]!;
            z = z + this.positionZ[i]!;
        }
        const mid = PlanarFace.inverseScaled(this.numberOfVertices, new Vector3Dd(x, y, z), PlanarFace.EPSILON);
        this.midPointX = mid.x();
        this.midPointY = mid.y();
        this.midPointZ = mid.z();
    }

    /**
    A "width" of the plane, for coplanarity tests: the largest distance of a
    vertex to the plane plus the vertex's position tolerance
    */
    private computeTolerance(): number {
        const normal = this.getNormal();
        let localTolerance = 0.0;
        for (let i = 0; i < this.numberOfVertices; i++) {
            const p = this.getPosition(i);
            const e =
                Math.abs(PlanarFace.dot(normal, p) + this.planeConstant) +
                PlanarFace.positionTolerance(p, PlanarFace.EPSILON);
            if (e > localTolerance) {
                localTolerance = e;
            }
        }
        return localTolerance;
    }

    /**
    Index of the largest absolute component; ties go to x, then y. Used to turn
    point in polygon tests into 2D problems
    */
    private static dominantCoordinate(vector: Vector3Dd): number {
        const ax = Math.abs(vector.x());
        const ay = Math.abs(vector.y());
        const az = Math.abs(vector.z());
        let indexValue = Math.max(ay, az);
        indexValue = Math.max(ax, indexValue);

        if (indexValue === ax) {
            return 0;
        }
        return indexValue === ay ? 1 : 2;
    }

    /**
    Looks for the solution of A.u^2 + B.u + C = 0 in [0, 1]; there must be exactly
    one. Returns false when there is no real solution, or both or none are in the
    interval (numerical inaccuracy); a best guess is returned then
    */
    /// BORROW: `xRef`: valid during the call
    private static solveQuadraticUnitInterval(A: number, B: number, C: number, xRef: number[]): boolean {
        const TOLERANCE = PlanarFace.TOLERANCE;
        let D = B * B - 4.0 * A * C;
        let x1: number;
        let x2: number;

        if (A < TOLERANCE && A > -TOLERANCE) {
            // Degenerate case, solve B*x + C = 0
            x1 = -1.0;
            x2 = -C / B;
        } else {
            if (D < -TOLERANCE * TOLERANCE) {
                xRef[0] = -B / (2 * A);
                Logger.reportMessage(
                    "Patch",
                    Logger.ERROR,
                    "",
                    JavaString.format(
                        "Bi-linear->Uniform mapping has negative discriminant D = %g.\nTaking 0 as discriminant and %g as solution.",
                        D,
                        xRef[0],
                    ).toString(),
                );
                return false;
            }

            D = D > TOLERANCE * TOLERANCE ? Math.sqrt(D) : 0.0;
            A = 1.0 / (2.0 * A);
            x1 = (-B + D) * A;
            x2 = (-B - D) * A;

            if (x1 > -TOLERANCE && x1 < 1.0 + TOLERANCE) {
                xRef[0] = x1;
                // Both in the interval: ambiguous, x1 taken
                return !(x2 > -TOLERANCE && x2 < 1.0 + TOLERANCE);
            }
        }

        if (x2 > -TOLERANCE && x2 < 1.0 + TOLERANCE) {
            xRef[0] = x2;
            return true;
        }

        // May happen due to numerical errors: choose the root closest to [0, 1]
        let d: number;
        if (x1 > 1.0) {
            d = x1 - 1.0;
        } else {
            d = -x1;
        }
        xRef[0] = x1;
        if (x2 > 1.0) {
            if (x2 - 1.0 < d) {
                xRef[0] = x2;
            }
        } else {
            if (0.0 - x2 < d) {
                xRef[0] = x2;
            }
        }

        if (xRef[0]! < 0.0) {
            xRef[0] = 0.0;
        }
        if (xRef[0]! > 1.0) {
            xRef[0] = 1.0;
        }
        return false;
    }

    /**
    Position i projected along the dominant axis: the two coordinates are
    written to vertices[offset] and vertices[offset + 1]
    */
    /// BORROW: `verticesRef`: valid during the call
    public projectedPosition(i: number, verticesRef: Float64Array, offset: number): void {
        verticesRef[offset] = this.dominantAxis === 0 ? this.positionY[i]! : this.positionX[i]!;
        verticesRef[offset + 1] = this.dominantAxis === 2 ? this.positionY[i]! : this.positionZ[i]!;
    }

    // A point projected along the dominant axis, first and second coordinate
    private projectedPointA(x: number, y: number): number {
        return this.dominantAxis === 0 ? y : x;
    }

    private projectedPointB(y: number, z: number): number {
        return this.dominantAxis === 2 ? y : z;
    }

    // (u, v) of the last point tested, and its vertices: scalars only
    // (TypeScript: the Vector2Dd temporaries of the source were a large share
    // of the face test's time)
    private static readonly parameterScratch = new Float64Array(2);
    private static readonly vertexScratch = new Float64Array(2 * PlanarFace.MAXIMUM_VERTICES);

    /// BORROW: `uvRef`: valid during the call
    private triangleParameters(x: number, y: number, z: number, uvRef: Float64Array): boolean {
        const vertices = PlanarFace.vertexScratch;
        for (let i = 0; i < 3; i++) {
            this.projectedPosition(i, vertices, 2 * i);
        }
        // (0, 0) when the point is rejected early, as the fresh Vector2Dd of
        // the source
        uvRef[0] = 0.0;
        uvRef[1] = 0.0;
        return PlanarFaceParametrization.triangle(
            this.projectedPointA(x, y),
            this.projectedPointB(y, z),
            vertices,
            0,
            uvRef,
        );
    }

    /// BORROW: `uvRef`: valid during the call
    private quadrilateralParameters(x: number, y: number, z: number, uvRef: Float64Array): boolean {
        const vertices = PlanarFace.vertexScratch;
        for (let i = 0; i < 4; i++) {
            this.projectedPosition(i, vertices, 2 * i);
        }
        return PlanarFaceParametrization.quadrilateral(
            this.projectedPointA(x, y),
            this.projectedPointB(y, z),
            vertices,
            0,
            uvRef,
        );
    }

    private parametersOfPoint(x: number, y: number, z: number, uv: Float64Array): boolean {
        return this.numberOfVertices === 3
            ? this.triangleParameters(x, y, z, uv)
            : this.quadrilateralParameters(x, y, z, uv);
    }

    /**
    (u, v) of a point on the plane of the face, written to uv.x and uv.y;
    returns whether the point is inside. For points outside, (u, v) is not
    meaningful
    */
    public parameters(point: Vector3Dd, uv: Vector2Dd): boolean {
        const localUv = PlanarFace.parameterScratch;
        const inside = this.parametersOfPoint(point.x(), point.y(), point.z(), localUv);
        uv.setX(localUv[0]!);
        uv.setY(localUv[1]!);
        return inside;
    }

    /**
    Point at the given barycentric (triangle) or bi-linear (quadrilateral)
    parameters; for a triangle with u + v > 1, (1 - u, 1 - v) is used
    */
    public pointAt(u: number, v: number): Vector3Dd {
        if (this.numberOfVertices === 3) {
            if (u + v > 1.0) {
                u = 1.0 - u;
                v = 1.0 - v;
            }
            return PlanarFace.pointInTriangle(this.getPosition(0), this.getPosition(1), this.getPosition(2), u, v);
        }
        return PlanarFace.pointInQuadrilateral(
            this.getPosition(0),
            this.getPosition(1),
            this.getPosition(2),
            this.getPosition(3),
            u,
            v,
        );
    }

    /**
    Uniform coordinates are such that the area left of the line of points with
    u-coordinate u is u.A and the area under the line with v-coordinate v is v.A
    */
    public biLinearToUniform(uv: Vector2Dd): void {
        const a = this.jacobianA;
        const b = this.jacobianB;
        const c = this.jacobianC;
        uv.setX(((a + 0.5 * c + 0.5 * b * uv.x()) * uv.x()) / this.area);
        uv.setY(((a + 0.5 * b + 0.5 * c * uv.y()) * uv.y()) / this.area);
    }

    public uniformToBiLinear(uv: Vector2Dd): void {
        const a = this.jacobianA;
        const b = this.jacobianB;
        const c = this.jacobianC;
        const x: number[] = [0];
        let A = (0.5 * b) / this.area;
        let B = (a + 0.5 * c) / this.area;
        let C = -uv.x();
        x[0] = uv.x();
        PlanarFace.solveQuadraticUnitInterval(A, B, C, x);
        uv.setX(x[0]!);

        A = (0.5 * c) / this.area;
        B = (a + 0.5 * b) / this.area;
        C = -uv.y();
        x[0] = uv.y();
        PlanarFace.solveQuadraticUnitInterval(A, B, C, x);
        uv.setY(x[0]!);
    }

    // Area preserving mapping: uniform parameters to point, point to uniform
    // parameters
    public uniformPointAt(u: number, v: number): Vector3Dd {
        const uv = new Vector2Dd(u, v);
        if (this.jacobianPresent) {
            this.uniformToBiLinear(uv);
        }
        return this.pointAt(uv.x(), uv.y());
    }

    public uniformParameters(point: Vector3Dd, uv: Vector2Dd): boolean {
        const inside = this.parameters(point, uv);
        if (this.jacobianPresent) {
            this.biLinearToUniform(uv);
        }
        return inside;
    }

    /**
    True when part of this face lies in front of the plane of the other face,
    beyond the other face's tolerance
    */
    public isAtLeastPartlyInFront(other: PlanarFace): boolean {
        const otherNormal = other.getNormal();
        for (let i = 0; i < this.numberOfVertices; i++) {
            const p = this.getPosition(i);
            const ep = PlanarFace.dot(otherNormal, p) + other.planeConstant;
            const localTolerance = other.tolerance + PlanarFace.positionTolerance(p, PlanarFace.EPSILON);
            if (ep > localTolerance) {
                return true;
            }
        }
        return false;
    }

    // True when each face is at least partly in front of the other
    public facing(other: PlanarFace): boolean {
        return this.isAtLeastPartlyInFront(other) && other.isAtLeastPartlyInFront(this);
    }

    // Signed distance of a point to the plane, in units of the normal
    public planeDistance(point: Vector3Dd): number {
        return this.normalX * point.x() + this.normalY * point.y() + this.normalZ * point.z() + this.planeConstant;
    }

    /**
    Side of the face a ray with the given direction arrives at: FRONT when it
    travels against the normal, PARALLEL within EPSILON. The dot product of the
    normal with the direction is written to normalDotDirection[0]
    */
    /// BORROW: `normalDotDirectionRef`: valid during the call
    public sideFacing(direction: Vector3Dd, normalDotDirectionRef: number[]): PlanarFace.Side {
        const d = this.normalX * direction.x() + this.normalY * direction.y() + this.normalZ * direction.z();
        normalDotDirectionRef[0] = d;
        if (d > PlanarFace.EPSILON) {
            return PlanarFace.Side.BACK;
        }
        if (d < -PlanarFace.EPSILON) {
            return PlanarFace.Side.FRONT;
        }
        return PlanarFace.Side.PARALLEL;
    }

    /**
    Ray parameter of the hit with the plane, given the dot product of the
    normal with the ray direction (from sideFacing)
    */
    public planeHitParameter(origin: Vector3Dd, normalDotDirection: number): number {
        return (
            -(this.normalX * origin.x() + this.normalY * origin.y() + this.normalZ * origin.z() + this.planeConstant) /
            normalDotDirection
        );
    }

    /**
    One ray against the face, in one call: sideFacing, planeHitParameter, the
    hit point origin + distance * direction and its parameters. Returns true,
    with the hit stored, when the ray arrives at an accepted side, the distance
    lies in [minimumDistance, maximumDistance] and the point is inside the face;
    returns false otherwise (the hit is then unspecified)
    */
    /// BORROW: `hitRef`: valid during the call
    public rayHit(
        origin: Vector3Dd,
        direction: Vector3Dd,
        acceptFront: boolean,
        acceptBack: boolean,
        minimumDistance: number,
        maximumDistance: number,
        hitRef: PlanarFace.RayHit,
    ): boolean {
        return this.rayHitComponents(
            origin.x(),
            origin.y(),
            origin.z(),
            direction.x(),
            direction.y(),
            direction.z(),
            acceptFront,
            acceptBack,
            minimumDistance,
            maximumDistance,
            hitRef,
        );
    }

    /**
    rayHit with the origin and direction given by their components
    (TypeScript only: spares the caller two Vector3Dd per ray).
    */
    /// BORROW: `hitRef`: valid during the call
    public rayHitComponents(
        ox: number,
        oy: number,
        oz: number,
        dx: number,
        dy: number,
        dz: number,
        acceptFront: boolean,
        acceptBack: boolean,
        minimumDistance: number,
        maximumDistance: number,
        hitRef: PlanarFace.RayHit,
    ): boolean {
        // sideFacing
        const normalDotDirection = this.normalX * dx + this.normalY * dy + this.normalZ * dz;
        let side: PlanarFace.Side;
        if (normalDotDirection > PlanarFace.EPSILON) {
            side = PlanarFace.Side.BACK;
        } else if (normalDotDirection < -PlanarFace.EPSILON) {
            side = PlanarFace.Side.FRONT;
        } else {
            side = PlanarFace.Side.PARALLEL;
        }
        if (
            side === PlanarFace.Side.PARALLEL ||
            (side === PlanarFace.Side.FRONT && !acceptFront) ||
            (side === PlanarFace.Side.BACK && !acceptBack)
        ) {
            return false;
        }
        // planeHitParameter
        const distance =
            -(this.normalX * ox + this.normalY * oy + this.normalZ * oz + this.planeConstant) / normalDotDirection;
        if (distance > maximumDistance || distance < minimumDistance) {
            return false;
        }
        const pointX = ox + distance * dx;
        const pointY = oy + distance * dy;
        const pointZ = oz + distance * dz;
        hitRef.setSide(side);
        hitRef.setDistance(distance);
        hitRef.setPoint(pointX, pointY, pointZ);
        const uv = PlanarFace.parameterScratch;
        const inside = this.parametersOfPoint(pointX, pointY, pointZ, uv);
        hitRef.setParameters(uv[0]!, uv[1]!);
        return inside;
    }
}

export namespace PlanarFace {
    export enum BuildStatus {
        VALID = 0,
        UNSUPPORTED_VERTEX_COUNT = 1,
        DEGENERATE_NORMAL = 2,
    }

    export enum Side {
        PARALLEL = 0,
        FRONT = 1,
        BACK = 2,
    }

    // Result of rayHit: the side the ray arrives at, the ray parameter of the
    // plane hit, the hit point and its (u, v) parameters
    export class RayHit {
        private side: Side = Side.PARALLEL;
        private distance = 0;
        private pointX = 0;
        private pointY = 0;
        private pointZ = 0;
        private u = 0;
        private v = 0;

        public getSide(): Side {
            return this.side;
        }

        public getDistance(): number {
            return this.distance;
        }

        public getPointX(): number {
            return this.pointX;
        }

        public getPointY(): number {
            return this.pointY;
        }

        public getPointZ(): number {
            return this.pointZ;
        }

        public getU(): number {
            return this.u;
        }

        public getV(): number {
            return this.v;
        }

        public setSide(inSide: Side): void {
            this.side = inSide;
        }

        public setDistance(inDistance: number): void {
            this.distance = inDistance;
        }

        public setPoint(x: number, y: number, z: number): void {
            this.pointX = x;
            this.pointY = y;
            this.pointZ = z;
        }

        public setParameters(inU: number, inV: number): void {
            this.u = inU;
            this.v = inV;
        }
    }
}
