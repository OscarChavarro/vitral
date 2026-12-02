#include "java/lang/Math.h"
#include "java/lang/String.h"
#include <cctype>
#include <cstdlib>

#include <java/lang/Math.h>
#include "CommandLineOptions.h"
#include "../model/ShadersGeometryFixture.h"
#include "vsdk/toolkit/common/VSDKFatalException.h"
#include "vsdk/toolkit/common/logging/Logger.h"
#include "vsdk/toolkit/environment/material/RendererConfiguration.h"
CommandLineOptions::CommandLineOptions()
    : offline(false),
      method(ShaderOperationMode::OPENGL_4_1),
      hasRotation(false), rotationDegrees(0.0),
      hasLightRotation(false), lightRotationDegrees(0.0),
      hasWithTexture(false), withTexture(true),
      hasWithBumpMap(false), withBumpMap(true),
      hasShadingType(false), shadingType(RendererConfiguration::SHADING_TYPE_PHONG),
      hasTextureFilter(false), textureFilter(TextureFilterOption::LINEAR),
      hasMeridians(false), meridians(100),
      hasParallels(false), parallels(50),
      hasCpuTextureOffsetU(false), cpuTextureOffsetUTexels(-0.5),
      hasCpuTextureOffsetV(false), cpuTextureOffsetVTexels(-0.5),
      hasGeometry(false), geometry(ShadersGeometry::SPHERE),
      showHud(false), width(1100), height(900) {}

static java::String lower(const java::String& s)
{
    java::String out = s;
    out = out.toLowerCase();
    return out;
}

static bool startsWith(const java::String& s, const java::String& p)
{
    return s.length() >= p.length() && s.substring(0, p.length()).equals(p);
}

static ShaderOperationMode parseMethod(const java::String& raw)
{
    const java::String v = lower(raw);
    if (v.equals("opengl") || v.equals("opengl_4_1")) return ShaderOperationMode::OPENGL_4_1;
    if (v.equals("software")) return ShaderOperationMode::SOFTWARE;
    Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parseMethod", java::String("Unknown --method value: ").concat(raw).concat(". Use opengl or software.").c_str());
    throw VSDKFatalException(java::String("Unknown --method value: ").concat(raw).concat(". Use opengl or software."));
}

static int parseShading(const java::String& raw)
{
    const java::String v = lower(raw);
    if (v.equals("constant") || v.equals("nolight")) return RendererConfiguration::SHADING_TYPE_NOLIGHT;
    if (v.equals("flat")) return RendererConfiguration::SHADING_TYPE_FLAT;
    if (v.equals("gouraud")) return RendererConfiguration::SHADING_TYPE_GOURAUD;
    if (v.equals("phong")) return RendererConfiguration::SHADING_TYPE_PHONG;
    if (v.equals("cook") || v.equals("cook_torrance") || v.equals("cook-torrance") || v.equals("cooktorrance")) {
        return RendererConfiguration::SHADING_TYPE_COOK_TERRANCE;
    }
    Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parseShading", java::String("Unknown --shading value: ").concat(raw).c_str());
    throw VSDKFatalException(java::String("Unknown --shading value: ").concat(raw).c_str());
}

static CommandLineOptions::TextureFilterOption parseTextureFilter(const java::String& raw)
{
    const java::String v = lower(raw);
    if (v.equals("linear")) return CommandLineOptions::TextureFilterOption::LINEAR;
    if (v.equals("nearest")) return CommandLineOptions::TextureFilterOption::NEAREST;
    Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parseTextureFilter", java::String("Unknown --texture-filter value: ").concat(raw).c_str());
    throw VSDKFatalException(java::String("Unknown --texture-filter value: ").concat(raw).c_str());
}

static void applyFeatureSwitches(CommandLineOptions& o, const java::String& csv, bool enabled)
{
    size_t b = 0;
    while (b < csv.length()) {
        size_t e = csv.indexOf(',', b);
        if (e == -1) e = csv.length();
        const java::String t0 = lower(csv.substring(b, b + (e - b)));
        java::String t;
        for (size_t i = 0; i < t0.length(); ++i) {
            const unsigned char c = (unsigned char)t0.charAt(i);
            if (!std::isspace(c)) {
                char oneChar[2] = { t0.charAt(i), '\0' };
                t += oneChar;
            }
        }
        if (t.equals("texture") || t.equals("textures")) {
            o.hasWithTexture = true;
            o.withTexture = enabled;
        }
        else if (t.equals("bumpmap") || t.equals("bump") || t.equals("normalmap")) {
            o.hasWithBumpMap = true;
            o.withBumpMap = enabled;
        }
        else if (!t.isEmpty()) {
            Logger::reportMessage("CommandLineOptions", Logger::ERROR, "applyFeatureSwitches", java::String("Unknown feature in --with/--without: ").concat(t).c_str());
            throw VSDKFatalException(java::String("Unknown feature in --with/--without: ").concat(t).c_str());
        }
        b = e + 1;
    }
}

