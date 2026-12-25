#ifndef __VSDK_GUS_PATCH_PERSISTENCE__
#define __VSDK_GUS_PATCH_PERSISTENCE__

#include "vsdk/toolkit/common/VSDK.h"
#include "java/lang/String.h"
#include "java/util/ArrayList.txx"
#include "vsdk/toolkit/media/music/synthesis/SampledEnvelope.h"
#include "vsdk/toolkit/media/music/synthesis/SampledOscillation.h"

class PersistenceElement;
class PersistenceLabel;
class SampledInstrument;
class SampledInstrumentBank;
class SampledRegion;

/**
Reads the patches of the Gravis UltraSound (PAT files of the versions 1.00 and 1.10), which Timidity and the freepats
use too, as `SampledInstrument`s: a header, an instrument, its layers, and the recorded sounds of each one with their
pitches, their loops, their envelopes and their samples, of 8 or 16 bits. Every number is little endian.

What is of the card stays here: the six points of an envelope are volumes of its chip (GF1), where 16 steps are the
double of loudness, with a speed for each one of a mantissa of 6 bits and one of four ranges; the loops count bytes,
with sixteenths of a frame; the frequencies are in thousandths of a hertz; and the sweeps, the rates and the depths of
the tremolo and the vibrato are the ones that Timidity takes. A sound of samples in reverse is turned around.

Each field is read on its own, inside the labels of its layer, its region and its envelope, whose texts tell what the
numbers of the card are.

C++ port of Java's `vsdk.toolkit.io.music.GusPatchPersistence`.
C++ port note: without exceptions (Turbo C++ 3.0), NULL or FALSE with the message of the IOException of the cpp port in
`outProblem`. In DOS an array has 64 KB at most, so a patch with a sound of more than 32767 samples is not read there.
*/
class GusPatchPersistence
{
  public:
    /// BORROW: string constant; never deleted.
    static const char *const EXTENSION;

  private:
    GusPatchPersistence();

    /**
    @return FALSE, with its problem, when the status of an operation is not PERSISTENCE_OK
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN check(int status, String *outProblemRef);

    /**
    What the label of the patch has
    @param outTextRef what the label says
    */
    /// BORROW: `outTextRef`, `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static SampledInstrument *importFields(PersistenceElement &in, long length, String *outTextRef, String *outProblemRef);

    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importHeader(PersistenceElement &in, String *outProblemRef);

    /**
    The regions of the layer are added to the ones of the layers before it
    @param room the bytes up to the end of the file
    @param outRegionCountRef the count of the regions of the layer
    */
    /// BORROW: `outRegionsRef`, `outRegionCountRef`, `outProblemRef`: valid during the call; never
    /// deleted here.
    static BOOLEAN importLayer(PersistenceElement &in, long room, ArrayList<SampledRegion> *outRegionsRef,
                               int *outRegionCountRef, String *outProblemRef);

    /**
    @param labelRef the one of the region, which gets its text
    */
    /// BORROW: `labelRef`, `outRegionsRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static BOOLEAN importRegion(PersistenceElement &in, long room, PersistenceLabel *labelRef,
                                ArrayList<SampledRegion> *outRegionsRef, String *outProblemRef);

    /// BORROW: `nameRef`, `outValueRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static BOOLEAN importByte(PersistenceElement &in, const char *nameRef, String (*describe)(long), int *outValueRef,
                              String *outProblemRef);

    /// BORROW: `nameRef`, `outValueRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static BOOLEAN importShort(PersistenceElement &in, const char *nameRef, String (*describe)(long), long *outValueRef,
                               String *outProblemRef);

    /// BORROW: `nameRef`, `outFrequencyRef`, `outProblemRef`: valid during the call; never deleted
    /// here.
    static BOOLEAN importFrequency(PersistenceElement &in, const char *nameRef, unsigned long *outFrequencyRef,
                                   String *outProblemRef);

    static String describeRegion(const SampledRegion &region);

    static String describeSounds(long count);

    static String describeFractions(long fractions);

    static String describeFrequency(unsigned long frequency);

    static String describeBalance(long balance);

    static String describeModes(long modes);

    static String describeScaleKey(long key);

    static String describeScale(long scale);

    static String describeRate(long rate);

    static String describeOffset(long offset);

    static String describeSweep(long sweep);

    static String describeOscillationRate(long rate);

    static String describeDepth(long depth);

    static double balanceOf(int balance);

    /**
    The decibels of a second of a rate of an envelope
    */
    static double speedOf(int rate);

    /**
    The decibels that an offset of an envelope takes
    */
    static double lossOf(int offset);

    static void setLoop(SampledRegion &region, unsigned long loopStart, unsigned long loopEnd, int fractions,
                        int modes);

    /**
    The samples of a region, read at once, as the ones of 16 bits with a sign
    */
    /// BORROW: `outSamplesRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importSamples(PersistenceElement &in, long size, int modes, ArrayList<short> *outSamplesRef,
                                 String *outProblemRef);

    static ArrayList<short> samplesOf(const ArrayList<unsigned char> &data, int modes);

    /**
    The six points of an envelope: the speeds of the ways to them, and then their volumes. Whether the key holds it is
    in the modes, which come later.
    */
    /// BORROW: `outEnvelopeRef`, `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importEnvelope(PersistenceElement &in, SampledEnvelope *outEnvelopeRef, String *outProblemRef);

    /**
    @param wholeDepth the depth of its maximum
    */
    /// BORROW: `nameRef`, `outOscillationRef`, `outProblemRef`: valid during the call; never
    /// deleted here.
    static BOOLEAN importOscillation(PersistenceElement &in, const char *nameRef, double wholeDepth,
                                     SampledOscillation *outOscillationRef, String *outProblemRef);

    static double pitchOf(unsigned long frequency);

  public:
    /**
    The instrument of a patch, owned by the caller. Throws java::IOException when it can not be read or it is not a
    patch.
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    /// OWN (return): new object; the caller deletes it.
    static SampledInstrument *importPatch(PersistenceElement &in, long length, String *outProblemRef);

    /**
    Adds to a bank the instruments of some files of its map, without their extension, from a folder; the ones that it
    has are left alone. Throws java::IOException when one can not be read.
    */
    /// BORROW: `outProblemRef`: valid during the call; never deleted here.
    static BOOLEAN importFiles(const String &folder, const ArrayList<String> &files, SampledInstrumentBank &bank,
                               String *outProblemRef);
};

#endif
