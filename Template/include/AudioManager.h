#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include "miniaudio.h"

#include <iostream>
#include <string>

class AudioManager
{
private:
    ma_engine engine{};

    ma_sound dialogueSound{};
    ma_sound followupSound{};

    bool initialized = false;
    bool dialogueLoaded = false;
    bool followupLoaded = false;
    bool dialogueStarted = false;
    bool followupStarted = false;

    
    ma_sound walkingSound{};
    bool walkingTried = false;
    bool walkingLoaded = false;

    ma_sound musicSound{};
    bool musicTried=false;
    bool musicLoaded=false;

public:
    bool Initialize()
    {
        if (initialized)
            return true;

        ma_result result = ma_engine_init(nullptr, &engine);

        if (result != MA_SUCCESS)
        {
            std::cout << "Could not start the audio engine." << std::endl;
            return false;
        }

        initialized = true;
        std::cout << "Audio engine is ready!" << std::endl;
        return true;
    }

    bool IsInitialized() const
    {
        return initialized;
    }

    bool PlayDialogue(const std::string& filePath)
    {
        if (!initialized)
        {
            std::cerr << "[AUDIO] Audio engine is not initialized." << std::endl;
            return false;
        }

        StopDialogue();

        ma_result result = ma_sound_init_from_file(
            &engine,
            filePath.c_str(),
            0,
            nullptr,
            nullptr,
            &dialogueSound
        );

        if (result != MA_SUCCESS)
        {
            std::cerr << "[AUDIO] Could not load dialogue file: "
                      << filePath << std::endl;
            return false;
        }

        dialogueLoaded = true;

        result = ma_sound_start(&dialogueSound);

        if (result != MA_SUCCESS)
        {
            std::cerr << "[AUDIO] Could not start dialogue playback."
                      << std::endl;
            StopDialogue();
            return false;
        }

        dialogueStarted = true;
        return true;
    }

    bool PlayFollowup(const std::string& filePath)
    {
        if (!initialized)
        {
            std::cerr << "[AUDIO] Audio engine is not initialized." << std::endl;
            return false;
        }

        StopFollowup();

        ma_result result = ma_sound_init_from_file(
            &engine,
            filePath.c_str(),
            0,
            nullptr,
            nullptr,
            &followupSound
        );

        if (result != MA_SUCCESS)
        {
            std::cerr << "[AUDIO] Could not load follow-up file: "
                      << filePath << std::endl;
            return false;
        }

        followupLoaded = true;

        result = ma_sound_start(&followupSound);

        if (result != MA_SUCCESS)
        {
            std::cerr << "[AUDIO] Could not start follow-up playback."
                      << std::endl;
            StopFollowup();
            return false;
        }

        followupStarted = true;
        return true;
    }

    bool IsDialogueFinished() const
    {
        if (!dialogueStarted)
            return false;

        if (!dialogueLoaded)
            return true;

        return ma_sound_at_end(&dialogueSound) == MA_TRUE;
    }

    bool IsFollowupFinished() const
    {
        if (!followupStarted)
            return false;

        if (!followupLoaded)
            return true;

        return ma_sound_at_end(&followupSound) == MA_TRUE;
    }

    void StopDialogue()
    {
        if (dialogueLoaded)
        {
            ma_sound_stop(&dialogueSound);
            ma_sound_uninit(&dialogueSound);
        }

        dialogueLoaded = false;
        dialogueStarted = false;
    }

    void StopFollowup()
    {
        if (followupLoaded)
        {
            ma_sound_stop(&followupSound);
            ma_sound_uninit(&followupSound);
        }

        followupLoaded = false;
        followupStarted = false;
    }

    // short sound that plays once
    void PlayEffect(const std::string& filePath)
    {
        if (!initialized)
            return;

        if (ma_engine_play_sound(&engine, filePath.c_str(), nullptr) != MA_SUCCESS)
            std::cerr << "[AUDIO] Could not play: " << filePath << std::endl;
    }

    
    // loops while batman walks, stops when he stops
    void UpdateWalking(bool isWalking, const std::string& filePath)
    {
        if (!initialized)
            return;

        // load the sound the first time only
        if (!walkingTried)
        {
            walkingTried = true;
            walkingLoaded = ma_sound_init_from_file(&engine, filePath.c_str(), 0,
                nullptr, nullptr, &walkingSound) == MA_SUCCESS;

            if (walkingLoaded)
                ma_sound_set_looping(&walkingSound, MA_TRUE);
            else
                std::cerr << "[AUDIO] Could not load: " << filePath << std::endl;
        }

        if (!walkingLoaded)
            return;

        if (isWalking && !ma_sound_is_playing(&walkingSound))
            ma_sound_start(&walkingSound);
        else if (!isWalking && ma_sound_is_playing(&walkingSound))
            ma_sound_stop(&walkingSound);
    }

    // bg music loops while shouldPlay is true pauses when false
    void UpdateMusic(bool shouldPlay, const std::string& filePath)
    {
        if (!initialized)
            return;

        // load the music the first time only
        if (!musicTried)
        {
            musicTried = true;
            musicLoaded = ma_sound_init_from_file(&engine, filePath.c_str(), 0,
                nullptr, nullptr, &musicSound) == MA_SUCCESS;

            if (musicLoaded)
            {
                ma_sound_set_looping(&musicSound, MA_TRUE);
                ma_sound_set_volume(&musicSound, 0.4f);   // quieter than the other sounds
            }
            else
                std::cerr << "[AUDIO] Could not load: " << filePath << std::endl;
        }

        if (!musicLoaded)
            return;

        if (shouldPlay && !ma_sound_is_playing(&musicSound))
            ma_sound_start(&musicSound);
        else if (!shouldPlay && ma_sound_is_playing(&musicSound))
            ma_sound_stop(&musicSound);
    }

    void StopAll()
    {
        StopDialogue();
        StopFollowup();
    }

    void Shutdown()
    {
        if (!initialized)
            return;

        StopAll();

        if (walkingLoaded)
            ma_sound_uninit(&walkingSound);
        walkingLoaded = false;

        if (musicLoaded)
            ma_sound_uninit(&musicSound);
        musicLoaded = false;

        ma_engine_uninit(&engine);
        initialized = false;

        std::cout << "Audio engine has been shut down." << std::endl;
    }
};

#endif
