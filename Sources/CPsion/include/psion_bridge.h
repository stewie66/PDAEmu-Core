// C interface to the emulator core, for Swift.
// Copyright (c) 2026 Stewart Dunn.
#pragma once
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum { PSION_FRAMES_PER_SECOND = 64 };

typedef enum {
  PSION_SERIES_7,
  PSION_NETBOOK,
  PSION_SERIES_5MX,
  PSION_SERIES_3MX,
  PSION_REVO,
  PSION_SIENA
} PsionMachineModel;

typedef struct PsionMachineRef PsionMachineRef;

/// Finds which machine a ROM is for. Returns false if it isn't for any of them.
bool psion_identify_rom(const uint8_t *_Nonnull rom, size_t size,
                        PsionMachineModel *_Nonnull model);

/// Creates a machine and starts it from `rom`, which is copied. A netBook's is the OS.IMG file that
/// a real one starts from. Returns NULL if memory runs out, or if the file isn't one.
PsionMachineRef *_Nullable psion_create(PsionMachineModel model, const uint8_t *_Nonnull rom,
                                        size_t size);
/// As `psion_create`, but soft-resets with RAM copied from an earlier machine, so EPOC keeps its
/// files. `ram` is psion_ram_size() bytes.
PsionMachineRef *_Nullable psion_create_from_ram(PsionMachineModel model,
                                                 const uint8_t *_Nonnull rom, size_t size,
                                                 const uint8_t *_Nonnull ram);
void psion_destroy(PsionMachineRef *_Nonnull machine);

size_t psion_ram_size(PsionMachineModel model);

/// Runs 1/64 of a second of Psion time.
void psion_run_frame(PsionMachineRef *_Nonnull machine);

/// Runs one of the `parts` of a frame.
void psion_run_part_frame(PsionMachineRef *_Nonnull machine, int32_t parts);

/// Runs until EPOC is idle with no input waiting, which is when keys are safe to send. Gives up and
/// returns false after 1/64 of a second of Psion time.
bool psion_run_until_idle(PsionMachineRef *_Nonnull machine);

/// How many memory faults there have been. EPOC has them all the time once it has crashed.
uint32_t psion_fault_count(const PsionMachineRef *_Nonnull machine);

/// The size of the screen in pixels.
int32_t psion_screen_width(const PsionMachineRef *_Nonnull machine);
int32_t psion_screen_height(const PsionMachineRef *_Nonnull machine);

/// Copies the screen as 32-bit pixels: red, green, blue and an unused byte.
/// Returns false, leaving `pixels` alone, when nothing changed since the last copy.
bool psion_copy_screen(PsionMachineRef *_Nonnull machine, uint8_t *_Nonnull pixels);

/// `key` is an EPOC scan code. A Series 3mx's Psion key has the code for Fn. A
/// Siena has both keys, and its Psion key has the code for the left Alt key.
void psion_set_key(PsionMachineRef *_Nonnull machine, int32_t key, bool down);

/// Coordinates are screen pixels. The icon strips are outside the screen. A Series 3mx or
/// Siena has no pen.
void psion_set_pen(PsionMachineRef *_Nonnull machine, int32_t x, int32_t y, bool down);

/// Unplugs the serial cable or plugs it in. A Series 7 or netBook doesn't notice.
void psion_plug_in_cable(PsionMachineRef *_Nonnull machine, bool isIn);

/// Sends bytes to EPOC along the serial cable that its Remote Link uses.
void psion_write_serial(PsionMachineRef *_Nonnull machine, const uint8_t *_Nonnull bytes, size_t count);

/// Takes up to `capacity` bytes that EPOC has sent along the cable, and returns how many.
size_t psion_read_serial(PsionMachineRef *_Nonnull machine, uint8_t *_Nonnull bytes, size_t capacity);

/// Whether bytes sent along the cable are waiting because EPOC isn't ready for them. Only a Series 3mx or Siena
/// says so. The others lose what they can't take.
bool psion_serial_is_waiting(const PsionMachineRef *_Nonnull machine);

/// Whether EPOC is recording, and so needs samples.
bool psion_is_recording(const PsionMachineRef *_Nonnull machine);

/// Whether EPOC is playing a sound.
bool psion_is_playing(const PsionMachineRef *_Nonnull machine);

/// Sends 8 kHz mono samples to the Psion's microphone. It holds about a second.
void psion_write_sound(PsionMachineRef *_Nonnull machine, const int16_t *_Nonnull samples, size_t count);

/// Takes up to `capacity` 8 kHz mono samples from the Psion's speaker, and returns how many.
size_t psion_read_sound(PsionMachineRef *_Nonnull machine, int16_t *_Nonnull samples, size_t capacity);

/// Adds a click to each key press and pen tap, which EPOC doesn't make itself, unless
/// they're off in its Control panel.
void psion_set_clicks(PsionMachineRef *_Nonnull machine, bool on);

/// How long the machine has run, in seconds of Psion time.
double psion_running_time(const PsionMachineRef *_Nonnull machine);

/// Moves the Psion's clock on the next time EPOC switches off, the only time it expects a jump. It
/// switches off when told to, or left alone for a few minutes, and wakes at once.
void psion_skip_time_when_off(PsionMachineRef *_Nonnull machine, uint32_t seconds);

/// How many bytes psion_save_state() needs now. Running the machine can change it.
size_t psion_state_size(PsionMachineRef *_Nonnull machine);

/// Saves everything the machine is doing, with its memory card, for psion_create_from_state().
void psion_save_state(PsionMachineRef *_Nonnull machine, uint8_t *_Nonnull state);

/// Creates a machine that carries on from where another with the same ROM was saved. Returns null
/// if the core has changed since in a way that means it can't.
PsionMachineRef *_Nullable psion_create_from_state(PsionMachineModel model,
                                                   const uint8_t *_Nonnull rom, size_t size,
                                                   const uint8_t *_Nonnull state, size_t stateSize);

/// Copies psion_ram_size() bytes.
void psion_copy_ram(const PsionMachineRef *_Nonnull machine, uint8_t *_Nonnull ram);

/// Puts in a CompactFlash card, copying its image, or changes the image of the one already in. For a
/// Series 3mx or Siena it's a RAM pack, in the slot for disk A.
bool psion_set_card(PsionMachineRef *_Nonnull machine, const uint8_t *_Nonnull image, size_t size);

/// The card's current image, or NULL without a card. Valid until the machine next runs or changes.
const uint8_t *_Nullable psion_card(const PsionMachineRef *_Nonnull machine, size_t *_Nonnull size);

/// Changes whenever EPOC uses the card, or only when it writes to one on a Series 3mx or Siena.
uint32_t psion_card_activity(const PsionMachineRef *_Nonnull machine);

/// Whether EPOC is part-way through reading or writing.
bool psion_card_is_busy(const PsionMachineRef *_Nonnull machine);

/// Puts a network card in a netBook, just before the memory card, which then has the other slot.
/// EPOC looks in both when the memory card goes in.
void psion_insert_network_card(PsionMachineRef *_Nonnull machine);

/// The size of the largest frame, and so of the buffer that `psion_read_network` needs.
#define PSION_LARGEST_FRAME 1514

/// Takes the next Ethernet frame EPOC sent. Returns its size, or 0 if there isn't one.
size_t psion_read_network(PsionMachineRef *_Nonnull machine, uint8_t *_Nonnull frame);

/// Sends EPOC an Ethernet frame. As on a real network, it's lost if there are too many.
void psion_write_network(PsionMachineRef *_Nonnull machine, const uint8_t *_Nonnull frame,
                         size_t count);

#ifdef __cplusplus
}
#endif
