#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>

#include "java/io/File.h"
#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
class MicrofacetConfig {
private:
    String name;
    ColorRgb ambient;
    ColorRgb diffuse;
    ColorRgb specular;
    BOOLEAN doubleSided;
    double reflectionCoefficient;
    double refractionCoefficient;
    double opacity;
    double phongExponent;
    double roughness;
    double alpha;
    ColorRgb fresnelF0;
    ColorRgb eta;
    ColorRgb kappa;
    double kd;
    double ks;
    int fresnelModel;
    int ndfModel;
    int geometryModel;

public:
    // C++ port note: an explicit copy constructor, as gcc 2.7.2 crashes on
    // the implicit one
    MicrofacetConfig()
    {
    }

    MicrofacetConfig(const MicrofacetConfig& other) :
        name(other.name),
        ambient(other.ambient),
        diffuse(other.diffuse),
        specular(other.specular),
        doubleSided(other.doubleSided),
        reflectionCoefficient(other.reflectionCoefficient),
        refractionCoefficient(other.refractionCoefficient),
        opacity(other.opacity),
        phongExponent(other.phongExponent),
        roughness(other.roughness),
        alpha(other.alpha),
        fresnelF0(other.fresnelF0),
        eta(other.eta),
        kappa(other.kappa),
        kd(other.kd),
        ks(other.ks),
        fresnelModel(other.fresnelModel),
        ndfModel(other.ndfModel),
        geometryModel(other.geometryModel)
    {
    }

    const String& getName() const { return name; }
    void setName(const String& value) { name = value; }
    const ColorRgb& getAmbient() const { return ambient; }
    void setAmbient(const ColorRgb& value) { ambient = value; }
    const ColorRgb& getDiffuse() const { return diffuse; }
    void setDiffuse(const ColorRgb& value) { diffuse = value; }
    const ColorRgb& getSpecular() const { return specular; }
    void setSpecular(const ColorRgb& value) { specular = value; }
    BOOLEAN isDoubleSided() const { return doubleSided; }
    void setDoubleSided(BOOLEAN value) { doubleSided = value; }
    double getReflectionCoefficient() const { return reflectionCoefficient; }
    void setReflectionCoefficient(double value) { reflectionCoefficient = value; }
    double getRefractionCoefficient() const { return refractionCoefficient; }
    void setRefractionCoefficient(double value) { refractionCoefficient = value; }
    double getOpacity() const { return opacity; }
    void setOpacity(double value) { opacity = value; }
    double getPhongExponent() const { return phongExponent; }
    void setPhongExponent(double value) { phongExponent = value; }
    double getRoughness() const { return roughness; }
    void setRoughness(double value) { roughness = value; }
    double getAlpha() const { return alpha; }
    void setAlpha(double value) { alpha = value; }
    const ColorRgb& getFresnelF0() const { return fresnelF0; }
    void setFresnelF0(const ColorRgb& value) { fresnelF0 = value; }
    const ColorRgb& getEta() const { return eta; }
    void setEta(const ColorRgb& value) { eta = value; }
    const ColorRgb& getKappa() const { return kappa; }
    void setKappa(const ColorRgb& value) { kappa = value; }
    double getKd() const { return kd; }
    void setKd(double value) { kd = value; }
    double getKs() const { return ks; }
    void setKs(double value) { ks = value; }
    int getFresnelModel() const { return fresnelModel; }
    void setFresnelModel(int value) { fresnelModel = value; }
    int getNdfModel() const { return ndfModel; }
    void setNdfModel(int value) { ndfModel = value; }
    int getGeometryModel() const { return geometryModel; }
    void setGeometryModel(int value) { geometryModel = value; }
};

static String trim(const String& s)
{
    size_t a = 0;
    while ( a < (size_t)s.length() && isspace((unsigned char)s.charAt(a)) ) a++;
    size_t b = s.length();
    while ( b > a && isspace((unsigned char)s.charAt(b - 1)) ) b--;
    return s.substring(a, b);
}

static String lower(const String& s)
{
    return s.toLowerCase();
}

