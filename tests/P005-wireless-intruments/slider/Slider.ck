// FIXME check how to add a Decay to note
//  when played the note naturally decays and stops
//
// check Envelopes and Shreds on tutotial series
// (https://www.youtube.com/watch?v=dnhC_DgvgFo)

public class Slider {
    SinOsc osc => dac;
    0 => osc.gain;
    0 => osc.freq;

    0 => int minNoteRawValue;
    0 => int maxNoteRawValue;

    fun Slider(int min, int max) {
        min => minNoteRawValue;
        max => maxNoteRawValue;
    }

    // Set pitch from a sensor value (0-4095)
    fun float setPitch(int value) {
        Std.scalef(value, minNoteRawValue, maxNoteRawValue, 72, 96) => float scaledValue;
        return Std.mtof(scaledValue);
    }

    fun void play(int value) {
        this.setPitch(value) => osc.freq;
        0.2 => osc.gain;
    }
}
