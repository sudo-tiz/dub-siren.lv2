// SPDX-License-Identifier: GPL-3.0-only
#include <assert.h>
#include <math.h>
#include <stdint.h>
#include <string.h>

#include "../src/dub_siren.c"

typedef struct {
  LV2_Atom_Sequence sequence;
  LV2_Atom_Event event;
  uint8_t message[8];
} MidiBuffer;

static LV2_URID
map_uri(void* handle, const char* uri)
{
  (void)handle;
  uint32_t hash = 2166136261u;
  for (const unsigned char* c = (const unsigned char*)uri; *c; ++c) {
    hash = (hash ^ *c) * 16777619u;
  }
  return hash ? hash : 1;
}

static float
render_note(const LV2_Descriptor* descriptor, LV2_Handle instance,
            LV2_Atom_Sequence* sequence, float* output, uint32_t count)
{
  descriptor->connect_port(instance, PORT_MIDI, sequence);
  descriptor->run(instance, count);
  float peak = 0.0f;
  for (uint32_t i = 0; i < count; ++i) {
    assert(isfinite(output[i]));
    peak = fmaxf(peak, fabsf(output[i]));
  }
  return peak;
}

int
main(void)
{
  LV2_URID_Map map = {NULL, map_uri};
  LV2_Feature map_feature = {LV2_URID__map, &map};
  const LV2_Feature* features[] = {&map_feature, NULL};
  const LV2_Descriptor* descriptor = lv2_descriptor(0);
  LV2_Handle instance = descriptor->instantiate(descriptor, 48000.0, NULL, features);
  assert(instance);

  float output[512];
  float rate = 0.45f, range = 2.0f, waveform = 0.0f;
  float attack = 0.005f, release = 0.18f, delay = 0.32f;
  float feedback = 0.48f, wet = 0.35f, level = 0.8f;
  float enabled = 0.0f, trigger = 0.0f;
  descriptor->connect_port(instance, PORT_AUDIO, output);
  descriptor->connect_port(instance, PORT_RATE, &rate);
  descriptor->connect_port(instance, PORT_RANGE, &range);
  descriptor->connect_port(instance, PORT_WAVEFORM, &waveform);
  descriptor->connect_port(instance, PORT_ATTACK, &attack);
  descriptor->connect_port(instance, PORT_RELEASE, &release);
  descriptor->connect_port(instance, PORT_DELAY, &delay);
  descriptor->connect_port(instance, PORT_FEEDBACK, &feedback);
  descriptor->connect_port(instance, PORT_WET, &wet);
  descriptor->connect_port(instance, PORT_LEVEL, &level);
  descriptor->connect_port(instance, PORT_ENABLED, &enabled);
  descriptor->connect_port(instance, PORT_TRIGGER, &trigger);
  descriptor->activate(instance);

  LV2_Atom_Sequence empty = {{sizeof(LV2_Atom_Sequence_Body), 1}, {0, 0}};
  assert(render_note(descriptor, instance, &empty, output, 512) == 0.0f);

  MidiBuffer midi = {0};
  midi.sequence.atom.size = sizeof(LV2_Atom_Sequence_Body) + sizeof(LV2_Atom_Event) + sizeof(midi.message);
  midi.sequence.atom.type = map_uri(NULL, LV2_ATOM__Sequence);
  midi.event.time.frames = 0;
  midi.event.body.type = map_uri(NULL, LV2_MIDI__MidiEvent);
  midi.event.body.size = 3;
  midi.message[0] = LV2_MIDI_MSG_NOTE_ON;
  midi.message[1] = 69;
  midi.message[2] = 127;
  assert(render_note(descriptor, instance, &midi.sequence, output, 512) > 0.1f);

  wet = 0.0f;
  release = 0.005f;
  descriptor->activate(instance);
  enabled = 1.0f;
  for (unsigned block = 0; block < 200; ++block) {
    assert(render_note(descriptor, instance, &empty, output, 512) > 0.1f);
  }
  enabled = 0.0f;
  render_note(descriptor, instance, &empty, output, 512);
  assert(render_note(descriptor, instance, &empty, output, 512) == 0.0f);

  trigger = 1.0f;
  for (unsigned block = 0; block < 200; ++block) {
    assert(render_note(descriptor, instance, &empty, output, 512) > 0.1f);
  }
  enabled = 1.0f;
  trigger = 0.0f;
  assert(render_note(descriptor, instance, &empty, output, 512) > 0.1f);
  enabled = 0.0f;
  render_note(descriptor, instance, &empty, output, 512);
  assert(render_note(descriptor, instance, &empty, output, 512) == 0.0f);

  assert(render_note(descriptor, instance, &midi.sequence, output, 512) > 0.1f);
  midi.message[0] = LV2_MIDI_MSG_NOTE_OFF;
  render_note(descriptor, instance, &midi.sequence, output, 512);
  assert(render_note(descriptor, instance, &empty, output, 512) == 0.0f);

  // Siren controls use their selected pitch; MIDI takes priority until note-off.
  float trigger_note = 57.0f;
  range = 0.0f;
  descriptor->connect_port(instance, PORT_TRIGGER_NOTE, &trigger_note);
  descriptor->activate(instance);
  trigger = 1.0f;
  midi.message[0] = LV2_MIDI_MSG_NOTE_ON;
  midi.event.time.frames = 256;
  render_note(descriptor, instance, &midi.sequence, output, 512);
  DubSiren* siren = (DubSiren*)instance;
  assert(fabsf(siren->note_hz - 440.0f) < 0.01f);
  assert(fabsf(siren->osc_phase - fmodf((220.0f + 440.0f) * 256.0f / 48000.0f, 1.0f)) < 0.001f);

  trigger_note = 45.0f;
  render_note(descriptor, instance, &empty, output, 512);
  assert(fabsf(siren->note_hz - 440.0f) < 0.01f);
  midi.message[0] = LV2_MIDI_MSG_NOTE_OFF;
  render_note(descriptor, instance, &midi.sequence, output, 512);
  assert(fabsf(siren->note_hz - 110.0f) < 0.01f);

  trigger = 0.0f;
  enabled = 1.0f;
  trigger_note = 69.0f;
  render_note(descriptor, instance, &empty, output, 512);
  assert(fabsf(siren->note_hz - 440.0f) < 0.01f);
  trigger_note = 200.0f;
  render_note(descriptor, instance, &empty, output, 512);
  assert(fabsf(siren->note_hz - 440.0f * exp2f(58.0f / 12.0f)) < 0.1f);
  trigger_note = NAN;
  render_note(descriptor, instance, &empty, output, 512);
  assert(fabsf(siren->note_hz - 440.0f) < 0.01f);

  descriptor->cleanup(instance);
  return 0;
}
