#include "audio_synth.hpp"

#include <algorithm>
#include <cmath>

namespace swampu
{
namespace
{

constexpr float kTwoPi = 6.28318530717958647692f;

float clampValue(float v, float lo, float hi)
{
   if (!std::isfinite(v)) return lo;
   return v < lo ? lo : (v > hi ? hi : v);
}

float smooth01(float e0, float e1, float x)
{
   float t = clampValue((x - e0) / (e1 - e0), 0.0f, 1.0f);
   return t * t * (3.0f - 2.0f * t);
}

float onePoleCoeff(float cutoff, float sr)
{
   float fc = std::max(20.0f, std::min(cutoff, sr * 0.45f));
   return 1.0f - std::exp(-kTwoPi * fc / sr);
}

void wrapPhase(float &phase)
{
   if (phase >= kTwoPi) phase -= kTwoPi;
   if (phase < 0.0f) phase += kTwoPi;
}

} // namespace

void AudioSynth::reset()
{
   rng_ = 0x7f4a7c15u;
   sr_ = static_cast<float>(kSampleRate);

   rpm_ = 900.0f;
   throttle_ = 0.0f;
   slip_ = 0.0f;
   mud_ = 0.0f;
   water_ = 0.0f;
   speed_ = 0.0f;
   tension_ = 0.0f;
   master_ = 0.85f;
   fade_ = 0.0f;

   enginePhase_ = 0.0f;
   engineLpL_ = 0.0f;
   engineLpR_ = 0.0f;
   sputterLp_ = 0.0f;

   windLpL_ = 0.0f;
   windLpR_ = 0.0f;
   leafLpL_ = 0.0f;
   leafLpR_ = 0.0f;
   windTime_ = 0.0f;

   cicadaPhaseL_ = 0.0f;
   cicadaPhaseR_ = 0.0f;
   cricketPhaseL_ = 0.0f;
   cricketPhaseR_ = 0.0f;

   frogTimer_ = 2.2f;
   frogElapsed_ = 0.0f;
   frogDuration_ = 0.0f;
   frogRate_ = 16.0f;
   frogFreq_ = 120.0f;
   frogPhase_ = 0.0f;
   frogPan_ = 0.0f;
   frogActive_ = false;

   mudLpL_ = 0.0f;
   mudLpR_ = 0.0f;
   mudHpL_ = 0.0f;
   mudHpR_ = 0.0f;
   mudPrevL_ = 0.0f;
   mudPrevR_ = 0.0f;
   bubbleTimer_ = 0.0f;
   bubblePhase_ = 0.0f;
   bubbleFreq_ = 240.0f;
   bubbleEnv_ = 0.0f;
   bubblePan_ = 0.0f;

   clickToneEnv_ = 0.0f;
   clickNoiseEnv_ = 0.0f;
   clickPhase_ = 0.0f;
   clickFreq_ = 260.0f;
   clickNoiseLp_ = 0.0f;

   ratchetTimer_ = 0.0f;
   ratchetEnv_ = 0.0f;
   ratchetPhase_ = 0.0f;
   ratchetNoiseLp_ = 0.0f;
   winchMotorPhase_ = 0.0f;
   winchCreakPhase_ = 0.0f;
}

float AudioSynth::randNoise()
{
   uint32_t x = rng_;
   x ^= x << 13;
   x ^= x >> 17;
   x ^= x << 5;
   rng_ = x;
   return static_cast<float>(x & 0x00ffffffu) * (2.0f / 16777216.0f) - 1.0f;
}

float AudioSynth::rand01()
{
   uint32_t x = rng_;
   x ^= x << 13;
   x ^= x >> 17;
   x ^= x << 5;
   rng_ = x;
   return static_cast<float>(x & 0x00ffffffu) / 16777216.0f;
}

void AudioSynth::renderStep(const AudioParams &params, const AudioEvents &events,
                            int16_t *out, int frames)
{
   if (!out || frames <= 0) return;

   const float dt = static_cast<float>(frames) / sr_;
   const float invSr = 1.0f / sr_;

   // Parametry docelowe z zabezpieczeniem przed NaN/Inf.
   const float targetRpm = clampValue(params.rpm, 600.0f, 4500.0f);
   const float targetThrottle = clampValue(params.throttle, -1.0f, 1.0f);
   const float targetSlip = clampValue(params.slip, 0.0f, 2.5f);
   const float targetMud = clampValue(params.mud, 0.0f, 1.0f);
   const float targetWater = clampValue(params.water, 0.0f, 1.5f);
   const float targetSpeed = clampValue(params.speed, -40.0f, 40.0f);
   const float targetTension = clampValue(params.winchTension, 0.0f, 12000.0f);
   const float targetMaster = clampValue(params.masterVolume, 0.0f, 1.5f);

   const float kParam = 1.0f - std::exp(-1.0f / (0.085f * sr_));
   const float kFade = 1.0f - std::exp(-1.0f / (0.070f * sr_));
   const float kSlow = 1.0f - std::exp(-1.0f / (0.40f * sr_));

   // Klik przelacznika mechanicznego (zdarzenia z klawiszy lub dotyku).
   auto triggerClick = [&](float freq) {
      clickFreq_ = freq;
      clickPhase_ = 0.0f;
      clickToneEnv_ = 1.0f;
      clickNoiseEnv_ = 1.0f;
   };
   if (events.toggleFourWD) triggerClick(245.0f);
   if (events.toggleDiffLock) triggerClick(175.0f);
   if (events.toggleLowRange) triggerClick(310.0f);

   // Wyciagarka: zaplanuj kolejne uderzenie grzechotki w tym bloku.
   const bool winchMoving = params.winchAttached && (params.winchReel || params.winchLoose);
   const bool winchLoaded = params.winchAttached && params.winchTension > 350.0f;
   if (winchMoving || winchLoaded) {
      ratchetTimer_ -= dt;
      if (ratchetTimer_ <= 0.0f) {
         const float rate = params.winchReel ? 26.0f : (params.winchLoose ? 17.0f : 7.0f);
         ratchetTimer_ = 1.0f / rate;
         ratchetEnv_ = winchMoving ? 0.85f : 0.45f;
         ratchetEnv_ += clampValue(params.winchTension / 11000.0f, 0.0f, 1.0f) * 0.15f;
         ratchetPhase_ = 0.0f;
      }
   } else {
      ratchetTimer_ = 0.0f;
   }

   // Zaba: aktywuj nowe rechotanie, gdy poprzednie sie skonczylo.
   if (!frogActive_) {
      frogTimer_ -= dt;
      if (frogTimer_ <= 0.0f) {
         frogActive_ = true;
         frogElapsed_ = 0.0f;
         frogDuration_ = 0.42f + rand01() * 0.42f;
         frogRate_ = 13.0f + rand01() * 8.0f;
         frogFreq_ = 96.0f + rand01() * 54.0f;
         frogPhase_ = 0.0f;
         frogPan_ = rand01() * 1.6f - 0.8f;
      }
   }

   // Bloto: nowe babelki/chlupniecia.
   const float speedAbsTarget = std::fabs(targetSpeed);
   const float mudActivityTarget = std::min(1.0f, (speedAbsTarget * 0.038f + targetSlip * 0.52f +
                                                   targetWater * speedAbsTarget * 0.055f) *
                                                     (0.42f + 0.58f * targetMud));
   if (mudActivityTarget > 0.06f) {
      bubbleTimer_ -= dt * (0.45f + mudActivityTarget * 1.6f + speedAbsTarget * 0.06f);
      if (bubbleTimer_ <= 0.0f) {
         bubbleFreq_ = 145.0f + rand01() * 330.0f;
         bubbleEnv_ = 0.35f + rand01() * 0.65f;
         bubblePan_ = rand01() * 1.5f - 0.75f;
         bubblePhase_ = 0.0f;
         bubbleTimer_ = 0.055f + rand01() * 0.14f;
      }
   }

   // Wspolczynniki filtrow (aktualizowane raz na blok 1/60 s).
   const float engineCutoff = std::max(260.0f, std::min(420.0f + (targetRpm - 600.0f) * 0.58f +
                                                                     std::fabs(targetThrottle) * 1150.0f,
                                                          2600.0f));
   const float aEngineL = onePoleCoeff(engineCutoff, sr_);
   const float aEngineR = onePoleCoeff(engineCutoff * 0.92f, sr_);
   const float aSputter = onePoleCoeff(150.0f, sr_);
   const float windCutoff = 430.0f + speedAbsTarget * 42.0f;
   const float aWind = onePoleCoeff(windCutoff, sr_);
   const float aLeaf = onePoleCoeff(2300.0f, sr_);
   const float aMud = onePoleCoeff(760.0f + speedAbsTarget * 18.0f, sr_);
   const float aClickNoise = onePoleCoeff(2400.0f, sr_);
   const float aRatchet = onePoleCoeff(1900.0f, sr_);

   const float decClickTone = std::exp(-1.0f / (0.034f * sr_));
   const float decClickNoise = std::exp(-1.0f / (0.008f * sr_));
   const float decRatchet = std::exp(-1.0f / (0.020f * sr_));
   const float decBubble = std::exp(-1.0f / (0.045f * sr_));

   // Glowne parametry wygladzane per probka (bez trzaskow).
   for (int i = 0; i < frames; ++i) {
      rpm_ += (targetRpm - rpm_) * kParam;
      throttle_ += (targetThrottle - throttle_) * kParam;
      slip_ += (targetSlip - slip_) * kParam;
      mud_ += (targetMud - mud_) * kParam;
      water_ += (targetWater - water_) * kParam;
      speed_ += (targetSpeed - speed_) * kParam;
      tension_ += (targetTension - tension_) * kSlow;
      master_ += (targetMaster - master_) * kParam;
      fade_ += (1.0f - fade_) * kFade;
      windTime_ += invSr;

      const float load = std::fabs(throttle_);
      const float rpmNorm = clampValue((rpm_ - 600.0f) / 3000.0f, 0.0f, 1.0f);
      const float speedNow = std::fabs(speed_);

      // ---------------- Silnik: wieloharmoniczny + lekki przester ----------------
      const float firing = rpm_ * (2.0f / 60.0f);
      enginePhase_ += kTwoPi * firing * invSr;
      wrapPhase(enginePhase_);

      float harmonics = 0.0f;
      for (int k = 1; k <= 8; ++k) {
         const float fk = static_cast<float>(k);
         float weight = 1.0f / fk;
         if (k == 2) weight *= 1.12f;
         if (k == 4) weight *= 0.85f;
         harmonics += std::sin(enginePhase_ * fk + 0.37f * fk) * weight;
      }
      harmonics /= 2.05f;

      const float drive = 1.05f + load * 3.15f + std::min(slip_, 1.5f) * 0.85f;
      const float engineRaw = std::tanh(harmonics * 0.72f * drive);

      engineLpL_ += aEngineL * (engineRaw - engineLpL_);
      engineLpR_ += aEngineR * (engineRaw - engineLpR_);

      const float engineSputterNoise = randNoise();
      sputterLp_ += aSputter * (engineSputterNoise - sputterLp_);
      const float sputter = sputterLp_ * (0.045f * load + 0.075f * std::min(slip_, 1.5f));

      const float engineAmp = 0.125f + load * 0.205f + rpmNorm * 0.055f;
      const float engineMod = 0.97f + 0.03f * std::sin(windTime_ * kTwoPi * firing * 0.5f);
      const float engineL = (engineLpL_ + sputter) * engineAmp * engineMod;
      const float engineR = (engineLpR_ + sputter) * engineAmp * engineMod;

      // ---------------- Wiatr / las: przefiltrowany szum stereo ----------------
      const float windNoiseL = randNoise();
      const float windNoiseR = randNoise();
      windLpL_ += aWind * (windNoiseL - windLpL_);
      windLpR_ += aWind * (windNoiseR - windLpR_);
      leafLpL_ += aLeaf * (windNoiseL - leafLpL_);
      leafLpR_ += aLeaf * (windNoiseR - leafLpR_);
      const float leafL = windNoiseL - leafLpL_;
      const float leafR = windNoiseR - leafLpR_;

      const float gust = 0.74f + 0.26f * std::sin(windTime_ * 0.61f + std::sin(windTime_ * 0.23f) * 1.7f);
      const float windAmp = (0.032f + 0.095f * std::min(speedNow / 13.0f, 1.0f)) * gust;
      const float windL = (windLpL_ * 0.82f + leafL * 0.18f) * windAmp;
      const float windR = (windLpR_ * 0.82f + leafR * 0.18f) * windAmp;

      // ---------------- Cykady i swierszcze ----------------
      cicadaPhaseL_ += kTwoPi * 4180.0f * invSr;
      wrapPhase(cicadaPhaseL_);
      cicadaPhaseR_ += kTwoPi * 4320.0f * invSr;
      wrapPhase(cicadaPhaseR_);

      const float cicadaSlow = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(windTime_ * 0.93f + 0.7f));
      const float cicadaTrem = 0.55f + 0.45f * std::sin(windTime_ * kTwoPi * 45.0f);
      const float cicadaGain = 0.0135f * cicadaSlow * cicadaTrem;
      const float cicadaL = std::sin(cicadaPhaseL_) * cicadaGain;
      const float cicadaR = std::sin(cicadaPhaseR_) * cicadaGain;

      cricketPhaseL_ += kTwoPi * 4720.0f * invSr;
      wrapPhase(cricketPhaseL_);
      cricketPhaseR_ += kTwoPi * 4910.0f * invSr;
      wrapPhase(cricketPhaseR_);
      const float chirpBaseL = std::max(0.0f, std::sin(windTime_ * kTwoPi * 6.8f));
      const float chirpBaseR = std::max(0.0f, std::sin(windTime_ * kTwoPi * 6.8f + 0.35f));
      const float chirpL = chirpBaseL * chirpBaseL * chirpBaseL;
      const float chirpR = chirpBaseR * chirpBaseR * chirpBaseR;
      const float pulseMod = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(windTime_ * kTwoPi * 34.0f));
      const float cricketGain = 0.017f * pulseMod;
      const float cricketL = std::sin(cricketPhaseL_) * chirpL * cricketGain;
      const float cricketR = std::sin(cricketPhaseR_) * chirpR * cricketGain;

