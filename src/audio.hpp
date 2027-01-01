#pragma once
// ============================================================================
//  SwampU — wyjscie audio Wii U: SDL2_audio (silnik Wii U / sndcore2) +
//  bufor kolejki PCM S16 48 kHz stereo. Blad inicjalizacji nie zatrzymuje gry.
// ============================================================================
#include <cstdint>
#include <string>

#include "audio_synth.hpp"

namespace swampu
{

class AudioEngine
{
public:
   AudioEngine() = default;
   ~AudioEngine();

   AudioEngine(const AudioEngine &) = delete;
   AudioEngine &operator=(const AudioEngine &) = delete;

   bool init();
   void shutdown();
   bool active() const { return initialized_; }

   void update(const AudioParams &params, const AudioEvents &events, float dt);
   void setMuted(bool muted);
   bool muted() const { return muted_; }
   const std::string &lastError() const { return error_; }

private:
   uint32_t device_ = 0;
   AudioSynth synth_{};
   AudioEvents pendingEvents_{};
   float accumulator_ = 0.0f;
   bool initialized_ = false;
   bool muted_ = false;
   std::string error_{};
};

} // namespace swampu
