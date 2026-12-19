#pragma once
#include "Core.h"
enum Sound { Puff, Bell, Roar, Chime, Crack, Scrape, Gift, Hit, Engine, Crackle, Air, SoundCount };
class Audio {
    ComPtr<IXAudio2> engine;
    IXAudio2MasteringVoice* master{};
    ComPtr<IAudioMeterInformation> meter;
    static constexpr int rate = 24000;
    WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 1, rate, rate * 2, 2, 16, 0};
    struct Channel {
        vector<short> pcm;
        IXAudio2SourceVoice* voice{};
    };
    array<Channel, SoundCount> channels;
    int weather = -1;
    bool running = false;
    void synth(int id, float seconds) {
        auto& ch = channels[id];
        ch.pcm.resize(int(seconds * rate));
        float low = 0, mid = 0, pop = 0, phase = 0, chirp = 0;
        for (int i = 0; i < int(ch.pcm.size()); i++) {
            float t = float(i) / rate, k = t / seconds, n = rnd(-1, 1);
            low += .032f * (n - low);
            mid += .32f * (n - mid);
            pop *= .984f;
            if (rnd() < .00043f)
                pop = rnd(.25f, 1);
            float s = 0;
            auto tone = [&](float offset, float hz, float decay) {
                float p = t - offset;
                if (p > 0)
                    s += (sinf(2 * pi * p * hz) + .35f * sinf(2 * pi * p * hz * 2.013f) +
                          .12f * sinf(2 * pi * p * hz * 3.93f)) *
                         expf(-p * decay) * min(1.f, p * 160);
            };
            switch (id) {
            case Chime:
                tone(0, 659, 4);
                tone(.115f, 830, 4);
                tone(.23f, 988, 3);
                tone(.345f, 1318, 3);
                break;
            case Gift:
                tone(.05f, 784, 5);
                tone(.17f, 1175, 4);
                break;
            case Bell:
                for (int j = 0; j < 7; j++) {
                    tone(j * .24f, j % 2 ? 1840.f : 1568.f, 14);
                    tone(j * .24f + .05f, 2093, 14);
                }
                break;
            case Roar:
                phase += 2 * pi * (88 + 48 * sinf(k * pi) + 6 * sinf(t * 55) + 8 * low) / rate;
                s = (.7f * tanhf(2 * sinf(phase) + sinf(phase * 1.98f)) + .3f * sinf(3 * phase) +
                     .58f * mid) *
                    sinf(k * pi);
                break;
            case Hit:
                s = 2 * low * expf(-k * 5) + sinf(2 * pi * t * (320 - 135 * k)) * expf(-k * 5);
                break;
            case Puff:
                s = (low * 3 + mid * .28f) * expf(-4 * k);
                break;
            case Scrape:
                s = (n - mid) * (.18f + .13f * sinf(t * 97)) * sinf(pi * k);
                break;
            case Crack:
                s = (n + mid) * expf(-k * 12);
                for (int j = 0; j < 6; j++)
                    tone(j * .044f, 1660 + j * 343.f, 24);
                break;
            case Engine:
                phase += 2 * pi * (61 + 3 * sinf(t * pi)) / rate;
                s = .28f * sinf(phase) + .23f * sinf(2 * phase) + .12f * sinf(3 * phase) + .46f * low;
                break;
            case Crackle:
                s = .67f * low + mid * .085f + n * pop * .84f;
                break;
            case Air: {
                float swell = .6f + .24f * sinf(t * 1.9f) + .14f * sinf(t * 3.1f);
                float tones[] = {329.63f, 220, 294, 110, 392, 523.25f, 659, 493.88f, 196, 261.63f, 440};
                chirp += 2 * pi * tones[weather] / rate;
                s = (.074f * sinf(chirp) + .052f * sinf(chirp * 1.5f) + .035f * sinf(chirp * 2.004f)) * swell;
                s += low * (weather == Heavy || weather == Storm ? 1.15f : .4f) * swell;
                if (weather == Rain || weather == Storm)
                    s += .37f * mid + n * pop * .36f;
                if (weather == Leaves || weather == Petals)
                    s += mid * pop * .45f;
                if (weather == Fireflies || weather == Clear)
                    s += .08f * sinf(chirp * 4) * powf(wave(15 * t), 8) * wave(1.7f * t);
                if (weather == Meteors)
                    tone(2, 988, 1.3f);
                break;
            }
            }
            ch.pcm[i] = short(clamp(s * unit(150 * t) * unit(45 * (seconds - t)), -2.f, 2.f) * 14500);
        }
    }
    void submit(int id, float gain, bool loop) {
        if (!engine || !master)
            return;
        auto& ch = channels[id];
        if (!ch.voice && FAILED(engine->CreateSourceVoice(&ch.voice, &fmt)))
            return;
        ch.voice->SetVolume(gain);
        XAUDIO2_VOICE_STATE state{};
        ch.voice->GetState(&state, XAUDIO2_VOICE_NOSAMPLESPLAYED);
        if (state.BuffersQueued)
            return;
        XAUDIO2_BUFFER buf{};
        buf.AudioBytes = UINT32(ch.pcm.size() * 2);
        buf.pAudioData = (BYTE*)ch.pcm.data();
        buf.LoopCount = loop ? XAUDIO2_LOOP_INFINITE : 0;
        if (!buf.AudioBytes)
            return;
        ch.voice->SubmitSourceBuffer(&buf);
        ch.voice->Start();
    }