      // ---------------- Zaby ----------------
      float frogL = 0.0f;
      float frogR = 0.0f;
      if (frogActive_) {
         const float t = frogElapsed_ + static_cast<float>(i) * invSr;
         const float tn = t / frogDuration_;
         if (tn >= 1.0f) {
            frogActive_ = false;
            frogTimer_ = 2.8f + rand01() * 2.8f;
            frogElapsed_ = 0.0f;
         } else {
            const float env = smooth01(0.0f, 0.12f, tn) * (1.0f - smooth01(0.66f, 1.0f, tn));
            const float pulseSin = std::sin(kTwoPi * frogRate_ * t);
            const float pulse = pulseSin > 0.0f ? pulseSin * pulseSin : 0.0f;
            frogPhase_ += kTwoPi * frogFreq_ * (1.0f + 0.035f * std::sin(kTwoPi * frogRate_ * t)) * invSr;
            wrapPhase(frogPhase_);
            const float call = (std::sin(frogPhase_) + 0.32f * std::sin(frogPhase_ * 2.0f + 0.5f)) *
                               env * (0.15f + 0.85f * pulse) * 0.15f;
            frogL = call * (0.5f - 0.5f * frogPan_);
            frogR = call * (0.5f + 0.5f * frogPan_);
         }
      }

