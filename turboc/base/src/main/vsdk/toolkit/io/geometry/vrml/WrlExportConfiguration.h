#ifndef __WRL_EXPORT_CONFIGURATION__
#define __WRL_EXPORT_CONFIGURATION__

#include "vsdk/toolkit/common/VSDK.h"

#include "java/lang/String.h"
#include "java/util/ArrayList.h"

/**
Options of `WrlSceneExporter` and of the text it gives to `WriterWrl`.
*/
class WrlExportConfiguration {
  private:
    int significantDigits;
    BOOLEAN zUpToYUp;
    BOOLEAN omittingDefaults;
    String title;
    ArrayList<String> info;
    ArrayList<String> navigationTypes;
    BOOLEAN headlight;

  public:
    /**
    Shortest numbers, Z up scenes written Y up, defaults omitted, no
    WorldInfo and no NavigationInfo
    */
    WrlExportConfiguration();

    /// 0 for the shortest text that reads back as the same number, else 1 to 17
    int getSignificantDigits() const;
    void setSignificantDigits(int digits);

    /**
    True to write a VITRAL scene (Z up) as VRML expects it (Y up): the
    inverse of the rotation that `WrlSceneImporter` applies
    */
    BOOLEAN isZUpToYUp() const;
    void setZUpToYUp(BOOLEAN convert);

    /// True to leave out the fields whose value is their default
    BOOLEAN isOmittingDefaults() const;
    void setOmittingDefaults(BOOLEAN omitting);

    /// WorldInfo is written when the title or the info is not empty
    const String &getTitle() const;
    void setTitle(const String &text);
    const ArrayList<String> &getInfo() const;
    void setInfo(const ArrayList<String> &lines);

    /// NavigationInfo is written when its types are not empty
    const ArrayList<String> &getNavigationTypes() const;
    void setNavigationTypes(const ArrayList<String> &types);
    BOOLEAN isHeadlight() const;
    void setHeadlight(BOOLEAN on);
};

#endif
