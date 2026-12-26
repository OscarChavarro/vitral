#include <cmath>

#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/environment/material/PhongLobe.h"
#include "vsdk/toolkit/environment/material/PhongMaterial.h"
#include "vsdk/toolkit/environment/material/ScatteringComponent.h"
#include "vsdk/toolkit/render/vulkan14/preparedScene/VulkanPhongMaterialPacker.h"

/** The averageOf of PhongMaterial and PhongLobe */
double
VulkanPhongMaterialPacker::averageOf(const ColorRgb &color)
{
    return (color.getR() + color.getG() + color.getB()) / 3.0;
}

void
VulkanPhongMaterialPacker::addColor(const ColorRgb &color, java::ArrayList<double> &outNumbers)
{
    outNumbers.add(color.getR());
    outNumbers.add(color.getG());
    outNumbers.add(color.getB());
}

bool
VulkanPhongMaterialPacker::isSupported(const PhongMaterial &material)
{
    return material.getTransmission() == nullptr && material.getTexture() == nullptr;
}

void
VulkanPhongMaterialPacker::pack(const PhongMaterial &material, java::ArrayList<double> &outNumbers)
{
    /// BORROW: lobes of `material`; valid in this function; never deleted here.
    const PhongLobe *emissionRef = material.getEmission();
    const PhongLobe *reflectionRef = material.getReflection();
    outNumbers.add(material.hasEmission() ? 1.0 : 0.0);
    // PhongMaterial::emissionEvaluate
    const double toRadiance = 1.00 / static_cast<double>(M_PI);
    if (emissionRef != nullptr) {
        outNumbers.add(0.0 + toRadiance * emissionRef->getDiffuse().getR());
        outNumbers.add(0.0 + toRadiance * emissionRef->getDiffuse().getG());
        outNumbers.add(0.0 + toRadiance * emissionRef->getDiffuse().getB());
    }
    else {
        addColor(ColorRgb(0.0, 0.0, 0.0), outNumbers);
    }
    if (reflectionRef == nullptr) {
        for (int i = 0; i < NUMBERS - 4; i++) {
            outNumbers.add(0.0);
        }
        return;
    }
    outNumbers.add(1.0);
    addColor(reflectionRef->getDiffuse(), outNumbers);
    outNumbers.add(averageOf(reflectionRef->getDiffuse()));
    addColor(reflectionRef->getNonDiffuse(), outNumbers);
    outNumbers.add(averageOf(reflectionRef->getNonDiffuse()));
    outNumbers.add(reflectionRef->getExponent());
    // PhongMaterial::samplingProbabilities
    outNumbers.add(averageOf(reflectionRef->integrated(
        ScatteringComponent::reflectionComponents(ScatteringComponent::SCATTERING_ALL))));
}