      // ---------------- Bloto: chlupot + babelki ----------------
      const float mudActivity = clampValue((speedNow * 0.038f + slip_ * 0.52f + water_ * speedNow * 0.055f) *
                                               (0.42f + 0.58f * mud_),
                                           0.0f, 1.0f);
      const float mudNoiseL = randNoise();
      const float mudNoiseR = randNoise();
      mudLpL_ += aMud * (mudNoiseL - mudLpL_);
      mudLpR_ += aMud * (mudNoiseR - mudLpR_);
      mudHpL_ = mudNoiseL - mudLpL_;
      mudHpR_ = mudNoiseR - mudLpR_;
      mudPrevL_ = mudLpL_ * 0.72f + mudHpL_ * 0.28f;
      mudPrevR_ = mudLpR_ * 0.72f + mudHpR_ * 0.28f;

      const float splashMod = 0.68f + 0.32f * std::sin(windTime_ * kTwoPi * (8.5f + speedNow * 0.55f));
      const float mudAmp = mudActivity * 0.145f * splashMod;
      const float mudL = mudPrevL_ * mudAmp;
      const float mudR = mudPrevR_ * mudAmp;

      float bubbleL = 0.0f;
      float bubbleR = 0.0f;
      if (bubbleEnv_ > 0.0005f) {
         bubblePhase_ += kTwoPi * bubbleFreq_ * invSr;
         wrapPhase(bubblePhase_);
         const float b = std::sin(bubblePhase_) * bubbleEnv_ * mudActivity * 0.15f;
         bubbleL = b * (0.5f - 0.5f * bubblePan_);
         bubbleR = b * (0.5f + 0.5f * bubblePan_);
         bubbleEnv_ *= decBubble;
      }

