#include "audio.hpp"

#include <algorithm>
#include <cmath>

#define SDL_MAIN_HANDLED
#include <SDL2/SDL.h>

namespace swampu
{

AudioEngine::~AudioEngine()
{
   shutdown();
}

bool AudioEngine::init()
{
   if (initialized_) return true;
   error_.clear();

   SDL_SetMainReady();
   if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) {
      error_ = std::string("SDL_InitSubSystem(AUDIO): ") + SDL_GetError();
      return false;
   }

   SDL_AudioSpec want{};
   SDL_AudioSpec have{};
   want.freq = AudioSynth::kSampleRate;
   want.format = AUDIO_S16SYS;
   want.channels = 2;
   want.samples = 1024;
   want.callback = nullptr;
   want.userdata = nullptr;

   SDL_AudioDeviceID dev = SDL_OpenAudioDevice(nullptr, 0, &want, &have, 0);
   if (dev == 0) {
      error_ = std::string("SDL_OpenAudioDevice: ") + SDL_GetError();
      SDL_QuitSubSystem(SDL_INIT_AUDIO);
      return false;
   }
   if (have.freq != AudioSynth::kSampleRate || have.format != AUDIO_S16SYS ||
       have.channels != 2) {
      error_ = "Urzadzenie audio nie wspiera PCM S16 48 kHz stereo";
      SDL_CloseAudioDevice(dev);
      SDL_QuitSubSystem(SDL_INIT_AUDIO);
      return false;
   }

   device_ = static_cast<uint32_t>(dev);
   synth_.reset();
   pendingEvents_ = AudioEvents{};
   accumulator_ = 0.0f;
   initialized_ = true;
   SDL_PauseAudioDevice(dev, 0);
   return true;
}

void AudioEngine::shutdown()
{
   if (initialized_) {
      if (device_ != 0) {
         SDL_ClearQueuedAudio(static_cast<SDL_AudioDeviceID>(device_));
         SDL_CloseAudioDevice(static_cast<SDL_AudioDeviceID>(device_));
         device_ = 0;
      }
      SDL_QuitSubSystem(SDL_INIT_AUDIO);
      initialized_ = false;
      accumulator_ = 0.0f;
   }
}

void AudioEngine::setMuted(bool muted)
{
   if (muted_ == muted) return;
   muted_ = muted;
   if (!initialized_) return;

   const SDL_AudioDeviceID dev = static_cast<SDL_AudioDeviceID>(device_);
   SDL_ClearQueuedAudio(dev);
   accumulator_ = 0.0f;
   pendingEvents_ = AudioEvents{};
   if (!muted_) {
      // Krotki fade-in po ponownym wlaczeniu dzwieku, bez trzasku.
      synth_.reset();
   }
}

void AudioEngine::update(const AudioParams &params, const AudioEvents &events, float dt)
{
   if (!initialized_) return;
   if (muted_) return;

   pendingEvents_.toggleFourWD = pendingEvents_.toggleFourWD || events.toggleFourWD;
   pendingEvents_.toggleDiffLock = pendingEvents_.toggleDiffLock || events.toggleDiffLock;
   pendingEvents_.toggleLowRange = pendingEvents_.toggleLowRange || events.toggleLowRange;

   if (!std::isfinite(dt) || dt < 0.0f) dt = 0.0f;
   dt = std::min(dt, 0.10f);
   accumulator_ = std::min(accumulator_ + dt, 0.12f);

   const float stepSeconds = 1.0f / 60.0f;
   const uint32_t maxQueuedBytes =
       static_cast<uint32_t>(AudioSynth::kStepSamples * 2 * 2 * 9); // ~150 ms
   const SDL_AudioDeviceID dev = static_cast<SDL_AudioDeviceID>(device_);
   int16_t pcm[AudioSynth::kStepSamples * 2];

   while (accumulator_ >= stepSeconds) {
      if (SDL_GetQueuedAudioSize(dev) > maxQueuedBytes) {
         SDL_ClearQueuedAudio(dev);
      }

      synth_.renderStep(params, pendingEvents_, pcm, AudioSynth::kStepSamples);
      pendingEvents_ = AudioEvents{};
      SDL_QueueAudio(dev, pcm, static_cast<uint32_t>(sizeof(pcm)));
      accumulator_ -= stepSeconds;
   }
}

} // namespace swampu
