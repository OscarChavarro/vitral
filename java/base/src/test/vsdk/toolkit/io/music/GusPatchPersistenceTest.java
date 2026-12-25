package vsdk.toolkit.io.music;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.ArrayList;
import java.util.Arrays;
import java.util.List;

import org.junit.jupiter.api.Test;
import org.junit.jupiter.api.io.TempDir;

import vsdk.toolkit.io.FilePersistenceElement;
import vsdk.toolkit.media.music.synthesis.SampledInstrument;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentBank;
import vsdk.toolkit.media.music.synthesis.SampledInstrumentMap;
import vsdk.toolkit.media.music.synthesis.SampledRegion;

import static vsdk.toolkit.GTestAssertions.expectDoubleEq;
import static vsdk.toolkit.GTestAssertions.expectEq;
import static vsdk.toolkit.GTestAssertions.expectFalse;
import static vsdk.toolkit.GTestAssertions.expectNe;
import static vsdk.toolkit.GTestAssertions.expectNear;
import static vsdk.toolkit.GTestAssertions.expectTrue;

/**
The tests of GusPatchPersistence, with their helpers.
*/
class GusPatchPersistenceTest
{
    private static void addNumber(ByteArrayOutputStream bytes, int value, int size)
    {
        for ( int i = 0; i < size; i++ ) {
            bytes.write(value >> 8 * i);
        }
    }

    private static void addText(ByteArrayOutputStream bytes, String text, int size)
    {
        for ( int i = 0; i < size; i++ ) {
            bytes.write(i < text.length() ? text.charAt(i) : 0);
        }
    }

    /**
    A patch of one instrument with one layer, whose sounds come then
    */
    private static ByteArrayOutputStream patchOf(int regions)
    {
        final ByteArrayOutputStream bytes = new ByteArrayOutputStream();
        addText(bytes, "GF1PATCH110", 12);
        addText(bytes, "ID#000002", 10);
        addText(bytes, "A patch of a test", 60);
        addNumber(bytes, 1, 1);
        addNumber(bytes, 14, 1);
        addNumber(bytes, 0, 1);
        addNumber(bytes, regions, 2);
        addNumber(bytes, 127, 2);
        addNumber(bytes, 0, 4);
        addText(bytes, "", 36);
        addNumber(bytes, 0, 2);
        addText(bytes, "Bell", 16);
        addNumber(bytes, 0, 4);
        addNumber(bytes, 1, 1);
        addText(bytes, "", 40);
        addNumber(bytes, 0, 1);
        addNumber(bytes, 0, 1);
        addNumber(bytes, 0, 4);
        addNumber(bytes, regions, 1);
        addText(bytes, "", 40);
        return bytes;
    }

    private static void addRegion(ByteArrayOutputStream bytes, int dataSize, int loopStart, int loopEnd, int root,
        int balance, int modes, int scale)
    {
        final byte[] rates = {63, 1, 64 + 32, (byte)(128 + 1), (byte)(192 + 1), 63};
        final byte[] offsets = {(byte)255, (byte)239, (byte)223, 15, 15, 15};
        final byte[] tremolo = {38, 76, (byte)255};
        final byte[] vibrato = {19, (byte)190, 64};
        addText(bytes, "sound", 7);
        addNumber(bytes, 0x48, 1);
        addNumber(bytes, dataSize, 4);
        addNumber(bytes, loopStart, 4);
        addNumber(bytes, loopEnd, 4);
        addNumber(bytes, 22050, 2);
        addNumber(bytes, 220000, 4);
        addNumber(bytes, 880000, 4);
        addNumber(bytes, root, 4);
        addNumber(bytes, 512, 2);
        addNumber(bytes, balance, 1);
        bytes.writeBytes(rates);
        bytes.writeBytes(offsets);
        bytes.writeBytes(tremolo);
        bytes.writeBytes(vibrato);
        addNumber(bytes, modes, 1);
        addNumber(bytes, 60, 2);
        addNumber(bytes, scale, 2);
        addText(bytes, "", 36);
    }