public:
    bool muted = false;
    float pulse = 0;
    void init() {
        if (FAILED(XAudio2Create(&engine)) || FAILED(engine->CreateMasteringVoice(&master)))
            return;
        running = true;
        float len[] = {.23f, 2, 1.04f, 1.65f, .7f, .22f, .88f, .28f, 4, 7};
        for (int i = 0; i < Air; i++)
            synth(i, len[i]);
    }
    void play(int id, float gain = .65f) {
        if (!muted && !cfg.quiet && cfg.volume && cfg.effects)
            submit(id, gain * cfg.effects * .01f, false);
    }
    void update(bool off, bool moving) {
        muted = off || cfg.quiet || !cfg.volume;
        if (!master)
            return;
        if (muted) {
            if (running)
                engine->StopEngine();
            running = false;
            return;
        }
        if (!running) {
            engine->StartEngine();
            running = true;
        }
        master->SetVolume(cfg.volume * .01f);
        if (weather != cfg.sky) {
            auto& ch = channels[Air];
            if (ch.voice) {
                ch.voice->DestroyVoice();
                ch.voice = nullptr;
            }
            weather = cfg.sky;
            synth(Air, 6);
        }
        auto loop = [&](int i, float v) {
            if (v > 0)
                submit(i, v, true);
            else if (auto& ch = channels[i]; ch.voice) {
                ch.voice->DestroyVoice();
                ch.voice = nullptr;
            }
        };
        loop(Air, cfg.active ? cfg.ambience * .01f : 0);
        loop(Crackle, cfg.fire ? cfg.ambience * .018f : 0);
        loop(Engine, moving ? cfg.effects * .004f : 0);
    }
    void listen() {
        if (!cfg.lights || !cfg.beat) {
            meter.Reset();
            pulse = 0;
            return;
        }
        if (!meter) {
            ComPtr<IMMDeviceEnumerator> e;
            ComPtr<IMMDevice> out;
            if (SUCCEEDED(
                    CoCreateInstance(__uuidof(MMDeviceEnumerator), nullptr, CLSCTX_ALL, IID_PPV_ARGS(&e))) &&
                SUCCEEDED(e->GetDefaultAudioEndpoint(eRender, eMultimedia, &out)))
                out->Activate(__uuidof(IAudioMeterInformation), CLSCTX_ALL, nullptr,
                              (void**)meter.GetAddressOf());
        }
        float peak = 0;
        if (meter && FAILED(meter->GetPeakValue(&peak)))
            meter.Reset();
        pulse = max(pulse * .76f, unit(peak * 2.6f));
    }
    ~Audio() {
        for (auto& ch : channels)
            if (ch.voice)
                ch.voice->DestroyVoice();
        if (master)
            master->DestroyVoice();
    }
};
Audio sound;
