#include "pch.h"
#include "SoundManager.h"

void SoundManager::Init()
{
    DirectX::AUDIO_ENGINE_FLAGS flags =
        DirectX::AudioEngine_Default;

#ifdef _DEBUG
    flags =
        static_cast<DirectX::AUDIO_ENGINE_FLAGS>(
            flags |
            DirectX::AudioEngine_Debug
            );
#endif

    m_audioEngine =
        std::make_unique<DirectX::AudioEngine>(
            flags
        );

    OutputDebugStringA(
        "SoundManager Initialize Success!\n"
    );
}

bool SoundManager::Load(
    const std::string& name,
    const std::wstring& filePath
)
{
    if (!m_audioEngine)
    {
        return false;
    }

    try
    {
        auto sound =
            std::make_unique<DirectX::SoundEffect>(
                m_audioEngine.get(),
                filePath.c_str()
            );

        m_soundEffects[name] =
            std::move(sound);

        OutputDebugStringA(
            ("Sound Load Success: "
                + name
                + "\n").c_str()
        );

        return true;
    }
    catch (...)
    {
        OutputDebugStringA(
            ("Sound Load Failed: "
                + name
                + "\n").c_str()
        );

        return false;
    }
}

void SoundManager::Play(
    const std::string& name,
    float volume
)
{
    auto it =
        m_soundEffects.find(name);

    if (it == m_soundEffects.end())
    {
        return;
    }

    it->second->Play(
        volume,
        0.0f,
        0.0f
    );
}

void SoundManager::Update()
{
    if (!m_audioEngine)
    {
        return;
    }

    m_audioEngine->Update();
}

void SoundManager::Reset()
{
    // ‚·‚Å‚ÉI—¹Ï‚İ‚È‚ç‰½‚à‚µ‚È‚¢
    if (!m_audioEngine)
    {
        return;
    }

    OutputDebugStringA(
        "SoundManager Reset Start\n"
    );

    // =========================
    // 1. ‚Ü‚¸AudioEngine‚ğ’â~
    // =========================

    m_audioEngine->Suspend();

    // =========================
    // 2. SoundEffect‚ğ”jŠü
    // =========================

    m_soundEffects.clear();

    // =========================
    // 3. ÅŒã‚ÉAudioEngine‚ğ”jŠü
    // =========================

    m_audioEngine.reset();

    OutputDebugStringA(
        "SoundManager Reset Complete\n"
    );
}