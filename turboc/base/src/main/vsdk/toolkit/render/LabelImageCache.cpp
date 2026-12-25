#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/common/color/ColorRgb.h"
#include "vsdk/toolkit/media/image/RGBAImageUncompressed.h"
#include "vsdk/toolkit/render/LabelImageCache.h"
#include "vsdk/toolkit/render/LabelImageProvider.h"

/// Text whose image gives the height of the labels of a font size
/// BORROW: string constant; never deleted.
static const char* const HEIGHT_REFERENCE_TEXT = "0";

LabelImageCache::LabelImageCache(LabelImageProvider* providerRef)
    : providerRef(providerRef)
{
}

LabelImageCache::~LabelImageCache()
{
    ArrayList<RGBAImageUncompressed*> all = releaseAll();

    for ( long i = 0; i < all.size(); i++ ) {
        delete all.get(i);
    }
}

String LabelImageCache::keyOf(const String& text,
                                    const ColorRgb& color, int fontSize)
{
    return String::valueOf(fontSize) + "|" +
        String::valueOf(color.r()) + "," +
        String::valueOf(color.g()) + "," +
        String::valueOf(color.b()) + "|" + text;
}

String LabelImageCache::visibleText(const String& text)
{
    if ( text.isEmpty() ) {
        return String(" ");
    }
    return text;
}

RGBAImageUncompressed* LabelImageCache::get(const String& text,
    const ColorRgb& color, int fontSize)
{
    String key = keyOf(text, color, fontSize);
    long i;

    for ( i = 0; i < usedImages.size(); i++ ) {
        if ( usedImages.get(i).key.equals(key) ) {
            return usedImages.get(i).image;
        }
    }
    ImageEntry entry;
    entry.key = key;
    entry.image = NULL;
    for ( i = 0; i < images.size(); i++ ) {
        if ( images.get(i).key.equals(key) ) {
            entry.image = images.get(i).image;
            images.remove(i);
            break;
        }
    }
    if ( entry.image == NULL ) {
        entry.image = providerRef->createLabelImage(visibleText(text), color,
                                                 fontSize);
    }
    usedImages.add(entry);
    return entry.image;
}

const LabelImageCache::SizeEntry& LabelImageCache::size(
    const String& text, int fontSize) const
{
    String key = String::valueOf(fontSize) + "|" + text;
    long i;

    for ( i = 0; i < usedSizes.size(); i++ ) {
        if ( usedSizes.get(i).key.equals(key) ) {
            return usedSizes.get(i);
        }
    }
    SizeEntry entry;
    BOOLEAN found = FALSE;
    entry.key = key;
    entry.width = 0;
    entry.height = 0;
    for ( i = 0; i < sizes.size(); i++ ) {
        if ( sizes.get(i).key.equals(key) ) {
            entry = sizes.get(i);
            sizes.remove(i);
            found = TRUE;
            break;
        }
    }
    if ( !found ) {
        /// OWN: new image of the provider, made only to measure it; deleted at the end of this
        /// block.
        RGBAImageUncompressed* image = providerRef->createLabelImage(
            visibleText(text), ColorRgb(1, 1, 1), fontSize);
        if ( image != NULL ) {
            entry.width = image->getXSize();
            entry.height = image->getYSize();
            delete image;
        }
    }
    usedSizes.add(entry);
    return usedSizes.get(usedSizes.size() - 1);
}

int LabelImageCache::getTextWidth(const String& text,
                                  int fontSize) const
{
    return size(text, fontSize).width;
}

int LabelImageCache::getTextHeight(int fontSize) const
{
    return size(String(HEIGHT_REFERENCE_TEXT), fontSize).height;
}

ArrayList<RGBAImageUncompressed*> LabelImageCache::releaseUnused()
{
    ArrayList<RGBAImageUncompressed*> unused;

    for ( long i = 0; i < images.size(); i++ ) {
        unused.add(images.get(i).image);
    }
    images = usedImages;
    usedImages.clear();
    sizes = usedSizes;
    usedSizes.clear();
    return unused;
}

ArrayList<RGBAImageUncompressed*> LabelImageCache::releaseAll()
{
    ArrayList<RGBAImageUncompressed*> all;
    long i;

    for ( i = 0; i < images.size(); i++ ) {
        all.add(images.get(i).image);
    }
    for ( i = 0; i < usedImages.size(); i++ ) {
        all.add(usedImages.get(i).image);
    }
    images.clear();
    usedImages.clear();
    sizes.clear();
    usedSizes.clear();
    return all;
}