static double clamp01(double v)
{
    if ( v < 0.0 ) return 0.0;
    if ( v > 1.0 ) return 1.0;
    return v;
}

static double parseDoubleOr(const String& s, double fallback)
{
    const String trimmed = trim(s);
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* strRef = trimmed.c_str();
    /// BORROW: points into the parsed text; valid during this call.
    char* endptrRef = NULL;
    double val = strtod(strRef, &endptrRef);
    if (endptrRef == strRef) return fallback;
    return val;
}

static int parseIntOr(const String& s, int fallback)
{
    const String trimmed = trim(s);
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* strRef = trimmed.c_str();
    /// BORROW: points into the parsed text; valid during this call.
    char* endptrRef = NULL;
    long val = strtol(strRef, &endptrRef, 10);
    if (endptrRef == strRef) return fallback;
    return (int)val;
}

static void splitCsv(const String& line, ArrayList<String>& cols)
{
    int prev = 0;
    for (int i = 0; i <= (int)line.length(); i++) {
        if (i == (int)line.length() || line.charAt(i) == ',') {
            cols.add(line.substring(prev, i));
            prev = i + 1;
        }
    }
}

static int columnIndex(const ArrayList<String>& header, const String& n)
{
    const String needle = lower(n);
    for ( long int i = 0; i < header.size(); i++ ) {
        if ( lower(trim(header.get(i))).equals(needle) ) return (int)i;
    }
    return -1;
}

static MicrofacetConfig defaultConfig()
{
    MicrofacetConfig c;
    c.setName("Copper");
    c.setAmbient(ColorRgb(0.1, 0.1, 0.1));
    c.setDiffuse(ColorRgb(0.955008, 0.637427, 0.538163));
    c.setSpecular(ColorRgb(0.955008, 0.637427, 0.538163));
    c.setDoubleSided(TRUE);
    c.setReflectionCoefficient(0.0);
    c.setRefractionCoefficient(0.0);
    c.setOpacity(1.0);
    c.setPhongExponent(40.0);
    c.setRoughness(0.35);
    c.setAlpha(c.getRoughness() * c.getRoughness());
    c.setFresnelF0(c.getSpecular());
    c.setEta(ColorRgb(0.2, 0.9, 1.1));
    c.setKappa(ColorRgb(3.9, 2.5, 2.4));
    c.setKd(1.0);
    c.setKs(1.0);
    c.setFresnelModel(MicroFacetedMaterial::FRESNEL_MODEL_SCHLICK);
    c.setNdfModel(MicroFacetedMaterial::NDF_MODEL_BECKMANN);
    c.setGeometryModel(MicroFacetedMaterial::GEOMETRY_MODEL_SMITH);
    return c;
}

