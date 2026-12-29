// SPDX-License-Identifier: GPL-3.0-only
#include <math.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include <lv2/atom/atom.h>
#include <lv2/atom/util.h>
#include <lv2/core/lv2.h>
#include <lv2/midi/midi.h>
#include <lv2/urid/urid.h>

#define PLUGIN_URI "urn:dub-siren:plugin"
#define TWO_PI 6.2831853071795864769
#define MAX_DELAY_SECONDS 1.5f

enum {
  PORT_MIDI,
  PORT_AUDIO,
  PORT_RATE,
  PORT_RANGE,
  PORT_WAVEFORM,
  PORT_ATTACK,
  PORT_RELEASE,
  PORT_DELAY,
  PORT_FEEDBACK,
  PORT_WET,
  PORT_LEVEL,
  PORT_ENABLED,
  PORT_TRIGGER,
  PORT_TRIGGER_NOTE
};

typedef struct {
  const LV2_Atom_Sequence* midi;
  float* audio;
  const float* rate;
  const float* range;
  const float* waveform;
  const float* attack;
  const float* release;
  const float* delay;
  const float* feedback;
  const float* wet;
  const float* level;
  const float* enabled;
  const float* trigger;
  const float* trigger_note;
  float* delay_buffer;
  uint32_t delay_size;
  uint32_t delay_pos;
  LV2_URID midi_event;
  double sample_rate;
  float lfo_phase;
  float osc_phase;
  float envelope;
  float velocity;
  float note_hz;
  float rate_smooth;
  float range_smooth;
  float feedback_smooth;
  float wet_smooth;
  float level_smooth;
  float delay_samples;
  float smooth_alpha;
  uint8_t note;
  int midi_held;
  int trigger_held;
  int enabled_state;
  int held;
} DubSiren;

static float
control(const float* port, float fallback, float min, float max)
{
  const float value = port ? *port : fallback;
  return isfinite(value) ? fminf(max, fmaxf(min, value)) : fallback;
}

static float
poly_blep(float phase, float increment)
{
  if (phase < increment) {
    const float x = phase / increment;
    return x + x - x * x - 1.0f;
  }
  if (phase > 1.0f - increment) {
    const float x = (phase - 1.0f) / increment;
    return x * x + x + x + 1.0f;
  }
  return 0.0f;
}

static float
oscillator(DubSiren* self, float frequency, int waveform)
{
  const float increment = frequency / (float)self->sample_rate;
  const float phase = self->osc_phase;
  float sample;

  if (waveform == 1) {
    sample = phase < 0.5f ? -1.0f + 4.0f * phase : 3.0f - 4.0f * phase;
  } else if (waveform == 2) {
    sample = phase < 0.5f ? 1.0f : -1.0f;
    sample += poly_blep(phase, increment);
    sample -= poly_blep(fmodf(phase + 0.5f, 1.0f), increment);
  } else {
    sample = sinf((float)(TWO_PI * phase));
  }

  self->osc_phase += increment;
  if (self->osc_phase >= 1.0f) {
    self->osc_phase -= 1.0f;
  }
  return sample;
}

static float
read_delay(const DubSiren* self)
{
  const float delay = fminf((float)(self->delay_size - 2), fmaxf(1.0f, self->delay_samples));
  float read_pos = (float)self->delay_pos - delay;
  if (read_pos < 0.0f) {
    read_pos += (float)self->delay_size;
  }
  const uint32_t index = (uint32_t)read_pos;
  const uint32_t next = index + 1 == self->delay_size ? 0 : index + 1;
  const float fraction = read_pos - (float)index;
  return self->delay_buffer[index] + fraction * (self->delay_buffer[next] - self->delay_buffer[index]);
}

