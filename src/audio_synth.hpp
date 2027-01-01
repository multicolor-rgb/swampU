#pragma once
// ============================================================================
//  SwampU — proceduralna synteza audio (bez zewnetrznych plikow WAV).
//  48 kHz stereo, stalokrokowe bloki 1/60 s. Modul niezalezny od WUT,
//  dzieki czemu mozna go testowac na hoscie.
// ============================================================================
#include <cstdint>

namespace swampu
{

struct AudioParams
{
   float rpm = 900.0f;
   float throttle = 0.0f;  // -1..1 (znak = kierunek, glosnosc od wartosci bezwzglednej)
   float slip = 0.0f;      // sredni poslizg kol
   float mud = 0.0f;       // kontakt kol z blotem 0..1
   float water = 0.0f;     // glebokosc wody 0..1
   float speed = 0.0f;     // m/s (znakowany)
   bool winchAttached = false;
   float winchTension = 0.0f;
   bool winchReel = false;
   bool winchLoose = false;
   float masterVolume = 0.85f;
};

struct AudioEvents
{
   bool toggleFourWD = false;
   bool toggleDiffLock = false;
   bool toggleLowRange = false;
};

class AudioSynth
{
public:
   static constexpr int kSampleRate = 48000;
   static constexpr int kStepSamples = kSampleRate / 60;

   AudioSynth() = default;
   void reset();

   // Renderuje jeden blok stalego kroku (domyslnie 800 probek = 1/60 s).
   // out ma miejsce na frames * 2 wartosci int16 (L, R przeplatane).
   void renderStep(const AudioParams &params, const AudioEvents &events,
                   int16_t *out, int frames = kStepSamples);

private:
   float randNoise();
   float rand01();

   uint32_t rng_ = 0x7f4a7c15u;
   float sr_ = static_cast<float>(kSampleRate);

   // Wygladzone parametry.
   float rpm_ = 900.0f;
   float throttle_ = 0.0f;
   float slip_ = 0.0f;
   float mud_ = 0.0f;
   float water_ = 0.0f;
   float speed_ = 0.0f;
   float tension_ = 0.0f;
   float master_ = 0.85f;
   float fade_ = 0.0f;

   // Silnik.
   float enginePhase_ = 0.0f;
   float engineLpL_ = 0.0f;
   float engineLpR_ = 0.0f;
   float sputterLp_ = 0.0f;

   // Przyroda: wiatr/las.
   float windLpL_ = 0.0f;
   float windLpR_ = 0.0f;
   float leafLpL_ = 0.0f;
   float leafLpR_ = 0.0f;
   float windTime_ = 0.0f;

   // Cykady / swierszcze.
   float cicadaPhaseL_ = 0.0f;
   float cicadaPhaseR_ = 0.0f;
   float cricketPhaseL_ = 0.0f;
   float cricketPhaseR_ = 0.0f;

   // Zaby.
   float frogTimer_ = 2.2f;
   float frogElapsed_ = 0.0f;
   float frogDuration_ = 0.0f;
   float frogRate_ = 16.0f;
   float frogFreq_ = 120.0f;
   float frogPhase_ = 0.0f;
   float frogPan_ = 0.0f;
   bool frogActive_ = false;

   // Bloto.
   float mudLpL_ = 0.0f;
   float mudLpR_ = 0.0f;
   float mudHpL_ = 0.0f;
   float mudHpR_ = 0.0f;
   float mudPrevL_ = 0.0f;
   float mudPrevR_ = 0.0f;
   float bubbleTimer_ = 0.0f;
   float bubblePhase_ = 0.0f;
   float bubbleFreq_ = 240.0f;
   float bubbleEnv_ = 0.0f;
   float bubblePan_ = 0.0f;

   // Klik mechaniczny przelacznikow.
   float clickToneEnv_ = 0.0f;
   float clickNoiseEnv_ = 0.0f;
   float clickPhase_ = 0.0f;
   float clickFreq_ = 260.0f;
   float clickNoiseLp_ = 0.0f;

   // Wyciagarka.
   float ratchetTimer_ = 0.0f;
   float ratchetEnv_ = 0.0f;
   float ratchetPhase_ = 0.0f;
   float ratchetNoiseLp_ = 0.0f;
   float winchMotorPhase_ = 0.0f;
   float winchCreakPhase_ = 0.0f;
};

} // namespace swampu
