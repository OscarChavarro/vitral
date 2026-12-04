// Port of cpp/base/src/test/vsdk/toolkit/environment/material/MicroFacetedMaterialTest.cpp
import * as fs from "node:fs";
import * as path from "node:path";
import { describe, expect, it } from "vitest";
import { expectDoubleEq, expectEq } from "../../../../../../../base/src/test/vsdk/toolkit/GTestAssertions.js";
import { MicroFacetedMaterial } from "@vitral/base/vsdk/toolkit/environment/material/MicroFacetedMaterial";
import { MicrofacetCsvLoader } from "../../../../../main/vsdk/toolkit/environment/material/MicrofacetCsvLoader.js";

describe("MicroFacetedMaterialTest", () => {
    it("ParsesNumericFieldsBeforeTemporaryStringsExpire", () => {
        // 1. Arrange
        // cpp mkstemp("/tmp/vitral-microfacet-XXXXXX").
        const directory = fs.mkdtempSync("/tmp/vitral-microfacet-");
        const filename = path.join(directory, "materials.csv");
        fs.writeFileSync(
            filename,
            "material_name,roughness,alpha,kd,ks,f0_r,f0_g,f0_b,eta_r,eta_g,eta_b,kappa_r,kappa_g,kappa_b,fresnel_model,ndf_model,geometry_model\n" +
                "Copper, 0.25 ,0.0625,0.125,0.875,0.926255,0.719206,0.503129,0.27,0.68,1.32,3.61,2.62,2.29,1,1,1\n" +
                "Aluminium,0.4,0.16,0.2,0.7,0.9,0.8,0.7,1.35,0.97,0.62,7.47,6.4,5.3,0,0,0\n",
            "latin1",
        );
        // Java's `new MicroFacetedMaterial(filename, name)` is MicrofacetCsvLoader.load.
        const material: MicroFacetedMaterial = MicrofacetCsvLoader.load(filename, "Copper");
        const aluminium: MicroFacetedMaterial = MicrofacetCsvLoader.load(filename, "Aluminium");

        // Action
        fs.rmSync(directory, { recursive: true });

        // Assert
        expectDoubleEq(0.25, material.getRoughness());
        expectDoubleEq(0.0625, material.getAlpha());
        expectDoubleEq(0.125, material.getKd());
        expectDoubleEq(0.875, material.getKs());
        expectDoubleEq(0.926255, material.getFresnelF0().r());
        expectDoubleEq(0.719206, material.getFresnelF0().g());
        expectDoubleEq(0.503129, material.getFresnelF0().b());
        expectDoubleEq(0.27, material.getEta().r());
        expectDoubleEq(2.62, material.getKappa().g());
        expectEq(1, material.getFresnelModel());
        expectEq(1, material.getNdfModel());
        expectEq(1, material.getGeometryModel());
        expectDoubleEq(0.4, aluminium.getRoughness());
        expectDoubleEq(0.16, aluminium.getAlpha());
        expectDoubleEq(1.35, aluminium.getEta().r());
        expectDoubleEq(7.47, aluminium.getKappa().r());
        expectEq(0, aluminium.getFresnelModel());
    });

    it("keeps the microfacet parameters in a copy", () => {
        // 1. Arrange
        const material = MicroFacetedMaterial.fromCsvText(
            "material_name,roughness,alpha,kd,ks,f0_g,ndf_model\nGold,0.25,0.5,0.125,0.875,0.7,1\n",
            "Gold",
            "materials.csv",
        );

        // Action
        const copy = material.copy();

        // Assert
        expect(copy).not.toBe(material);
        expect(copy).toBeInstanceOf(MicroFacetedMaterial);
        expect(copy).toEqual(material);
    });

    it("reads the last line without a new line character", () => {
        // Action
        const material = MicroFacetedMaterial.fromCsvText(
            "material_name,roughness\r\nGold,0.75\r\nSilver,0.5",
            "Silver",
            "materials.csv",
        );

        // Assert
        expectEq(0.5, material.getRoughness());
        expectEq(0.25, material.getAlpha());
    });
});