    private static SampledInstrument read(byte[] bytes)
    {
        try {
            return GusPatchPersistence.importPatch(FilePersistenceElement.ofBytes(bytes), bytes.length);
        }
        catch ( IOException e ) {
            return null;
        }
    }

    @Test
    void readsTheSoundsOfAPatch()
    {
        // Arrange: 16 bits with a loop, an envelope and the scale of a piano; and 8 unsigned bits with a fixed pitch
        final ByteArrayOutputStream bytes = patchOf(2);
        addRegion(bytes, 8, 2, 6, 440000, 7, 1 + 4 + 32 + 64, 1024);
        addNumber(bytes, 0x8000, 2);
        addNumber(bytes, 0x7FFF, 2);
        addNumber(bytes, 0x0001, 2);
        addNumber(bytes, 0xFFFF, 2);
        addRegion(bytes, 3, 0, 0, 880000, 15, 2, 0);
        addNumber(bytes, 0x80, 1);
        addNumber(bytes, 0xFF, 1);
        addNumber(bytes, 0x00, 1);

        // Action
        final SampledInstrument instrument = read(bytes.toByteArray());

        // Assert
        expectNe(null, instrument);
        expectEq("Bell", instrument.getName());
        expectEq(2, instrument.getRegionCount());
        final SampledRegion first = instrument.getRegion(0);
        expectEq(4, first.getSamples().length);
        expectEq((short)(-32768), first.getSamples()[0]);
        expectEq((short)32767, first.getSamples()[1]);
        expectEq((short)(-1), first.getSamples()[3]);
        expectEq(22050, first.getSampleRate());
        expectNear(69.0, first.getRootPitch(), 1e-9);
        expectNear(57.0, first.getLowPitch(), 1e-9);
        expectNear(81.0, first.getHighPitch(), 1e-9);
        expectDoubleEq(1.5, first.getLoopStart());
        expectDoubleEq(3.25, first.getLoopEnd());
        expectDoubleEq(0.0, first.getBalance());
        expectDoubleEq(72.0, first.pitchOf(72));
        expectTrue(first.getEnvelope().isHeld());
        expectNear(0.0, first.getEnvelope().getLevel(0), 1e-9);
        expectNear(6.0206, first.getEnvelope().getLevel(1), 1e-9);
        expectNear(90.309, first.getEnvelope().getLevel(3), 1e-9);
        expectNear(1037.145, first.getEnvelope().getSpeed(1), 1e-2);
        expectNear(4.0 * 1037.145, first.getEnvelope().getSpeed(2), 1e-1);
        expectNear(1.0, first.getTremolo().getSweep(), 1e-9);
        expectNear(2.0, first.getTremolo().getFrequency(), 1e-9);
        expectNear(0.25, first.getTremolo().getDepth(), 1e-9);
        expectNear(5.0, first.getVibrato().getFrequency(), 1e-9);

        final SampledRegion last = instrument.getRegion(1);
        expectEq(3, last.getSamples().length);
        expectEq((short)0, last.getSamples()[0]);
        expectEq((short)32512, last.getSamples()[1]);
        expectEq((short)(-32768), last.getSamples()[2]);
        expectFalse(last.hasLoop());
        expectDoubleEq(1.0, last.getBalance());
        expectDoubleEq(60.0, last.pitchOf(72));
    }

    @Test
    void turnsTheSoundsInReverse()
    {
        // Arrange
        final ByteArrayOutputStream bytes = patchOf(1);
        addRegion(bytes, 4, 0, 1, 440000, 0, 4 + 16, 1024);
        for ( int i = 1; i <= 4; i++ ) {
            addNumber(bytes, i, 1);
        }

        // Action
        final SampledInstrument instrument = read(bytes.toByteArray());

        // Assert
        expectNe(null, instrument);
        final SampledRegion region = instrument.getRegion(0);
        expectEq((short)(4 << 8), region.getSamples()[0]);
        expectEq((short)(1 << 8), region.getSamples()[3]);
        expectDoubleEq(2.75, region.getLoopStart());
        expectDoubleEq(3.5, region.getLoopEnd());
        expectDoubleEq(-1.0, region.getBalance());
    }