      // ---------------- Klik mechaniczny ----------------
      float click = 0.0f;
      if (clickToneEnv_ > 0.0004f || clickNoiseEnv_ > 0.0004f) {
         clickPhase_ += kTwoPi * clickFreq_ * invSr;
         wrapPhase(clickPhase_);
         const float cn = randNoise();
         clickNoiseLp_ += aClickNoise * (cn - clickNoiseLp_);
         const float rawClick = std::sin(clickPhase_) * clickToneEnv_ * 0.55f +
                                (cn - clickNoiseLp_) * clickNoiseEnv_ * 0.75f;
         click = rawClick * 0.22f;
         clickToneEnv_ *= decClickTone;
         clickNoiseEnv_ *= decClickNoise;
      }

      // ---------------- Wyciagarka: grzechot, silnik, skrzypienie ----------------
      float winchL = 0.0f;
      float winchR = 0.0f;
      if (ratchetEnv_ > 0.0008f) {
         ratchetPhase_ += kTwoPi * (params.winchReel ? 1180.0f : 900.0f) * invSr;
         wrapPhase(ratchetPhase_);
         const float rn = randNoise();
         ratchetNoiseLp_ += aRatchet * (rn - ratchetNoiseLp_);
         const float metal = std::sin(ratchetPhase_) * 0.48f + (rn - ratchetNoiseLp_) * 0.42f;
         const float tick = metal * ratchetEnv_ * 0.24f;
         winchL += tick;
         winchR += tick;
         ratchetEnv_ *= decRatchet;
      }