static MicrofacetConfig loadFromCsv(const String& csvFileName, const String& materialName)
{
    MicrofacetConfig d = defaultConfig();
    if ( csvFileName.isEmpty() || materialName.isEmpty() ) return d;

    const String platformName = File::toPlatformName(csvFileName);
    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* inRef = fopen(platformName.c_str(), "r");
    if ( !inRef ) return d;

    char headerLineStr[4096];
    if ( !fgets(headerLineStr, sizeof(headerLineStr), inRef) ) { fclose(inRef); return d; }
    String headerLine(headerLineStr);
    ArrayList<String> header;
    splitCsv(headerLine, header);


    const int iName = columnIndex(header, "material_name");
    const int iRoughness = columnIndex(header, "roughness");
    const int iAlpha = columnIndex(header, "alpha");
    const int iKd = columnIndex(header, "kd");
    const int iKs = columnIndex(header, "ks");
    const int iDr = columnIndex(header, "diffuse_r");
    const int iDg = columnIndex(header, "diffuse_g");
    const int iDb = columnIndex(header, "diffuse_b");
    const int iF0r = columnIndex(header, "f0_r");
    const int iF0g = columnIndex(header, "f0_g");
    const int iF0b = columnIndex(header, "f0_b");
    const int iEtaR = columnIndex(header, "eta_r");
    const int iEtaG = columnIndex(header, "eta_g");
    const int iEtaB = columnIndex(header, "eta_b");
    const int iKappaR = columnIndex(header, "kappa_r");
    const int iKappaG = columnIndex(header, "kappa_g");
    const int iKappaB = columnIndex(header, "kappa_b");
    const int iFModel = columnIndex(header, "fresnel_model");
    const int iNdf = columnIndex(header, "ndf_model");
    const int iGeo = columnIndex(header, "geometry_model");

    const String target = lower(trim(materialName));
    char lineStr[4096];
    while ( fgets(lineStr, sizeof(lineStr), inRef) ) {
        String line(lineStr);
        if ( trim(line).isEmpty() ) continue;
        ArrayList<String> cols;
        splitCsv(line, cols);
        if ( iName < 0 || iName >= (int)cols.size() ) continue;
        const String rowName = trim(cols.get((long int)iName));
        if ( !lower(rowName).equals(target) ) continue;

        d.setName(rowName);
        if ( iRoughness >= 0 && iRoughness < (int)cols.size() ) d.setRoughness(clamp01(parseDoubleOr(cols.get((long int)iRoughness), d.getRoughness())));
        d.setAlpha(d.getRoughness() * d.getRoughness());
        if ( iAlpha >= 0 && iAlpha < (int)cols.size() ) d.setAlpha(clamp01(parseDoubleOr(cols.get((long int)iAlpha), d.getAlpha())));
        if ( iKd >= 0 && iKd < (int)cols.size() ) d.setKd(clamp01(parseDoubleOr(cols.get((long int)iKd), d.getKd())));
        if ( iKs >= 0 && iKs < (int)cols.size() ) d.setKs(clamp01(parseDoubleOr(cols.get((long int)iKs), d.getKs())));
        d.setDiffuse(ColorRgb(
            (iDr >= 0 && iDr < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iDr), d.getDiffuse().r()) : d.getDiffuse().r(),
            (iDg >= 0 && iDg < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iDg), d.getDiffuse().g()) : d.getDiffuse().g(),
            (iDb >= 0 && iDb < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iDb), d.getDiffuse().b()) : d.getDiffuse().b()));
        d.setFresnelF0(ColorRgb(
            (iF0r >= 0 && iF0r < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iF0r), d.getFresnelF0().r()) : d.getFresnelF0().r(),
            (iF0g >= 0 && iF0g < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iF0g), d.getFresnelF0().g()) : d.getFresnelF0().g(),
            (iF0b >= 0 && iF0b < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iF0b), d.getFresnelF0().b()) : d.getFresnelF0().b()));
        d.setSpecular(d.getFresnelF0());
        d.setEta(ColorRgb(
            (iEtaR >= 0 && iEtaR < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iEtaR), d.getEta().r()) : d.getEta().r(),
            (iEtaG >= 0 && iEtaG < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iEtaG), d.getEta().g()) : d.getEta().g(),
            (iEtaB >= 0 && iEtaB < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iEtaB), d.getEta().b()) : d.getEta().b()));
        d.setKappa(ColorRgb(
            (iKappaR >= 0 && iKappaR < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iKappaR), d.getKappa().r()) : d.getKappa().r(),
            (iKappaG >= 0 && iKappaG < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iKappaG), d.getKappa().g()) : d.getKappa().g(),
            (iKappaB >= 0 && iKappaB < (int)cols.size()) ? parseDoubleOr(cols.get((long int)iKappaB), d.getKappa().b()) : d.getKappa().b()));
        if ( iFModel >= 0 && iFModel < (int)cols.size() ) d.setFresnelModel(parseIntOr(cols.get((long int)iFModel), d.getFresnelModel()));
        if ( iNdf >= 0 && iNdf < (int)cols.size() ) d.setNdfModel(parseIntOr(cols.get((long int)iNdf), d.getNdfModel()));
        if ( iGeo >= 0 && iGeo < (int)cols.size() ) d.setGeometryModel(parseIntOr(cols.get((long int)iGeo), d.getGeometryModel()));
        fclose(inRef);
        return d;
    }
    fclose(inRef);
    return d;
}
MicroFacetedMaterial::MicroFacetedMaterial()
    : SimpleMaterial(
        defaultConfig().getName(),
        defaultConfig().getAmbient(),
        defaultConfig().getDiffuse(),
        defaultConfig().getSpecular(),
        defaultConfig().isDoubleSided(),
        defaultConfig().getReflectionCoefficient(),
        defaultConfig().getRefractionCoefficient(),
        defaultConfig().getOpacity(),
        defaultConfig().getPhongExponent()),
      roughness(defaultConfig().getRoughness()),
      alpha(defaultConfig().getAlpha()),
      fresnelF0(defaultConfig().getFresnelF0()),
      eta(defaultConfig().getEta()),
      kappa(defaultConfig().getKappa()),
      kd(defaultConfig().getKd()),
      ks(defaultConfig().getKs()),
      fresnelModel(defaultConfig().getFresnelModel()),
      ndfModel(defaultConfig().getNdfModel()),
      geometryModel(defaultConfig().getGeometryModel())
{
}

