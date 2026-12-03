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
}

struct AudioSource::Impl {
    inline static std::vector<Impl*> s_activeImpls;
    ma_sound sound{};
    bool loaded = false;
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
    return true;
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
      volume(volume),
      loop(loop),
      playOnAwake(playOnAwake),
      m_impl(std::make_unique<Impl>())
{
    if (this->playOnAwake && !this->filePath.empty()) {
        Play();
    }
}

AudioSource::AudioSource(AudioSource&& other) noexcept = default;
AudioSource& AudioSource::operator=(AudioSource&& other) noexcept = default;
AudioSource::~AudioSource() = default;

void AudioSource::Play() {
    if (filePath.empty() || !InitEngine()) return;

    if (!m_impl) {
        m_impl = std::make_unique<Impl>();
    }

    if (!m_impl->loaded || m_impl->loadedPath != filePath) {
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
            return;
        }
        m_impl->loaded = true;
        m_impl->loadedPath = filePath;
    }

    ma_sound_set_volume(&m_impl->sound, std::max(0.0f, volume));
    ma_sound_set_looping(&m_impl->sound, loop ? MA_TRUE : MA_FALSE);
    ma_sound_stop(&m_impl->sound);
    ma_sound_seek_to_pcm_frame(&m_impl->sound, 0);
    ma_sound_start(&m_impl->sound);
}

void AudioSource::Stop() {
    if (!m_impl || !m_impl->loaded || !s_engineInitialized) return;

    ma_sound_stop(&m_impl->sound);
    ma_sound_seek_to_pcm_frame(&m_impl->sound, 0);
}