    @Test
    void rejectsWhatIsNotAPatch()
    {
        // Arrange: another signature, a patch that ends in its header, one without sounds and one cut
        final byte[] other = patchOf(1).toByteArray();
        other[0] = 'X';
        final byte[] start = Arrays.copyOf(patchOf(1).toByteArray(), 100);
        final byte[] empty = patchOf(0).toByteArray();
        final ByteArrayOutputStream missing = patchOf(1);
        addRegion(missing, 100, 0, 0, 440000, 7, 0, 1024);

        // Action and assert
        expectEq(null, read(other));
        expectEq(null, read(start));
        expectEq(null, read(empty));
        expectEq(null, read(missing.toByteArray()));
    }

    private static String messageOfFiles(Path folder, String file, SampledInstrumentBank bank)
    {
        try {
            GusPatchPersistence.importFiles(folder.toString(), new ArrayList<String>(List.of(file)), bank);
        }
        catch ( IOException e ) {
            return e.getMessage();
        }
        return "";
    }

    @Test
    void readsEachFileOfAFolderOnce(@TempDir Path folder) throws IOException
    {
        // Arrange
        final ByteArrayOutputStream patch = patchOf(1);
        addRegion(patch, 4, 0, 1, 440000, 7, 4, 1024);
        addNumber(patch, 0, 4);
        final byte[] bytes = patch.toByteArray();
        Files.write(folder.resolve("piano.pat"), bytes);
        Files.write(folder.resolve("bells.pat"), bytes);
        Files.write(folder.resolve("cut.pat"), Arrays.copyOf(bytes, bytes.length - 1));
        final SampledInstrumentBank bank = new SampledInstrumentBank(new SampledInstrumentMap());

        // Action
        GusPatchPersistence.importFiles(folder.toString(),
            new ArrayList<String>(List.of("piano", "bells", "piano")), bank);
        final String missingMessage = messageOfFiles(folder, "missing", bank);
        final String cutMessage = messageOfFiles(folder, "cut", bank);

        // Assert: the messages tell the file
        expectEq(2, bank.getInstrumentCount());
        expectEq("piano", bank.getFile(0));
        expectEq("bells", bank.getFile(1));
        expectEq("Bell", bank.getInstrument(1).getName());
        expectFalse(bank.hasFile("cut"));
        expectTrue(missingMessage.endsWith("missing.pat"), missingMessage);
        expectTrue(cutMessage.endsWith("cut.pat"), cutMessage);
    }

    private static byte[] changed(byte[] bytes, int position, int... values)
    {
        final byte[] copy = bytes.clone();
        for ( int i = 0; i < values.length; i++ ) {
            copy[position + i] = (byte)values[i];
        }
        return copy;
    }

    @Test
    void rejectsPatchesWithWrongSizesAndRates()
    {
        // Arrange: a sound with one byte more than the patch, one of a negative size, one without a rate and one
        // without a pitch
        final ByteArrayOutputStream patch = patchOf(1);
        final int region = patch.size();
        addRegion(patch, 4, 0, 1, 440000, 7, 4, 1024);
        addNumber(patch, 0, 4);
        final byte[] valid = patch.toByteArray();

        // Action and assert
        expectNe(null, read(valid));
        expectEq(null, read(changed(valid, region + 8, 5)));
        expectEq(null, read(changed(valid, region + 11, 0xFF)));
        expectEq(null, read(changed(valid, region + 20, 0, 0)));
        expectEq(null, read(changed(valid, region + 30, 0, 0, 0, 0)));
    }
}
