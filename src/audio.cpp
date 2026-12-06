#include "audio.hpp"

#include <algorithm>
#include <cmath>
#include <vector>

namespace boo {
namespace {

constexpr int Rate = 24000;
constexpr float Tau = 6.283185307f;

struct Tone { float seconds, from, to, overtone, gain; };

constexpr std::array<Tone,static_cast<std::size_t>(Event::Count)> tones{{
    {0.16f,285,590,2.0f,0.30f}, {0.20f,540,137,1.24f,0.39f}, {0.11f,530,310,2.3f,0.18f},
    {0.31f,930,1250,1.5f,0.24f}, {0.58f,450,800,1.5f,0.30f}, {0.14f,220,100,2.8f,0.28f},
    {0.34f,180,68,2.4f,0.36f}, {0.62f,290,720,2.01f,0.31f}, {0.46f,330,570,1.5f,0.28f},
    {0.54f,106,49,2.41f,0.43f}, {0.83f,375,750,1.5f,0.31f}
}};

Sound synth(Tone tone) {
    const auto count=static_cast<unsigned>(tone.seconds*Rate);
    std::vector<short> data(count);
    float phase=0;
    for(unsigned i=0;i<count;++i) {
        const float t=static_cast<float>(i)/count;
        phase+=Tau*(tone.from+(tone.to-tone.from)*t)/Rate;
        const float envelope=std::min(t*65.0f,1.0f)*std::pow(1.0f-t,2.7f);
        const float sample=std::sin(phase)*0.69f+std::sin(phase*tone.overtone)*0.24f+std::sin(phase*0.498f)*0.07f;
        data[i]=static_cast<short>(sample*envelope*tone.gain*32767);
    }
    return LoadSoundFromWave({count,Rate,16,1,data.data()});
}

} // namespace

Audio::Audio(const std::filesystem::path& assets) {
    InitAudioDevice();
    ready=IsAudioDeviceReady();
    if (!ready) return;
    for(std::size_t i=0;i<cues.size();++i) cues[i]=synth(tones[i]);
    ui=synth({0.10f,380,540,1.5f,0.18f});
    const auto file=(assets/"moon-door-suite.wav").string();
    if (FileExists(file.c_str())) score=LoadMusicStream(file.c_str());
    if (IsMusicValid(score)) {
        score.looping=true;
        PlayMusicStream(score);
    }
}

Audio::~Audio() {
    if (!ready) return;
    if (IsMusicValid(score)) UnloadMusicStream(score);
    for(auto sound:cues) if(IsSoundValid(sound)) UnloadSound(sound);
    if(IsSoundValid(ui)) UnloadSound(ui);
    CloseAudioDevice();
}

void Audio::update(int setting) {
    if (!ready) return;
    volume=setting/10.0f;
    if (IsMusicValid(score)) {
        SetMusicVolume(score,volume*0.56f);
        UpdateMusicStream(score);
    }
}

void Audio::react(std::uint32_t events) {
    if (!ready || volume<=0) return;
    for(std::size_t i=0;i<cues.size();++i) {
        if ((events & (1u<<i)) && IsSoundValid(cues[i])) {
            SetSoundVolume(cues[i],volume*0.74f);
            PlaySound(cues[i]);
        }
    }
}

void Audio::select() {
    if(ready && volume>0 && IsSoundValid(ui)) {
        SetSoundVolume(ui,volume*0.63f);
        PlaySound(ui);
    }
}

} // namespace boo
