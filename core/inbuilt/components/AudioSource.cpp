#include "core/inbuilt/components/AudioSource.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <miniaudio.h>

#include <algorithm>
#include <iostream>
#include <vector>

namespace {
    ma_engine s_audioEngine{};
    bool s_engineInitialized = false;
    float s_masterVolume = 1.0f;
}

struct AudioSource::Impl {
    inline static std::vector<Impl*> s_activeImpls;
    ma_sound sound{};
    bool loaded = false;
    bool hasPendingSeek = false;
    std::string loadedPath;

    Impl() {
        s_activeImpls.push_back(this);
    }

    ~Impl() {
        Unload();
        s_activeImpls.erase(
            std::remove(s_activeImpls.begin(), s_activeImpls.end(), this),
            s_activeImpls.end()
        );
    }

    void Unload() {
        if (loaded) {
            if (s_engineInitialized) {
                ma_sound_uninit(&sound);
            }
            loaded = false;
            hasPendingSeek = false;
            loadedPath.clear();
        }
    }
};

bool AudioSource::InitEngine() {
    if (s_engineInitialized) return true;

    ma_result result = ma_engine_init(nullptr, &s_audioEngine);
    if (result != MA_SUCCESS) {
        std::cerr << "ERROR::AUDIO::ENGINE_INIT_FAILED (" << result << ")" << std::endl;
        return false;
    }

    s_engineInitialized = true;
    ma_engine_set_volume(&s_audioEngine, s_masterVolume);   // miniaudio: the volume of the whole engine.
    return true;
}

void AudioSource::SetMasterVolume(float masterVolume) {
    s_masterVolume = std::clamp(masterVolume, 0.0f, 1.0f);
    if (s_engineInitialized) {
        ma_engine_set_volume(&s_audioEngine, s_masterVolume);   // miniaudio: the volume of the whole engine.
    }
}

float AudioSource::GetMasterVolume() {
    return s_masterVolume;
}

void AudioSource::ShutdownEngine() {
    if (!s_engineInitialized) return;

    for (Impl* impl : Impl::s_activeImpls) {
        if (impl) {
            impl->Unload();
        }
    }

    ma_engine_uninit(&s_audioEngine);
    s_engineInitialized = false;
}

AudioSource::AudioSource()
    : m_impl(std::make_unique<Impl>())
{
}

AudioSource::AudioSource(
    const std::string& filePath,
    float volume,
    bool loop,
    bool playOnAwake
)
    : filePath(filePath),
      loop(loop),
      playOnAwake(playOnAwake),
      m_impl(std::make_unique<Impl>()),
      volume(std::clamp(volume, 0.0f, 1.0f))
{
    if (this->playOnAwake && !this->filePath.empty()) {
        Play();
    }
}

AudioSource::AudioSource(AudioSource&& other) noexcept = default;
AudioSource& AudioSource::operator=(AudioSource&& other) noexcept = default;
AudioSource::~AudioSource() = default;

bool AudioSource::EnsureLoaded() const {
    if (filePath.empty() || !InitEngine()) return false;
    if (!m_impl) return false;

    if (m_impl->loaded && m_impl->loadedPath == filePath) {
        return true;
    }

    m_impl->Unload();
    ma_result result = ma_sound_init_from_file(
        &s_audioEngine,
        filePath.c_str(),
        MA_SOUND_FLAG_NO_SPATIALIZATION,
        nullptr,
        nullptr,
        &m_impl->sound
    );
    if (result != MA_SUCCESS) {
        std::cerr << "ERROR::AUDIO::FAILED_TO_LOAD: " << filePath << " (" << result << ")" << std::endl;
        return false;
    }

    m_impl->loaded = true;
    m_impl->loadedPath = filePath;
    return true;
}

