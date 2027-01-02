package interiors.rules;

import java.util.regex.Pattern;

/**
The path of a sound, relative to the folder of sounds. It has one character for each byte of its name in the disk,
because the names of an old collection are not always UTF-8.
*/
public final class SoundPath
{
    private static final int LONGEST = 4096;
    /** Names that are not hidden, nor `.` nor `..` */
    private static final Pattern FORM = Pattern.compile("[^/.\\x00\\u0100-\\uffff][^/\\x00\\u0100-\\uffff]*" +
        "(/[^/.\\x00\\u0100-\\uffff][^/\\x00\\u0100-\\uffff]*)*");

    private SoundPath()
    {
    }

    public static boolean isRight(String path)
    {
        return path.length() <= LONGEST && FORM.matcher(path).matches();
    }
}