static void
render(DubSiren* self, uint32_t start, uint32_t end,
       float rate, float range, int waveform, float attack, float release,
       float delay_samples, float feedback, float wet, float level)
{
  const float inv_rate = 1.0f / (float)self->sample_rate;
  const float attack_step = 1.0f / fmaxf(1.0f, attack * (float)self->sample_rate);
  const float release_step = 1.0f / fmaxf(1.0f, release * (float)self->sample_rate);

  for (uint32_t i = start; i < end; ++i) {
    self->rate_smooth += self->smooth_alpha * (rate - self->rate_smooth);
    self->range_smooth += self->smooth_alpha * (range - self->range_smooth);
    self->feedback_smooth += self->smooth_alpha * (feedback - self->feedback_smooth);
    self->wet_smooth += self->smooth_alpha * (wet - self->wet_smooth);
    self->level_smooth += self->smooth_alpha * (level - self->level_smooth);
    self->delay_samples += self->smooth_alpha * (delay_samples - self->delay_samples);

    const float sweep = 0.5f - 0.5f * cosf((float)(TWO_PI * self->lfo_phase));
    const float frequency = fminf((float)(self->note_hz * exp2f(self->range_smooth * sweep)),
                                  (float)(0.45 * self->sample_rate));
    const float osc = oscillator(self, frequency, waveform);

    self->lfo_phase += self->rate_smooth * inv_rate;
    if (self->lfo_phase >= 1.0f) {
      self->lfo_phase -= 1.0f;
    }
    self->envelope = self->held ? fminf(1.0f, self->envelope + attack_step)
                                : fmaxf(0.0f, self->envelope - release_step);

    const float input = osc * self->envelope * self->velocity;
    const float echo = read_delay(self);
    self->delay_buffer[self->delay_pos] = tanhf(input + echo * self->feedback_smooth);
    self->delay_pos = self->delay_pos + 1 == self->delay_size ? 0 : self->delay_pos + 1;
    self->audio[i] = (input * (1.0f - self->wet_smooth) + echo * self->wet_smooth)
                     * self->level_smooth;
  }
}

static LV2_Handle
instantiate(const LV2_Descriptor* descriptor, double rate, const char* path,
            const LV2_Feature* const* features)
{
  (void)descriptor;
  (void)path;
  if (!isfinite(rate) || rate < 1.0 || rate > 768000.0) {
    return NULL;
  }

  const LV2_URID_Map* map = NULL;
  for (const LV2_Feature* const* feature = features; feature && *feature; ++feature) {
    if (!strcmp((*feature)->URI, LV2_URID__map)) {
      map = (const LV2_URID_Map*)(*feature)->data;
      break;
    }
  }
  if (!map) {
    return NULL;
  }

  DubSiren* self = (DubSiren*)calloc(1, sizeof(DubSiren));
  if (!self) {
    return NULL;
  }
  self->sample_rate = rate;
  self->note_hz = 440.0f;
  self->velocity = 1.0f;
  self->rate_smooth = 0.45f;
  self->range_smooth = 2.0f;
  self->feedback_smooth = 0.48f;
  self->wet_smooth = 0.35f;
  self->level_smooth = 0.8f;
  self->delay_samples = 0.32f * (float)rate;
  self->smooth_alpha = 1.0f - expf(-1.0f / (0.01f * (float)rate));
  self->delay_size = (uint32_t)ceil(rate * MAX_DELAY_SECONDS) + 2;
  self->delay_buffer = (float*)calloc(self->delay_size, sizeof(float));
  self->midi_event = map->map(map->handle, LV2_MIDI__MidiEvent);
  if (!self->delay_buffer || !self->midi_event) {
    free(self->delay_buffer);
    free(self);
    return NULL;
  }
  return self;
}

static void
connect_port(LV2_Handle instance, uint32_t port, void* data)
{
  DubSiren* self = (DubSiren*)instance;
  switch (port) {
  case PORT_MIDI: self->midi = (const LV2_Atom_Sequence*)data; break;
  case PORT_AUDIO: self->audio = (float*)data; break;
  case PORT_RATE: self->rate = (const float*)data; break;
  case PORT_RANGE: self->range = (const float*)data; break;
  case PORT_WAVEFORM: self->waveform = (const float*)data; break;
  case PORT_ATTACK: self->attack = (const float*)data; break;
  case PORT_RELEASE: self->release = (const float*)data; break;
  case PORT_DELAY: self->delay = (const float*)data; break;
  case PORT_FEEDBACK: self->feedback = (const float*)data; break;
  case PORT_WET: self->wet = (const float*)data; break;
  case PORT_LEVEL: self->level = (const float*)data; break;
  case PORT_ENABLED: self->enabled = (const float*)data; break;
  case PORT_TRIGGER: self->trigger = (const float*)data; break;
  case PORT_TRIGGER_NOTE: self->trigger_note = (const float*)data; break;
  }
}

static void
activate(LV2_Handle instance)
{
  DubSiren* self = (DubSiren*)instance;
  memset(self->delay_buffer, 0, self->delay_size * sizeof(float));
  self->delay_pos = 0;
  self->lfo_phase = 0.0f;
  self->osc_phase = 0.0f;
  self->envelope = 0.0f;
  self->midi_held = 0;
  self->trigger_held = 0;
  self->enabled_state = 0;
  self->held = 0;
  self->rate_smooth = control(self->rate, 0.45f, 0.05f, 8.0f);
  self->range_smooth = control(self->range, 2.0f, 0.0f, 4.0f);
  self->feedback_smooth = control(self->feedback, 0.48f, 0.0f, 0.92f);
  self->wet_smooth = control(self->wet, 0.35f, 0.0f, 1.0f);
  self->level_smooth = control(self->level, 0.8f, 0.0f, 1.0f);
  self->delay_samples = control(self->delay, 0.32f, 0.03f, MAX_DELAY_SECONDS)
                       * (float)self->sample_rate;
}

