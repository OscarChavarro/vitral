#include <emscripten.h>
#include <fluidsynth.h>
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define PROGRAMS 128
#define KEYS 128
#define CHANNELS 16
#define PERCUSSION_CHANNEL 9
#define PERCUSSION_BANK 128
#define VOICES 64
#define BLOCK 64
#define LEVELS 6
#define HELD_LEVEL 2
#define RELEASED_LEVEL 3
#define SILENCE 96.0
#define UNHEARD 72.0
#define CENTIBELS 10.0
#define CENTS 100.0
#define PAN_RANGE 500.0
#define INSTANT -12000.0f
#define LONGEST 8000.0f
#define PI 3.14159265358979323846

typedef struct {
    double frequency;
    double depth;
    double sweep;
} Oscillation;

typedef struct {
    double sampleRate;
    double rootPitch;
    double lowPitch;
    double highPitch;
    double scaleKey;
    double scale;
    double balance;
    double loopStart;
    double loopEnd;
    double held;
    double levels[LEVELS];
    double speeds[LEVELS];
    Oscillation tremolo;
    Oscillation vibrato;
} RegionData;

typedef struct {
    RegionData data;
    fluid_sample_t *sample;
} Region;

typedef struct {
    Region *regions;
    int count;
} Instrument;

typedef struct {
    fluid_voice_t *voice;
    unsigned int id;
    const Region *region;
    double transposition;
    double attenuation;
    double time;
    int level;
    int ending;
} Note;

static fluid_settings_t *settings;
static fluid_synth_t *synth;
static fluid_preset_t *programPresets[PROGRAMS];
static fluid_preset_t *percussionPreset;
static Instrument *instruments;
static int instrumentCount;
static int programs[PROGRAMS];
static int percussions[KEYS];
static int audible[CHANNELS];
static Note notes[VOICES];
static double sampleRate;
static int framesOfBlock;

static const char *fontName(fluid_sfont_t *font) {
    return "patches";
}

static fluid_preset_t *fontPreset(fluid_sfont_t *font, int bank, int program) {
    return bank == PERCUSSION_BANK ? percussionPreset : programPresets[program & (PROGRAMS - 1)];
}

static int freeFont(fluid_sfont_t *font) {
    for (int i = 0; i < PROGRAMS; i++) {
        delete_fluid_preset(programPresets[i]);
    }
    delete_fluid_preset(percussionPreset);
    delete_fluid_sfont(font);
    return 0;
}

static const char *presetName(fluid_preset_t *preset) {
    return "patch";
}

static int presetBank(fluid_preset_t *preset) {
    return preset == percussionPreset ? PERCUSSION_BANK : 0;
}

static int presetProgram(fluid_preset_t *preset) {
    return preset == percussionPreset ? 0 : (int)(intptr_t)fluid_preset_get_data(preset);
}

static void freePreset(fluid_preset_t *preset) {
}

static const Region *regionOfKey(const Instrument *instrument, int key) {
    int nearest = 0;
    for (int i = 0; i < instrument->count; i++) {
        const RegionData *data = &instrument->regions[i].data;
        if (key >= data->lowPitch && key <= data->highPitch) {
            return &instrument->regions[i];
        }
        if (fabs(data->rootPitch - key) < fabs(instrument->regions[nearest].data.rootPitch - key)) {
            nearest = i;
        }
    }
    return instrument->count > 0 ? &instrument->regions[nearest] : NULL;
}

static const Region *regionOf(int channel, int program, int key) {
    const int index = channel == PERCUSSION_CHANNEL ? percussions[key] : programs[program];
    return index < 0 ? NULL : regionOfKey(&instruments[index], key);
}

static int isOfNote(const Note *note) {
    return note->voice != NULL && fluid_voice_get_id(note->voice) == note->id &&
           fluid_voice_is_playing(note->voice);
}

static double oscillate(const Oscillation *oscillation, double time) {
    const double part = time < oscillation->sweep ? time / oscillation->sweep : 1.0;
    return part * sin(2.0 * PI * oscillation->frequency * time);
}

static void set(fluid_voice_t *voice, int generator, double value) {
    fluid_voice_gen_set(voice, generator, (float)value);
    fluid_voice_update_param(voice, generator);
}

static void endNote(Note *note) {
    set(note->voice, GEN_VOLENVRELEASE, INSTANT);
    fluid_synth_stop(synth, note->id);
    note->voice = NULL;
}

static int advanceEnvelope(Note *note, double seconds) {
    const RegionData *data = &note->region->data;
    while (note->level < LEVELS && seconds > 0.0) {
        if (data->held != 0.0 && !note->ending && note->level > HELD_LEVEL) {
            return 1;
        }
        const double way = data->levels[note->level] - note->attenuation;
        const double reach = data->speeds[note->level] * seconds;
        if (fabs(way) > reach) {
            note->attenuation += way > 0.0 ? reach : -reach;
            return !(note->ending && reach == 0.0);
        }
        seconds -= way == 0.0 ? 0.0 : fabs(way) / data->speeds[note->level];
        note->attenuation = data->levels[note->level];
        note->level++;
    }
    return note->level < LEVELS || (!note->ending && note->attenuation < UNHEARD);
}

