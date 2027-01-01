// On-device music/speech/other classifier.
// Taps the mic PCM feed, computes a log-mel spectrogram matching the PC training
// pipeline, runs a tiny int8 TFLite-Micro model, and fires a dance when it hears
// sustained music.
#pragma once
#include <cstddef>
#include <cstdint>

namespace song {

// Create the TFLite-Micro interpreter and start the detector task (core 1).
// Safe to call once at boot after PSRAM is up.
void Start();

// Push raw mic samples (int16 mono @16kHz) into the detector ring buffer.
// Called from the audio input task; must be cheap and non-blocking.
void Feed(const int16_t* samples, size_t count);

// Validates the feature extractor + model against embedded test vectors. Called by Start().
bool RunSelfTest();

// Pause/resume the (CPU + PSRAM heavy) detector. Call with false while a voice
// conversation is active so it never contends with the audio pipeline; true when idle.
void SetActive(bool active);

// Call from the main task's update loop: if the detector asked for a dance, start it
// (runs on the main task so modifier mutation is single-threaded).
void PollDanceTrigger();

}  // namespace song