static void
note_event(DubSiren* self, const LV2_Atom_Event* event)
{
  if (event->body.type != self->midi_event || event->body.size < 3) {
    return;
  }
  const uint8_t* msg = (const uint8_t*)(event + 1);
  const uint8_t command = msg[0] & 0xF0;
  if (command == LV2_MIDI_MSG_NOTE_ON && msg[2] != 0) {
    self->note = msg[1];
    self->note_hz = 440.0f * exp2f(((float)msg[1] - 69.0f) / 12.0f);
    self->velocity = (float)msg[2] / 127.0f;
    self->envelope = 0.0f;
    self->midi_held = 1;
  } else if ((command == LV2_MIDI_MSG_NOTE_OFF ||
              (command == LV2_MIDI_MSG_NOTE_ON && msg[2] == 0)) &&
             msg[1] == self->note) {
    self->midi_held = 0;
    if (self->enabled_state || self->trigger_held) {
      const float note = roundf(control(self->trigger_note, 69.0f, 0.0f, 127.0f));
      self->note_hz = 440.0f * exp2f((note - 69.0f) / 12.0f);
      self->velocity = 1.0f;
    }
  }
  self->held = self->enabled_state || self->midi_held || self->trigger_held;
}

static void
run(LV2_Handle instance, uint32_t n_samples)
{
  DubSiren* self = (DubSiren*)instance;
  if (!self->audio) {
    return;
  }

  const float rate = control(self->rate, 0.45f, 0.05f, 8.0f);
  const float range = control(self->range, 2.0f, 0.0f, 4.0f);
  const int waveform = (int)control(self->waveform, 0.0f, 0.0f, 2.0f);
  const float attack = control(self->attack, 0.005f, 0.001f, 2.0f);
  const float release = control(self->release, 0.18f, 0.005f, 5.0f);
  const float delay_seconds = control(self->delay, 0.32f, 0.03f, MAX_DELAY_SECONDS);
  const float delay_samples = delay_seconds * (float)self->sample_rate;
  const float feedback = control(self->feedback, 0.48f, 0.0f, 0.92f);
  const float wet = control(self->wet, 0.35f, 0.0f, 1.0f);
  const float level = control(self->level, 0.8f, 0.0f, 1.0f);
  const bool enabled = control(self->enabled, 0.0f, 0.0f, 1.0f) >= 0.5f;
  const bool trigger = control(self->trigger, 0.0f, 0.0f, 1.0f) >= 0.5f;
  if (!self->midi_held && (enabled || trigger)) {
    const float note = roundf(control(self->trigger_note, 69.0f, 0.0f, 127.0f));
    self->note_hz = 440.0f * exp2f((note - 69.0f) / 12.0f);
    if ((enabled && !self->enabled_state) || (trigger && !self->trigger_held)) {
      self->velocity = 1.0f;
    }
  }
  self->enabled_state = enabled;
  self->trigger_held = trigger;
  self->held = enabled || trigger || self->midi_held;
  uint32_t cursor = 0;

  if (self->midi && self->midi->atom.size >= sizeof(LV2_Atom_Sequence_Body)) {
    LV2_ATOM_SEQUENCE_FOREACH(self->midi, event) {
      if (event->time.frames < 0 || (uint64_t)event->time.frames > n_samples) {
        continue;
      }
      uint32_t frame = (uint32_t)event->time.frames;
      if (frame < cursor) {
        frame = cursor;
      }
      render(self, cursor, frame, rate, range, waveform, attack, release,
             delay_samples, feedback, wet, level);
      cursor = frame;
      note_event(self, event);
    }
  }
  render(self, cursor, n_samples, rate, range, waveform, attack, release,
         delay_samples, feedback, wet, level);
}

static void
cleanup(LV2_Handle instance)
{
  DubSiren* self = (DubSiren*)instance;
  free(self->delay_buffer);
  free(self);
}

static const LV2_Descriptor descriptor = {
  PLUGIN_URI, instantiate, connect_port, activate, run, NULL, cleanup, NULL
};

LV2_SYMBOL_EXPORT
const LV2_Descriptor*
lv2_descriptor(uint32_t index)
{
  return index == 0 ? &descriptor : NULL;
}