static void advanceNote(Note *note, double seconds) {
    const RegionData *data = &note->region->data;
    const int released = !fluid_voice_is_on(note->voice) && !fluid_voice_is_sustained(note->voice) &&
                         !fluid_voice_is_sostenuto(note->voice);
    if (released && !note->ending) {
        note->ending = 1;
        note->level = note->level < RELEASED_LEVEL ? RELEASED_LEVEL : note->level;
    }
    if (!advanceEnvelope(note, seconds)) {
        endNote(note);
        return;
    }
    double attenuation = note->attenuation;
    if (data->tremolo.depth != 0.0) {
        attenuation -= 20.0 * log10(1.0 - 0.5 * data->tremolo.depth * (1.0 + oscillate(&data->tremolo, note->time)));
    }
    if (data->vibrato.depth != 0.0) {
        const double moved = data->vibrato.depth * oscillate(&data->vibrato, note->time);
        set(note->voice, GEN_FINETUNE, CENTS * (note->transposition + moved));
    }
    if (!audible[fluid_voice_get_channel(note->voice)]) {
        attenuation = 1.5 * SILENCE;
    }
    set(note->voice, GEN_ATTENUATION, CENTIBELS * attenuation);
    note->time += seconds;
}

// FluidSynth keeps the changes of its voices until the end of one of its public functions, such as this one
static void sendUpdates(void) {
    int value;
    fluid_synth_get_cc(synth, 0, 0, &value);
}

static void registerNote(fluid_voice_t *voice, const Region *region, double transposition) {
    Note *free = NULL;
    for (int i = 0; i < VOICES && free == NULL; i++) {
        if (notes[i].voice == voice || !isOfNote(&notes[i])) {
            free = &notes[i];
        }
    }
    if (free == NULL) {
        return;
    }
    free->voice = voice;
    free->id = fluid_voice_get_id(voice);
    free->region = region;
    free->transposition = transposition;
    free->attenuation = SILENCE;
    free->time = 0.0;
    free->level = 0;
    free->ending = 0;
}

static int startNote(fluid_preset_t *preset, fluid_synth_t *owner, int channel, int key, int velocity) {
    const Region *region = regionOf(channel, presetProgram(preset), key);
    if (region == NULL) {
        return FLUID_OK;
    }
    const RegionData *data = &region->data;
    fluid_voice_t *voice = fluid_synth_alloc_voice(owner, region->sample, channel, key, velocity);
    if (voice == NULL) {
        return FLUID_FAILED;
    }
    const double transposition = data->scaleKey + (key - data->scaleKey) * data->scale - data->rootPitch;
    fluid_voice_gen_set(voice, GEN_SAMPLEMODE, data->loopEnd > data->loopStart ? 1.0f : 0.0f);
    fluid_voice_gen_set(voice, GEN_SCALETUNE, 0.0f);
    fluid_voice_gen_set(voice, GEN_FINETUNE, (float)(CENTS * transposition));
    fluid_voice_gen_set(voice, GEN_PAN, (float)(PAN_RANGE * data->balance));
    fluid_voice_gen_set(voice, GEN_VOLENVATTACK, INSTANT);
    fluid_voice_gen_set(voice, GEN_VOLENVRELEASE, LONGEST);
    fluid_synth_start_voice(owner, voice);
    set(voice, GEN_ATTENUATION, CENTIBELS * SILENCE);
    registerNote(voice, region, transposition);
    return FLUID_OK;
}

static void removeModulator(int source, int sourceFlags, int otherSource, int otherFlags, int destination) {
    fluid_mod_t *modulator = new_fluid_mod();
    fluid_mod_set_source1(modulator, source, sourceFlags);
    fluid_mod_set_source2(modulator, otherSource, otherFlags);
    fluid_mod_set_dest(modulator, destination);
    fluid_synth_remove_default_mod(synth, modulator);
    delete_fluid_mod(modulator);
}

static void removeModulators(void) {
    const int linear = FLUID_MOD_LINEAR | FLUID_MOD_UNIPOLAR | FLUID_MOD_POSITIVE;
    removeModulator(1, FLUID_MOD_CC | linear, 0, 0, GEN_VIBLFOTOPITCH);
    removeModulator(FLUID_MOD_CHANNELPRESSURE, FLUID_MOD_GC | linear, 0, 0, GEN_VIBLFOTOPITCH);
    removeModulator(FLUID_MOD_VELOCITY, FLUID_MOD_GC | FLUID_MOD_LINEAR | FLUID_MOD_UNIPOLAR | FLUID_MOD_NEGATIVE, 0, 0,
                    GEN_FILTERFC);
}

