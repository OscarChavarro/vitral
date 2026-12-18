package vsdk.toolkit.media.sound;

import org.junit.jupiter.api.Test;

import static org.assertj.core.api.Assertions.assertThat;

/**
The states and the positions of a `PcmSoundPlayer` over an output whose clock the test moves.
*/
class PcmSoundPlayerTest
{
    private static PcmSoundPlayer playerOf(FakePcmSoundOutput output)
    {
        return new PcmSoundPlayer(new PcmSound(10, 1, 8, new byte[20]), output);
    }

    @Test
    void playsPausesAndGoesOnFromThere()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(2.0);
        PcmSoundPlayer player = playerOf(output);

        assertThat(player.getDuration()).isEqualTo(2.0);
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.STOPPED);
        assertThat(player.play()).isTrue();
        output.advance(0.5);
        assertThat(player.getPosition()).isEqualTo(0.5);
        player.pause();
        assertThat(output.isPlaying()).isFalse();
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.PAUSED);
        assertThat(player.getPosition()).isEqualTo(0.5);
        player.play();
        output.advance(0.25);
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.PLAYING);
        assertThat(player.getPosition()).isEqualTo(0.75);
    }

    @Test
    void isStoppedAtItsStartAfterItsEnd()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(2.0);
        PcmSoundPlayer player = playerOf(output);

        player.play();
        output.advance(2.5);

        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.STOPPED);
        assertThat(player.getPosition()).isZero();
        assertThat(output.getStopCount()).isEqualTo(1);
    }

    @Test
    void goesToAPositionInEachState()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(2.0);
        PcmSoundPlayer player = playerOf(output);

        player.seek(0.0);
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.STOPPED);
        player.seek(1.0);
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.PAUSED);
        player.play();
        player.seek(1.5);
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.PLAYING);
        assertThat(player.getPosition()).isEqualTo(1.5);
        player.pause();
        player.seek(9.0);
        assertThat(player.getPosition()).isEqualTo(2.0);
        player.play();
        assertThat(player.getPosition()).isZero();
        player.stop();
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.STOPPED);
    }

    @Test
    void doesNotPlayWithoutADeviceOrWithoutSamples()
    {
        FakePcmSoundOutput output = new FakePcmSoundOutput(2.0);
        output.setBroken(true);
        PcmSoundPlayer player = playerOf(output);
        PcmSoundPlayer empty = new PcmSoundPlayer(new PcmSound(10, 1, 8, new byte[0]), new FakePcmSoundOutput(0.0));

        assertThat(player.play()).isFalse();
        assertThat(player.getState()).isEqualTo(PcmSoundPlayer.STOPPED);
        assertThat(empty.play()).isFalse();
        player.dispose();
        assertThat(output.isDisposed()).isTrue();
    }
}