      const bool moving = params.winchAttached && (params.winchReel || params.winchLoose);
      const bool loaded = params.winchAttached && tension_ > 350.0f;
      if (moving || loaded) {
         const float tensionNorm = clampValue(tension_ / 9000.0f, 0.0f, 1.0f);
         float motor = 0.0f;
         if (moving) {
            const float motorFreq = params.winchReel ? 94.0f : 72.0f;
            winchMotorPhase_ += kTwoPi * motorFreq * invSr;
            wrapPhase(winchMotorPhase_);
            motor = (std::sin(winchMotorPhase_) * 0.65f + std::sin(winchMotorPhase_ * 2.0f) * 0.22f) *
                    (0.045f + tensionNorm * 0.025f);
         }
         float creak = 0.0f;
         if (loaded) {
            winchCreakPhase_ += kTwoPi * (185.0f + 65.0f * tensionNorm) * invSr;
            wrapPhase(winchCreakPhase_);
            const float creakGate = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(windTime_ * kTwoPi * 7.3f));
            creak = (std::sin(winchCreakPhase_) + 0.35f * std::sin(winchCreakPhase_ * 2.7f)) *
                    creakGate * tensionNorm * 0.055f;
         }
         winchL += motor + creak;
         winchR += motor + creak;
      }

      // ---------------- Miks i miekki limiter ----------------
      const float dryL = engineL + windL + cicadaL + cricketL + frogL + mudL + bubbleL + click + winchL;
      const float dryR = engineR + windR + cicadaR + cricketR + frogR + mudR + bubbleR + click + winchR;
      const float gain = master_ * fade_ * 1.05f;
      const float outL = std::tanh(dryL * gain) * 0.92f;
      const float outR = std::tanh(dryR * gain) * 0.92f;

      int sampleL = static_cast<int>(std::lrintf(clampValue(outL, -1.0f, 1.0f) * 32767.0f));
      int sampleR = static_cast<int>(std::lrintf(clampValue(outR, -1.0f, 1.0f) * 32767.0f));
      if (sampleL < -32767) sampleL = -32767;
      if (sampleL > 32767) sampleL = 32767;
      if (sampleR < -32767) sampleR = -32767;
      if (sampleR > 32767) sampleR = 32767;
      out[i * 2] = static_cast<int16_t>(sampleL);
      out[i * 2 + 1] = static_cast<int16_t>(sampleR);
   }

   if (frogActive_) frogElapsed_ += dt;
}

} // namespace swampu
