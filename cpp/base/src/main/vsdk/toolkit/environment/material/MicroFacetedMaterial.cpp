#include <cctype>
#include <cstdio>
#include <cstdlib>

#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/environment/material/MicroFacetedMaterial.h"
class MicrofacetConfig {
private:
    java::String name;
    ColorRgb ambient;
    ColorRgb diffuse;
    ColorRgb specular;
    bool doubleSided;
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
    const java::String& getName() const { return name; }
    void setName(const java::String& value) { name = value; }
    const ColorRgb& getAmbient() const { return ambient; }
    void setAmbient(const ColorRgb& value) { ambient = value; }
    const ColorRgb& getDiffuse() const { return diffuse; }
    void setDiffuse(const ColorRgb& value) { diffuse = value; }
    const ColorRgb& getSpecular() const { return specular; }
    void setSpecular(const ColorRgb& value) { specular = value; }
    bool isDoubleSided() const { return doubleSided; }
    void setDoubleSided(bool value) { doubleSided = value; }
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

static java::String trim(const java::String& s)
{
    size_t a = 0;
    while ( a < static_cast<size_t>(s.length()) && std::isspace((unsigned char)s.charAt(a)) ) a++;
    size_t b = s.length();
    while ( b > a && std::isspace((unsigned char)s.charAt(b - 1)) ) b--;
    return s.substring(a, a + (b - a));
}

static java::String lower(const java::String& s)
{
    return s.toLowerCase();
}

static double clamp01(double v)
{
    if ( v < 0.0 ) return 0.0;
    if ( v > 1.0 ) return 1.0;
    return v;
}

static double parseDoubleOr(const java::String& s, double fallback)
{
    const java::String trimmed = trim(s);
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* strRef = trimmed.c_str();
    /// BORROW: points into the parsed text; valid during this call.
    char* endptrRef = nullptr;
    double val = strtod(strRef, &endptrRef);
    if (endptrRef == strRef) return fallback;
    return val;
}

static int parseIntOr(const java::String& s, int fallback)
{
    const java::String trimmed = trim(s);
    /// BORROW: result of `String::c_str`; valid in this function; never deleted here.
    const char* strRef = trimmed.c_str();
    /// BORROW: points into the parsed text; valid during this call.
    char* endptrRef = nullptr;
    long val = strtol(strRef, &endptrRef, 10);
    if (endptrRef == strRef) return fallback;
    return (int)val;
}

static void splitCsv(const java::String& line, java::ArrayList<java::String>& cols)
{
    int prev = 0;
    for (int i = 0; i <= (int)line.length(); i++) {
        if (i == (int)line.length() || line.charAt(i) == ',') {
            cols.add(line.substring(prev, prev + (i - prev)));
            prev = i + 1;
        }
    }
}

static MicrofacetConfig defaultConfig()
{
    MicrofacetConfig c;
    c.setName("Copper");
    c.setAmbient(ColorRgb(0.1, 0.1, 0.1));
    c.setDiffuse(ColorRgb(0.955008, 0.637427, 0.538163));
    c.setSpecular(ColorRgb(0.955008, 0.637427, 0.538163));
    c.setDoubleSided(true);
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

static MicrofacetConfig loadFromCsv(const java::String& csvFileName, const java::String& materialName)
{
    MicrofacetConfig d = defaultConfig();
    if ( csvFileName.isEmpty() || materialName.isEmpty() ) return d;

    /// BORROW: result of `fopen`; valid in this function; never deleted here.
    FILE* inRef = fopen(csvFileName.c_str(), "r");
    if ( !inRef ) return d;

    char headerLineStr[4096];
    if ( !fgets(headerLineStr, sizeof(headerLineStr), inRef) ) { fclose(inRef); return d; }
    java::String headerLine(headerLineStr);
    java::ArrayList<java::String> header;
    splitCsv(headerLine, header);

    auto idx = [&](const java::String& n) -> int {
        const java::String needle = lower(n);
        for ( long int i = 0; i < header.size(); i++ ) {
            if ( lower(trim(header.get(i))).equals(needle) ) return (int)i;
        }
        return -1;
    };

    const int iName = idx("material_name");
    const int iRoughness = idx("roughness");
    const int iAlpha = idx("alpha");
    const int iKd = idx("kd");
    const int iKs = idx("ks");
    const int iDr = idx("diffuse_r");
    const int iDg = idx("diffuse_g");
    const int iDb = idx("diffuse_b");
    const int iF0r = idx("f0_r");
    const int iF0g = idx("f0_g");
    const int iF0b = idx("f0_b");
    const int iEtaR = idx("eta_r");
    const int iEtaG = idx("eta_g");
    const int iEtaB = idx("eta_b");
    const int iKappaR = idx("kappa_r");
    const int iKappaG = idx("kappa_g");
    const int iKappaB = idx("kappa_b");
    const int iFModel = idx("fresnel_model");
    const int iNdf = idx("ndf_model");
    const int iGeo = idx("geometry_model");

    const java::String target = lower(trim(materialName));
    char lineStr[4096];
    while ( fgets(lineStr, sizeof(lineStr), inRef) ) {
        java::String line(lineStr);
        if ( trim(line).isEmpty() ) continue;
        java::ArrayList<java::String> cols;
        splitCsv(line, cols);
        if ( iName < 0 || iName >= (int)cols.size() ) continue;
        const java::String rowName = trim(cols.get((long int)iName));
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

MicroFacetedMaterial::MicroFacetedMaterial(const java::String& csvFileName, const java::String& materialName)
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