static void addPresets(void) {
    fluid_sfont_t *font = new_fluid_sfont(fontName, fontPreset, NULL, NULL, freeFont);
    for (int i = 0; i < PROGRAMS; i++) {
        programPresets[i] = new_fluid_preset(font, presetName, presetBank, presetProgram, startNote, freePreset);
        fluid_preset_set_data(programPresets[i], (void *)(intptr_t)i);
    }
    percussionPreset = new_fluid_preset(font, presetName, presetBank, presetProgram, startNote, freePreset);
    fluid_synth_add_sfont(synth, font);
}

EMSCRIPTEN_KEEPALIVE int openWaveTable(double rate, double gain) {
    for (int i = 0; i < PROGRAMS; i++) {
        programs[i] = -1;
    }
    for (int i = 0; i < KEYS; i++) {
        percussions[i] = -1;
    }
    for (int i = 0; i < CHANNELS; i++) {
        audible[i] = 1;
    }
    sampleRate = rate;
    fluid_set_log_function(FLUID_INFO, NULL, NULL);
    settings = new_fluid_settings();
    fluid_settings_setnum(settings, "synth.sample-rate", rate);
    fluid_settings_setnum(settings, "synth.gain", gain);
    fluid_settings_setint(settings, "synth.polyphony", VOICES);
    fluid_settings_setint(settings, "synth.reverb.active", 0);
    fluid_settings_setint(settings, "synth.chorus.active", 0);
    synth = new_fluid_synth(settings);
    if (synth == NULL) {
        return 0;
    }
    fluid_synth_set_interp_method(synth, -1, FLUID_INTERP_7THORDER);
    removeModulators();
    addPresets();
    fluid_synth_system_reset(synth);
    return 1;
}

EMSCRIPTEN_KEEPALIVE int addInstrument(int regionCount) {
    instruments = realloc(instruments, (instrumentCount + 1) * sizeof(Instrument));
    instruments[instrumentCount].regions = calloc(regionCount, sizeof(Region));
    instruments[instrumentCount].count = 0;
    return instrumentCount++;
}

EMSCRIPTEN_KEEPALIVE int getRegionNumberCount(void) {
    return sizeof(RegionData) / sizeof(double);
}

EMSCRIPTEN_KEEPALIVE void addRegion(int instrument, const double *numbers, const short *samples, int frames) {
    Region *region = &instruments[instrument].regions[instruments[instrument].count++];
    memcpy(&region->data, numbers, sizeof(RegionData));
    region->sample = new_fluid_sample();
    fluid_sample_set_sound_data(region->sample, (short *)samples, NULL, frames, (unsigned int)region->data.sampleRate, 1);
    fluid_sample_set_pitch(region->sample, 60, 0);
    if (region->data.loopEnd > region->data.loopStart) {
        fluid_sample_set_loop(region->sample, (unsigned int)region->data.loopStart, (unsigned int)region->data.loopEnd);
    }
}

EMSCRIPTEN_KEEPALIVE void setProgram(int program, int instrument) {
    programs[program] = instrument;
}

EMSCRIPTEN_KEEPALIVE void setPercussion(int key, int instrument) {
    percussions[key] = instrument;
}

EMSCRIPTEN_KEEPALIVE void setAudible(int channel, int value) {
    audible[channel] = value;
}

EMSCRIPTEN_KEEPALIVE void reset(void) {
    fluid_synth_system_reset(synth);
    for (int i = 0; i < VOICES; i++) {
        notes[i].voice = NULL;
    }
}

EMSCRIPTEN_KEEPALIVE void pressKey(int channel, int key, int velocity) {
    fluid_synth_noteon(synth, channel, key, velocity);
}

EMSCRIPTEN_KEEPALIVE void releaseKey(int channel, int key) {
    const Region *region = channel == PERCUSSION_CHANNEL ? regionOf(channel, 0, key) : NULL;
    if (region == NULL || region->data.loopEnd > region->data.loopStart) {
        fluid_synth_noteoff(synth, channel, key);
    }
}

EMSCRIPTEN_KEEPALIVE void changeController(int channel, int controller, int value) {
    fluid_synth_cc(synth, channel, controller, value);
}

EMSCRIPTEN_KEEPALIVE void changeProgram(int channel, int program) {
    fluid_synth_program_change(synth, channel, program);
}

EMSCRIPTEN_KEEPALIVE void bendPitch(int channel, int bend) {
    fluid_synth_pitch_bend(synth, channel, bend);
}

EMSCRIPTEN_KEEPALIVE void renderFrames(short *samples, int frames) {
    while (frames > 0) {
        if (framesOfBlock == 0) {
            for (int i = 0; i < VOICES; i++) {
                if (isOfNote(&notes[i])) {
                    advanceNote(&notes[i], BLOCK / sampleRate);
                }
            }
            sendUpdates();
        }
        const int part = frames < BLOCK - framesOfBlock ? frames : BLOCK - framesOfBlock;
        fluid_synth_write_s16(synth, part, samples, 0, 2, samples, 1, 2);
        samples += 2 * part;
        frames -= part;
        framesOfBlock = (framesOfBlock + part) % BLOCK;
    }
}
