import { Double } from "../../../../../java/lang/Double.js";
import { IllegalArgumentException } from "../../../../../java/lang/IllegalArgumentException.js";
import { IllegalStateException } from "../../../../../java/lang/IllegalStateException.js";
import { Math as JavaMath } from "../../../../../java/lang/Math.js";
import { StringBuilder } from "../../../../../java/lang/StringBuilder.js";
import { ArrayList } from "../../../../../java/util/ArrayList.js";
import { HashMap } from "../../../../../java/util/HashMap.js";
import { HashSet } from "../../../../../java/util/HashSet.js";
import type { List } from "../../../../../java/util/List.js";
import type { Map } from "../../../../../java/util/Map.js";
import type { Set } from "../../../../../java/util/Set.js";
import { Pattern } from "../../../../../java/util/regex/Pattern.js";
import { VSDK } from "../../../common/VSDK.js";
import { Cie } from "../../../common/color/Cie.js";
import { ColorRgb } from "../../../common/color/ColorRgb.js";
import type { Vector3Dd } from "../../../mathCore/linealAlgebra/Vector3Dd.js";
import type { PersistenceElement } from "../../PersistenceElement.js";
import { MgfColor } from "./MgfColor.js";
import { _MgfTokenValidator } from "./_MgfTokenValidator.js";

/**
Writer of scenes of diffuse faces as an MGF file ([WARD1996]), in the order of its
calls: each material before the faces that use it, and the faces in the
object that is open. MgfReader gives back the same faces, materials and
objects.

<p>The materials have one side (`sides 1`), so the corners of a face go
counterclockwise seen from where it is lighted. Their colors are RGB of a
color space, which the reader has to use too (both have the default one of
Cie): they are written as a chromaticity and a photometric value. The vertices are
shared by all the faces of the file, and have no normal. Nothing is included
from other files.</p>
*/
export class MgfWriter {
    private static readonly POINT_DIGITS = 6;
    private static readonly COLOR_DIGITS = 9;
    // A channel with less than this part of the largest one is raised to it:
    // the digits of a saturated color can leave it out of the gamut
    private static readonly SMALLEST_CHANNEL = 1.0e-6;
    // The reader skips the faces with more
    private static readonly LARGEST_FACE = 100;

    /// BORROW: the output of the constructor; the caller closes it.
    private readonly targetRef: PersistenceElement;
    /// BORROW: the color space of the constructor.
    private readonly colorSpaceRef: Cie;
    private readonly materials: Set<string>;
    private readonly vertices: Map<string, number>;
    private selectedMaterial: string | null;
    private numberOfOpenObjects: number;

    /// BORROW: `inTargetRef`: it must outlive this writer.
    public constructor(inTargetRef: PersistenceElement);

    /// BORROW: `inTargetRef`, `inColorSpaceRef`: they must outlive this writer.
    public constructor(inTargetRef: PersistenceElement, inColorSpaceRef: Cie);
    public constructor(inTargetRef: PersistenceElement, inColorSpaceRef = new Cie()) {
        this.targetRef = inTargetRef;
        this.colorSpaceRef = inColorSpaceRef;
        this.materials = new HashSet<string>();
        this.vertices = new HashMap<string, number>();
        this.selectedMaterial = null;
        this.numberOfOpenObjects = 0;
    }

    /** Each line of the text is a comment */
    public writeComment(text: string): void {
        for (const line of Pattern.compile("\\R").split(text)) {
            // A \ at the end of a line joins it with the next one
            this.targetRef.writeAsciiLine("# " + line.replaceAll("\\", "/"));
        }
    }

    /**
    Writes a diffuse material.
    @param name an MGF name: letters, digits and punctuation, from a letter
    @param reflectance from 0 to less than 1 in each channel
    @param emittance W / m^2 in each channel; black for what is not a light
    */
    public defineMaterial(name: string, reflectance: ColorRgb, emittance: ColorRgb): void {
        MgfWriter.checkName(name);
        if (this.materials.contains(name)) {
            throw new IllegalArgumentException("The material " + name + " is already in the file");
        }
        MgfWriter.checkColor(reflectance, 1.0, name);
        MgfWriter.checkColor(emittance, Double.MAX_VALUE, name);

        this.targetRef.writeAsciiLine("m " + name + " =");
        this.targetRef.writeAsciiLine("\tsides 1");
        this.writeComponent("rd", reflectance, 1.0);
        if (!emittance.isBlack()) {
            this.writeComponent(
                "ed",
                emittance,
                MgfWriter.efficacyOf(this.chromaticityOf(MgfWriter.insideGamut(emittance))),
            );
        }
        this.materials.add(name);
        this.selectedMaterial = name;
    }

    /** What follows is part of this object, which can be inside another one */
    public beginObject(name: string): void {
        MgfWriter.checkName(name);
        this.targetRef.writeAsciiLine("o " + name);
        this.numberOfOpenObjects++;
    }

    public endObject(): void {
        if (this.numberOfOpenObjects === 0) {
            throw new IllegalStateException("There is no open object");
        }
        this.targetRef.writeAsciiLine("o");
        this.numberOfOpenObjects--;
    }