void AudioSource::Play() {
    if (!m_impl) {
        m_impl = std::make_unique<Impl>();
    }
    if (!EnsureLoaded()) return;

    ma_sound_set_volume(&m_impl->sound, std::max(0.0f, volume));
    ma_sound_set_pitch(&m_impl->sound, std::clamp(pitch, 0.1f, 4.0f));
    ma_sound_set_looping(&m_impl->sound, loop ? MA_TRUE : MA_FALSE);
    ma_sound_stop(&m_impl->sound);
    if (!m_impl->hasPendingSeek) {
        ma_sound_seek_to_pcm_frame(&m_impl->sound, 0);
    }
    m_impl->hasPendingSeek = false;
    ma_sound_start(&m_impl->sound);
    isPaused = false;
}

void AudioSource::Pause() {
    if (!m_impl || !m_impl->loaded || !s_engineInitialized || isPaused) return;
    if (!IsPlaying()) return;

    ma_sound_stop(&m_impl->sound);
    isPaused = true;
}

void AudioSource::Resume() {
    if (!m_impl || !m_impl->loaded || !s_engineInitialized || !isPaused) return;

    ma_sound_set_volume(&m_impl->sound, std::max(0.0f, volume));
    ma_sound_set_pitch(&m_impl->sound, std::clamp(pitch, 0.1f, 4.0f));
    ma_sound_set_looping(&m_impl->sound, loop ? MA_TRUE : MA_FALSE);
    ma_sound_start(&m_impl->sound);
    isPaused = false;
}

void AudioSource::Stop() {
    if (!m_impl || !m_impl->loaded || !s_engineInitialized) return;

    ma_sound_stop(&m_impl->sound);
    ma_sound_seek_to_pcm_frame(&m_impl->sound, 0);
    m_impl->hasPendingSeek = false;
    isPaused = false;
}

float AudioSource::GetVolume() const {
    return volume;
}

void AudioSource::SetVolume(float newVolume) {
    volume = std::clamp(newVolume, 0.0f, 1.0f);
    if (m_impl && m_impl->loaded && s_engineInitialized) {
        ma_sound_set_volume(&m_impl->sound, volume);
    }
}

float AudioSource::GetPitch() const {
    return pitch;
}

void AudioSource::SetPitch(float newPitch) {
    pitch = std::clamp(newPitch, 0.1f, 4.0f);
    if (m_impl && m_impl->loaded && s_engineInitialized) {
        ma_sound_set_pitch(&m_impl->sound, pitch);
    }
}

float AudioSource::GetLength() const {
    if (!EnsureLoaded()) return 0.0f;

    float lengthInSeconds = 0.0f;
    if (ma_sound_get_length_in_seconds(&m_impl->sound, &lengthInSeconds) != MA_SUCCESS) {
        return 0.0f;
    }
    return lengthInSeconds;
}

float AudioSource::GetTimePercentage() const {
    if (!m_impl || !m_impl->loaded || !s_engineInitialized) return 0.0f;

    const float length = GetLength();
    if (length <= 0.0f) return 0.0f;

    float cursorSeconds = 0.0f;
    if (ma_sound_get_cursor_in_seconds(&m_impl->sound, &cursorSeconds) != MA_SUCCESS) {
        return 0.0f;
    }

    return std::clamp((cursorSeconds / length), 0.0f, 1.0f);
}

void AudioSource::SetTimePercentage(float percentage) {
    if (!m_impl) return;
    if (!EnsureLoaded()) return;

    const float length = GetLength();
    if (length <= 0.0f) return;

    const float clamped = std::clamp(percentage, 0.0f, 1.0f);
    const float targetSeconds = clamped * length;
    ma_sound_seek_to_second(&m_impl->sound, targetSeconds);

    if (!IsPlaying()) {
        m_impl->hasPendingSeek = true;
    }
}

bool AudioSource::IsPlaying() const {
    if (!m_impl || !m_impl->loaded || !s_engineInitialized) return false;
    return ma_sound_is_playing(&m_impl->sound) == MA_TRUE;
}

bool AudioSource::IsPaused() const {
    return isPaused;
}