MicroFacetedMaterial::MicroFacetedMaterial(const MicroFacetedMaterial& other)
    : SimpleMaterial(other),
      roughness(other.roughness),
      alpha(other.alpha),
      fresnelF0(other.fresnelF0),
      eta(other.eta),
      kappa(other.kappa),
      kd(other.kd),
      ks(other.ks),
      fresnelModel(other.fresnelModel),
      ndfModel(other.ndfModel),
      geometryModel(other.geometryModel)
{
}

MicroFacetedMaterial::MicroFacetedMaterial(const String& csvFileName, const String& materialName)
    : SimpleMaterial(),
      roughness(0.35),
      alpha(0.35 * 0.35),
      fresnelF0(1, 1, 1),
      eta(0.2, 0.9, 1.1),
      kappa(3.9, 2.5, 2.4),
      kd(1.0),
      ks(1.0),
      fresnelModel(FRESNEL_MODEL_SCHLICK),
      ndfModel(NDF_MODEL_BECKMANN),
      geometryModel(GEOMETRY_MODEL_SMITH)
{
    MicrofacetConfig c = loadFromCsv(csvFileName, materialName);
    *this = MicroFacetedMaterial();
    SimpleMaterial tmp(
        c.getName(), c.getAmbient(), c.getDiffuse(), c.getSpecular(), c.isDoubleSided(),
        c.getReflectionCoefficient(), c.getRefractionCoefficient(), c.getOpacity(), c.getPhongExponent());
    *((SimpleMaterial*)this) = tmp;
    roughness = c.getRoughness();
    alpha = c.getAlpha();
    fresnelF0 = c.getFresnelF0();
    eta = c.getEta();
    kappa = c.getKappa();
    kd = c.getKd();
    ks = c.getKs();
    fresnelModel = c.getFresnelModel();
    ndfModel = c.getNdfModel();
    geometryModel = c.getGeometryModel();
}

Material *MicroFacetedMaterial::copy() const { return new MicroFacetedMaterial(*this); }

double MicroFacetedMaterial::getRoughness() const { return roughness; }
double MicroFacetedMaterial::getAlpha() const { return alpha; }
ColorRgb MicroFacetedMaterial::getFresnelF0() const { return ColorRgb(fresnelF0); }
ColorRgb MicroFacetedMaterial::getEta() const { return ColorRgb(eta); }
ColorRgb MicroFacetedMaterial::getKappa() const { return ColorRgb(kappa); }
double MicroFacetedMaterial::getKd() const { return kd; }
double MicroFacetedMaterial::getKs() const { return ks; }
int MicroFacetedMaterial::getFresnelModel() const { return fresnelModel; }
int MicroFacetedMaterial::getNdfModel() const { return ndfModel; }
int MicroFacetedMaterial::getGeometryModel() const { return geometryModel; }

const Class MicroFacetedMaterial::CLASS = { "MicroFacetedMaterial", &SimpleMaterial::CLASS };

const Class *
MicroFacetedMaterial::getClass() const
{
    return &CLASS;
}