    /**
    Writes a flat convex face.
    @param material name of a material that is already written
    @param cornersRef counterclockwise seen from where the face is lighted
    */
    /// BORROW: `cornersRef`: valid during the call.
    public writeFace(material: string, cornersRef: List<Vector3Dd>): void {
        if (!this.materials.contains(material)) {
            throw new IllegalArgumentException("The material " + material + " is not in the file");
        }
        if (cornersRef.size() < 3 || cornersRef.size() > MgfWriter.LARGEST_FACE) {
            throw new IllegalArgumentException("A face has from 3 to " + MgfWriter.LARGEST_FACE + " corners");
        }
        const places = new ArrayList<string>();
        for (let i = 0; i < cornersRef.size(); i++) {
            places.add(MgfWriter.placeOf(cornersRef.get(i)));
        }

        if (material !== this.selectedMaterial) {
            this.targetRef.writeAsciiLine("m " + material);
            this.selectedMaterial = material;
        }
        const face = new StringBuilder("f");
        for (let i = 0; i < places.size(); i++) {
            face.append(" v").append(this.vertexAt(places.get(i)).toString());
        }
        this.targetRef.writeAsciiLine(face.toString());
    }

    /** Writes a vertex the first time that its place is used */
    private vertexAt(place: string): number {
        const known = this.vertices.get(place);
        if (known !== undefined) {
            return known;
        }
        const number = this.vertices.size() + 1;
        this.vertices.put(place, number);
        this.targetRef.writeAsciiLine("v v" + number + " =");
        this.targetRef.writeAsciiLine("\tp " + place);
        return number;
    }

    private static placeOf(point: Vector3Dd): string {
        return (
            MgfWriter.coordinate(point.x()) +
            " " +
            MgfWriter.coordinate(point.y()) +
            " " +
            MgfWriter.coordinate(point.z())
        );
    }

    private static coordinate(value: number): string {
        if (!Double.isFinite(value)) {
            throw new IllegalArgumentException("A corner has the coordinate " + Double.toString(value));
        }
        const text = VSDK.formatDouble(value, MgfWriter.POINT_DIGITS);
        // Two writings of zero would be two vertices
        return text === "-0.000000" ? "0.000000" : text;
    }

    private writeComponent(entity: string, color: ColorRgb, scale: number): void {
        const written = MgfWriter.insideGamut(color);
        const chromaticity = this.chromaticityOf(written);
        const gray = this.colorSpaceRef.spectrumGray(written.getR(), written.getG(), written.getB());
        this.targetRef.writeAsciiLine("\tc");
        this.targetRef.writeAsciiLine(
            "\t\tcxy " +
                VSDK.formatDouble(chromaticity[0]!, MgfWriter.COLOR_DIGITS) +
                " " +
                VSDK.formatDouble(chromaticity[1]!, MgfWriter.COLOR_DIGITS),
        );
        this.targetRef.writeAsciiLine("\t" + entity + " " + VSDK.formatDouble(gray * scale, MgfWriter.COLOR_DIGITS));
    }

    private static insideGamut(color: ColorRgb): ColorRgb {
        const smallest =
            JavaMath.max(color.getR(), JavaMath.max(color.getG(), color.getB())) * MgfWriter.SMALLEST_CHANNEL;
        return new ColorRgb(
            JavaMath.max(color.getR(), smallest),
            JavaMath.max(color.getG(), smallest),
            JavaMath.max(color.getB(), smallest),
        );
    }

    /** CIE (x, y) of a color; the one of white for black */
    /// OWN (return): new array; the caller holds it.
    private chromaticityOf(color: ColorRgb): number[] {
        const rgb: number[] = [color.getR(), color.getG(), color.getB()];
        const xyz = [0, 0, 0];
        this.colorSpaceRef.transformColorFromRGB2XYZ(rgb, xyz);
        const sum = xyz[0]! + xyz[1]! + xyz[2]!;
        if (sum <= 0.0) {
            return [this.colorSpaceRef.getWhiteX(), this.colorSpaceRef.getWhiteY()];
        }
        return [xyz[0]! / sum, xyz[1]! / sum];
    }

    /** Lumens per watt, as the reader takes them from the chromaticity of an emittance */
    /// BORROW: `chromaticityRef`: valid during the call.
    private static efficacyOf(chromaticityRef: number[]): number {
        const color = new MgfColor();
        color.setChromaticity(chromaticityRef[0]!, chromaticityRef[1]!);
        return color.withRepresentation(MgfColor.EFFICACY_IS_SET).getEfficacyInLumensPerWatt();
    }

    private static checkColor(color: ColorRgb, limit: number, name: string): void {
        const channels: number[] = [color.getR(), color.getG(), color.getB()];
        for (let i = 0; i < channels.length; i++) {
            // Written so that what is not a number is refused
            if (!(channels[i]! >= 0.0 && channels[i]! < limit)) {
                throw new IllegalArgumentException("The material " + name + " has the color " + color);
            }
        }
    }

    private static checkName(name: string | null): void {
        if (name === null || !_MgfTokenValidator.isName(name)) {
            throw new IllegalArgumentException('"' + name + '" is not a name of MGF');
        }
    }
}
