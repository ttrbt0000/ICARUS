#pragma once

#include <Audio.h>

#include <memory>
#include <string>
#include <unordered_map>

class SoundManager
{
public:
    static SoundManager& Instance()
    {
        static SoundManager instance;
        return instance;
    }

    SoundManager(const SoundManager&) = delete;
    SoundManager& operator=(const SoundManager&) = delete;

    void Init();

    bool Load(
        const std::string& name,
        const std::wstring& filePath
    );

    void Play(
        const std::string& name,
        float volume = 1.0f
    );

    void Update();

    void Reset();

private:
    SoundManager() = default;
    ~SoundManager() = default;

private:
    std::unique_ptr<DirectX::AudioEngine>
        m_audioEngine;

    std::unordered_map<
        std::string,
        std::unique_ptr<DirectX::SoundEffect>
    > m_soundEffects;
};