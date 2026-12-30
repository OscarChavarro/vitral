// VSDK classes
import { Math as JavaMath } from "../../../../java/lang/Math.js";
import type { Ray } from "../../environment/geometry/element/Ray.js";
import { Vector3Dd } from "../../mathCore/linealAlgebra/Vector3Dd.js";
import type { Camera } from "../../environment/camera/Camera.js";
import { InfinitePlane } from "../../environment/geometry/surface/InfinitePlane.js";
import { Controller } from "../Controller.js";
import type { MouseEvent } from "../MouseEvent.js";
import type { PercentageWheelWidget } from "./PercentageWheelWidget.js";
import type { VisualVariableSet } from "./VisualVariableSet.js";
import { CameraRaySampler } from "../../environment/camera/CameraRaySampler.js";

/**
Selects and highlights the sectors of a `PercentageWheelWidget` with the
mouse: the ray of the pixel hits the plane z = position of the widget, and
the angle of the hit point around the position gives the sector, counted
counterclockwise from the x axis, when its distance to the position (in
units of the scale) is between the inner radius and the outer border.
*/
export class PercentageWheelWidgetController extends Controller {
    /// BORROW: widget of the caller; must outlive this controller
    private readonly controlledWidgetRef: PercentageWheelWidget;

    /// BORROW: `controlledWidgetRef`: kept in attribute `controlledWidgetRef`
    public constructor(controlledWidgetRef: PercentageWheelWidget) {
        super();
        this.controlledWidgetRef = controlledWidgetRef;
    }

    public processMousePressedEvent(e: MouseEvent, c: Camera): boolean {
        let i: number;

        i = this.selectSector(e.getX(), e.getY(), c);

        if (i === -1) {
            return false;
        }

        this.controlledWidgetRef.setSelectedSector(i);

        return true;
    }

    public processMouseReleasedEvent(_e: MouseEvent): boolean {
        return false;
    }

    public processMouseClickedEvent(_e: MouseEvent): boolean {
        return false;
    }

    public processMouseMovedEvent(e: MouseEvent, c: Camera): boolean {
        let i: number;

        i = this.selectSector(e.getX(), e.getY(), c);

        if (i === -1) {
            return false;
        }

        this.controlledWidgetRef.setHighligtedSector(i);

        return true;
    }

    /**
    @return the sector under the pixel, or -1 if the pixel is not over the
    wheel or the wheel has no sectors
    */
    private selectSector(x: number, y: number, c: Camera): number {
        /// BORROW: result of `PercentageWheelWidget.getDataset`; valid in this function
        const datasetRef: VisualVariableSet | null = this.controlledWidgetRef.getDataset();
        if (datasetRef === null || datasetRef.getDoubles().isEmpty()) {
            return -1;
        }
        let i: number;
        const p: Vector3Dd = this.controlledWidgetRef.getPosition();
        let ray: Ray;
        c.updateVectors();
        ray = new CameraRaySampler(c).generateRay(x, y);
        let plane: InfinitePlane;
        plane = new InfinitePlane(new Vector3Dd(0, 0, 1), p);
        /// OWN: released at the end of this function
        const hit: Ray | null = plane.doIntersectionFirstHit(ray);
        if (hit === null) {
            return -1;
        }

        let inPlane: Vector3Dd;
        let r: number;
        let angle: number;

        inPlane = hit.getOrigin().add(hit.getDirection().multiply(hit.getT())).subtract(p);
        r = inPlane.length();
        angle = JavaMath.toDegrees(inPlane.obtainSphericalThetaAngle());

        r = r / this.controlledWidgetRef.getScale();

        if (r < this.controlledWidgetRef.getInnerRadius()) {
            // User has click inside label center, nothing happens
            return -1;
        } else if (r > this.controlledWidgetRef.getOuterRadius() + this.controlledWidgetRef.getBorderWidth()) {
            // User has click outside wheel, nothing happens
            return -1;
        }

        let N: number;
        N = datasetRef.getDoubles().size();

        // Java's `(int)Math.floor(...)` narrows a double to int
        i = Math.trunc(Math.floor(angle * (N / 360.0)));
        return Math.min(i, N - 1);
    }

    /**
     * @return the controlledWidget
     */
    /// BORROW (return): attribute `controlledWidgetRef`
    public getControlledWidget(): PercentageWheelWidget {
        return this.controlledWidgetRef;
    }
}