CommandLineOptions CommandLineOptions::parse(int argc, char** argv)
{
    CommandLineOptions o;
    for (int i = 1; i < argc; i++) {
        java::String arg(argv[i]);
        auto readValue = [&](const java::String& name)->java::String {
            if (i + 1 >= argc) {
                Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parse", java::String(name).concat(" requires a value").c_str());
                throw VSDKFatalException(java::String(name).concat(" requires a value"));
            }
            return java::String(argv[++i]);
        };

        if (arg.equals("--offline")) { o.offline = true; o.offlineOutputPath = readValue("--offline"); continue; }
        if (startsWith(arg, "--offline=")) { o.offline = true; o.offlineOutputPath = arg.substring(10); continue; }
        if (arg.equals("--method")) { o.method = parseMethod(readValue("--method")); continue; }
        if (startsWith(arg, "--method=")) { o.method = parseMethod(arg.substring(9)); continue; }
        if (arg.equals("--rotation")) { o.hasRotation = true; o.rotationDegrees = std::atof(readValue("--rotation").c_str()); continue; }
        if (startsWith(arg, "--rotation=")) { o.hasRotation = true; o.rotationDegrees = std::atof(arg.substring(11).c_str()); continue; }
        if (arg.equals("--light-rotation")) { o.hasLightRotation = true; o.lightRotationDegrees = std::atof(readValue("--light-rotation").c_str()); continue; }
        if (startsWith(arg, "--light-rotation=")) { o.hasLightRotation = true; o.lightRotationDegrees = std::atof(arg.substring(17).c_str()); continue; }
        if (arg.equals("--with")) { applyFeatureSwitches(o, readValue("--with"), true); continue; }
        if (startsWith(arg, "--with=")) { applyFeatureSwitches(o, arg.substring(7), true); continue; }
        if (arg.equals("--without")) { applyFeatureSwitches(o, readValue("--without"), false); continue; }
        if (startsWith(arg, "--without=")) { applyFeatureSwitches(o, arg.substring(10), false); continue; }
        if (arg.equals("--shading")) { o.hasShadingType = true; o.shadingType = parseShading(readValue("--shading")); continue; }
        if (startsWith(arg, "--shading=")) { o.hasShadingType = true; o.shadingType = parseShading(arg.substring(10)); continue; }
        if (arg.equals("--texture-filter")) { o.hasTextureFilter = true; o.textureFilter = parseTextureFilter(readValue("--texture-filter")); continue; }
        if (startsWith(arg, "--texture-filter=")) { o.hasTextureFilter = true; o.textureFilter = parseTextureFilter(arg.substring(17)); continue; }
        if (arg.equals("--meridians")) { o.hasMeridians = true; o.meridians = java::Math::max(3, std::atoi(readValue("--meridians").c_str())); continue; }
        if (startsWith(arg, "--meridians=")) { o.hasMeridians = true; o.meridians = java::Math::max(3, std::atoi(arg.substring(12).c_str())); continue; }
        if (arg.equals("--parallels")) { o.hasParallels = true; o.parallels = java::Math::max(2, std::atoi(readValue("--parallels").c_str())); continue; }
        if (startsWith(arg, "--parallels=")) { o.hasParallels = true; o.parallels = java::Math::max(2, std::atoi(arg.substring(12).c_str())); continue; }
        if (arg.equals("--cpu-texture-offset-u")) { o.hasCpuTextureOffsetU = true; o.cpuTextureOffsetUTexels = std::atof(readValue("--cpu-texture-offset-u").c_str()); continue; }
        if (startsWith(arg, "--cpu-texture-offset-u=")) { o.hasCpuTextureOffsetU = true; o.cpuTextureOffsetUTexels = std::atof(arg.substring(23).c_str()); continue; }
        if (arg.equals("--cpu-texture-offset-v")) { o.hasCpuTextureOffsetV = true; o.cpuTextureOffsetVTexels = std::atof(readValue("--cpu-texture-offset-v").c_str()); continue; }
        if (startsWith(arg, "--cpu-texture-offset-v=")) { o.hasCpuTextureOffsetV = true; o.cpuTextureOffsetVTexels = std::atof(arg.substring(23).c_str()); continue; }
        if (arg.equals("--width")) { o.width = java::Math::max(1, std::atoi(readValue("--width").c_str())); continue; }
        if (startsWith(arg, "--width=")) { o.width = java::Math::max(1, std::atoi(arg.substring(8).c_str())); continue; }
        if (arg.equals("--height")) { o.height = java::Math::max(1, std::atoi(readValue("--height").c_str())); continue; }
        if (startsWith(arg, "--height=")) { o.height = java::Math::max(1, std::atoi(arg.substring(9).c_str())); continue; }
        if (arg.equals("--geometry") || startsWith(arg, "--geometry=")) {
            const java::String value = arg.equals("--geometry") ? readValue("--geometry") : arg.substring(11);
            if (!ShadersGeometryFixture::parse(lower(value), o.geometry)) {
                Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parse", java::String("Unknown --geometry value: ").concat(value).concat(". Use sphere, quartic, blob, heightfield, csg or patch.").c_str());
                throw VSDKFatalException(java::String("Unknown --geometry value: ").concat(value));
            }
            o.hasGeometry = true;
            continue;
        }
        if (arg.equals("--hud")) { o.showHud = true; continue; }
        if (startsWith(arg, "--hud=")) { o.showHud = !lower(arg.substring(6)).equals("off"); continue; }
        Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parse", java::String("Unknown option: ").concat(arg).c_str());
        throw VSDKFatalException(java::String("Unknown option: ").concat(arg));
    }

    if (o.offline && o.offlineOutputPath.isEmpty()) {
        Logger::reportMessage("CommandLineOptions", Logger::ERROR, "parse", "--offline requires an output file path");
        throw VSDKFatalException("--offline requires an output file path");
    }
    return o;
}
