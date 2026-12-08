#include "JokerCinematic.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <string>
#include <filesystem>
#include <cerrno>
#include <cstring>

#if defined(__APPLE__)
    #include <spawn.h>
    #include <signal.h>
    #include <sys/wait.h>
    #include <unistd.h>
    extern char** environ;
#endif

namespace
{
    const std::string kNoDialogue;

    std::string JoinAnimationPath(
        const std::string& directory,
        const std::string& filename
    )
    {
        if (directory.empty())
            return filename;

        const char last = directory.back();
        if (last == '/' || last == '\\')
            return directory + filename;

        return directory + "/" + filename;
    }
}

// Offset the camera to Batman's right shoulder so his head/neck/cape stay in
// the foreground while the camera looks past him toward the space he is facing.
const glm::vec3 JokerCinematic::kCameraOffsetLocal(0.62f, 1.56f, -2.20f);
const glm::vec3 JokerCinematic::kLookTargetOffsetLocal(0.0f, 1.43f, 3.25f);

JokerCinematic::JokerCinematic(
    const std::string& modelPath,
    const std::string& animationsDirectory
)
    : jokerModel(modelPath),
      idleAnimation(modelPath, "mixamo.com"),
      talkingAnimation(JoinAnimationPath(animationsDirectory, "Talking (1).fbx"), "mixamo.com"),
      yellingAnimation(JoinAnimationPath(animationsDirectory, "Yelling.fbx"), "mixamo.com"),
      gunAnimation(JoinAnimationPath(animationsDirectory, "Sitting Gun Motion (1).fbx"), "mixamo.com"),
      laughingAnimation(JoinAnimationPath(animationsDirectory, "Laughing (1).fbx"), "mixamo.com"),
      dialogueAudioPath(JoinAnimationPath(animationsDirectory, "JokerDialogue.mp3")),
      followupAudioPath(JoinAnimationPath(animationsDirectory, "extra.mp3"))
{
    valid =
        !jokerModel.meshes.empty() &&
        !jokerModel.boneInfo.empty() &&
        idleAnimation.IsValid();

    if (valid)
    {
        jokerBoneMatrices.assign(jokerModel.boneInfo.size(), glm::mat4(1.0f));

        idleMatchedChannels = CountMatchedChannels(
            jokerModel.skeletonRoot, idleAnimation
        );
        talkingMatchedChannels = CountMatchedChannels(
            jokerModel.skeletonRoot, talkingAnimation
        );
        yellingMatchedChannels = CountMatchedChannels(
            jokerModel.skeletonRoot, yellingAnimation
        );
        gunMatchedChannels = CountMatchedChannels(
            jokerModel.skeletonRoot, gunAnimation
        );
        laughingMatchedChannels = CountMatchedChannels(
            jokerModel.skeletonRoot, laughingAnimation
        );

        animationSequenceValid =
            talkingAnimation.IsValid() &&
            yellingAnimation.IsValid() &&
            talkingMatchedChannels > 0 &&
            yellingMatchedChannels > 0;
        gunSequenceValid =
            animationSequenceValid &&
            gunAnimation.IsValid() &&
            gunMatchedChannels > 0;
        const bool laughingSequenceValid =
            gunSequenceValid &&
            laughingAnimation.IsValid() &&
            laughingMatchedChannels > 0;

        // Start in the same neutral first-frame pose as the previous version.
        EvaluatePose(idleAnimation, 0.0);

        std::cout << "\n========== JOKER CINEMATIC READY =========="
                  << "\nModel meshes: " << jokerModel.meshes.size()
                  << "\nWeighted bones: " << jokerModel.boneInfo.size()
                  << "\nIdle clip: " << idleAnimation.GetName()
                  << " | matched nodes: " << idleMatchedChannels
                  << "\nTalking clip: "
                  << (talkingAnimation.IsValid() ? talkingAnimation.GetName() : "NOT LOADED")
                  << " | matched nodes: " << talkingMatchedChannels
                  << " | duration: " << talkingAnimation.GetDurationSeconds() << " s"
                  << "\nYelling clip: "
                  << (yellingAnimation.IsValid() ? yellingAnimation.GetName() : "NOT LOADED")
                  << " | matched nodes: " << yellingMatchedChannels
                  << " | duration: " << yellingAnimation.GetDurationSeconds() << " s"
                  << "\nSitting Gun Motion: "
                  << (gunAnimation.IsValid() ? gunAnimation.GetName() : "NOT LOADED")
                  << " | matched nodes: " << gunMatchedChannels
                  << " | duration: " << gunAnimation.GetDurationSeconds() << " s"
                  << "\nLaughing: "
                  << (laughingAnimation.IsValid() ? laughingAnimation.GetName() : "NOT LOADED")
                  << " | matched nodes: " << laughingMatchedChannels
                  << " | duration: " << laughingAnimation.GetDurationSeconds() << " s"
                  << "\nAnimation sequence: "
                  << (gunSequenceValid
                          ? (laughingSequenceValid
                                 ? "Talking -> Yelling -> Happy Idle -> Yelling -> Sitting Gun Motion -> Laughing (TRS crossfades)"
                                 : "Talking -> Yelling -> Happy Idle -> Yelling -> Sitting Gun Motion (Laughing unavailable)")
                          : (animationSequenceValid
                                 ? "Talking -> Yelling -> Happy Idle (Gun clip unavailable)"
                                 : "unavailable; holding idle pose"))
                  << "\nCamera: Batman-attached shoulder rig"
                  << "\nSequence: reveal -> Talking -> Yelling -> Happy Idle -> Yelling -> Gun Motion -> Laughing orbit"
                  << "\n============================================"
                  << std::endl;

        if (!animationSequenceValid)
        {
            std::cerr
                << "[JOKER ANIMATION] Talking or Yelling failed to load, "
                   "or no animation channels matched the Joker skeleton. "
                   "The cinematic will remain on the idle pose."
                << std::endl;
        }
        else if (!gunSequenceValid)
        {
            std::cerr
                << "[JOKER ANIMATION] Sitting Gun Motion could not be loaded "
                   "or did not match the Joker skeleton. The second push-in "
                   "will be skipped and Happy Idle will continue looping."
                << std::endl;
        }
        else if (!laughingSequenceValid)
        {
            std::cerr
                << "[JOKER ANIMATION] Laughing (1).fbx could not be loaded "
                   "or did not match the Joker skeleton. The Gun sequence "
                   "will still play, but the final laughing orbit will be skipped."
                << std::endl;
        }
    }
    else
    {
        std::cerr << "JOKER CINEMATIC INITIALIZATION FAILED. Check Happy Idle.fbx and its model path.\n";
    }
}

unsigned int JokerCinematic::CountMatchedChannels(
    const SkeletonNode& node,
    const AnimationClip& clip
)
{
    unsigned int count = clip.FindChannel(node.name) ? 1u : 0u;
    for (const SkeletonNode& child : node.children)
        count += CountMatchedChannels(child, clip);
    return count;
}

void JokerCinematic::DecomposeTransform(
    const glm::mat4& matrix,
    glm::vec3& position,
    glm::quat& rotation,
    glm::vec3& scale
)
{
    position = glm::vec3(matrix[3]);

    scale.x = glm::length(glm::vec3(matrix[0]));
    scale.y = glm::length(glm::vec3(matrix[1]));
    scale.z = glm::length(glm::vec3(matrix[2]));

    glm::mat3 basis(1.0f);
    if (scale.x > 0.000001f) basis[0] = glm::vec3(matrix[0]) / scale.x;
    if (scale.y > 0.000001f) basis[1] = glm::vec3(matrix[1]) / scale.y;
    if (scale.z > 0.000001f) basis[2] = glm::vec3(matrix[2]) / scale.z;

    // Preserve reflections in the scale, matching BakedAnimator's TRS handling.
    const float handedness = glm::dot(
        glm::cross(basis[0], basis[1]),
        basis[2]
    );

    if (handedness < 0.0f)
    {
        scale.x = -scale.x;
        basis[0] = -basis[0];
    }

    rotation = glm::normalize(glm::quat_cast(basis));
}

glm::mat4 JokerCinematic::ComposeTransform(
    const glm::vec3& position,
    const glm::quat& rotation,
    const glm::vec3& scale
)
{
    glm::mat4 result(1.0f);
    result = glm::translate(result, position);
    result *= glm::mat4_cast(glm::normalize(rotation));
    result = glm::scale(result, scale);
    return result;
}

glm::mat4 JokerCinematic::SampleLocalTransform(
    const SkeletonNode& node,
    const AnimationClip& clip,
    double animationTime
)
{
    const aiNodeAnim* channel = clip.FindChannel(node.name);
    if (!channel ||
        (channel->mNumPositionKeys == 0 &&
         channel->mNumRotationKeys == 0 &&
         channel->mNumScalingKeys == 0))
    {
        return node.localTransform;
    }

    glm::vec3 restPosition;
    glm::vec3 restScale;
    glm::quat restRotation;
    DecomposeTransform(node.localTransform, restPosition, restRotation, restScale);

    const aiVector3D defaultPosition(
        restPosition.x, restPosition.y, restPosition.z
    );
    const aiVector3D defaultScale(
        restScale.x, restScale.y, restScale.z
    );
    const aiQuaternion defaultRotation(
        restRotation.w, restRotation.x, restRotation.y, restRotation.z
    );

    const aiVector3D position = AnimationClip::SamplePosition(
        channel, animationTime, defaultPosition
    );
    const aiVector3D scale = AnimationClip::SampleScale(
        channel, animationTime, defaultScale
    );
    const aiQuaternion rotation = AnimationClip::SampleRotation(
        channel, animationTime, defaultRotation
    );

    return ComposeTransform(
        glm::vec3(position.x, position.y, position.z),
        glm::quat(rotation.w, rotation.x, rotation.y, rotation.z),
        glm::vec3(scale.x, scale.y, scale.z)
    );
}

void JokerCinematic::CalculatePoseNode(
    const SkeletonNode& node,
    const glm::mat4& parentGlobal,
    const AnimationClip& firstClip,
    double firstTime,
    const AnimationClip* secondClip,
    double secondTime,
    float blend
)
{
    const glm::mat4 firstLocal = SampleLocalTransform(
        node, firstClip, firstTime
    );

    glm::mat4 localTransform = firstLocal;

    if (secondClip && blend > 0.0001f)
    {
        const glm::mat4 secondLocal = SampleLocalTransform(
            node, *secondClip, secondTime
        );

        glm::vec3 firstPosition, firstScale;
        glm::quat firstRotation;
        glm::vec3 secondPosition, secondScale;
        glm::quat secondRotation;

        DecomposeTransform(firstLocal, firstPosition, firstRotation, firstScale);
        DecomposeTransform(secondLocal, secondPosition, secondRotation, secondScale);

        const glm::vec3 position = glm::mix(
            firstPosition, secondPosition, blend
        );
        const glm::vec3 scale = glm::mix(
            firstScale, secondScale, blend
        );
        const glm::quat rotation = glm::normalize(
            glm::slerp(firstRotation, secondRotation, blend)
        );

        localTransform = ComposeTransform(position, rotation, scale);
    }

    const glm::mat4 globalTransform = parentGlobal * localTransform;

    const auto bone = jokerModel.boneMapping.find(node.name);
    if (bone != jokerModel.boneMapping.end())
    {
        const int boneID = bone->second;
        if (boneID >= 0 && boneID < static_cast<int>(jokerModel.boneInfo.size()))
        {
            jokerBoneMatrices[boneID] =
                jokerModel.globalInverseTransform *
                globalTransform *
                jokerModel.boneInfo[boneID].offset;
        }
    }

    for (const SkeletonNode& child : node.children)
    {
        CalculatePoseNode(
            child,
            globalTransform,
            firstClip,
            firstTime,
            secondClip,
            secondTime,
            blend
        );
    }
}

void JokerCinematic::EvaluatePose(
    const AnimationClip& firstClip,
    double firstTime,
    const AnimationClip* secondClip,
    double secondTime,
    float blend
)
{
    if (jokerBoneMatrices.size() != jokerModel.boneInfo.size())
        jokerBoneMatrices.assign(jokerModel.boneInfo.size(), glm::mat4(1.0f));
    else
        std::fill(jokerBoneMatrices.begin(), jokerBoneMatrices.end(), glm::mat4(1.0f));

    CalculatePoseNode(
        jokerModel.skeletonRoot,
        glm::mat4(1.0f),
        firstClip,
        std::max(0.0, firstTime),
        secondClip,
        std::max(0.0, secondTime),
        std::clamp(blend, 0.0f, 1.0f)
    );
}

JokerCinematic::AnimationTimeline JokerCinematic::BuildAnimationTimeline() const
{
    AnimationTimeline timeline;
    timeline.cameraDuration =
        kZoomDuration + kTurnDuration + kRevealHoldDuration +
        kFirstPersonTransitionDuration + kFaceZoomDuration;

    if (!animationSequenceValid)
        return timeline;

    timeline.talkingDuration = talkingAnimation.GetDurationSeconds();
    timeline.yellingDuration = yellingAnimation.GetDurationSeconds();
    timeline.idleDuration = idleAnimation.GetDurationSeconds();
    timeline.gunDuration = gunAnimation.GetDurationSeconds();
    timeline.laughingDuration = laughingAnimation.GetDurationSeconds();

    if (timeline.talkingDuration <= 0.0 ||
        timeline.yellingDuration <= 0.0 ||
        timeline.idleDuration <= 0.0)
    {
        return timeline;
    }

    const double talkingToYellingFade = std::min(
        0.24,
        std::min(timeline.talkingDuration * 0.20,
                 timeline.yellingDuration * 0.20)
    );

    timeline.firstYellingStart = timeline.talkingDuration - talkingToYellingFade;
    timeline.firstYellingEnd =
        timeline.firstYellingStart + timeline.yellingDuration;
    timeline.yellingToIdleFade = std::min(
        static_cast<double>(kYellingToIdleCrossFadeDuration),
        timeline.idleDuration * 0.20
    );
    timeline.animationValid = true;

    // Recreate the pre-Gun timing from the known-good single-Yelling camera
    // sequence. This gives us its exact total dolly distance to preserve.
    // The new second Yelling should extend the time available for the dolly,
    // not add another full-speed interval of forward travel.
    constexpr double kOriginalHappyIdleSettleDuration = 0.35;
    constexpr double kOriginalIdleHoldBeforeGunDuration = 1.60;
    const double originalPostYellingIdleDelay = std::max(
        timeline.yellingToIdleFade + kOriginalHappyIdleSettleDuration,
        static_cast<double>(kYellingCameraPushDuration) - timeline.yellingDuration
    );
    const double originalGunStart = timeline.firstYellingEnd +
        originalPostYellingIdleDelay + kOriginalIdleHoldBeforeGunDuration;
    timeline.referenceCameraPushDuration = std::max(
        0.0, originalGunStart - timeline.talkingDuration
    );

    if (!gunSequenceValid || timeline.gunDuration <= 0.0)
        return timeline;

    // Happy Idle has a short beat after the first Yelling -> Idle crossfade.
    // The existing Yelling clip is then performed one more time before Gun.
    timeline.secondYellingStart =
        timeline.firstYellingEnd +
        timeline.yellingToIdleFade +
        static_cast<double>(kHappyIdleBeforeSecondYellingDuration);

    timeline.idleToSecondYellingFade = std::min(
        0.24,
        std::min(timeline.yellingDuration * 0.20,
                 timeline.idleDuration * 0.20)
    );
    timeline.secondYellingEnd =
        timeline.secondYellingStart + timeline.yellingDuration;
    // The second Yelling is the final performance beat before Gun Motion.
    // There is deliberately no second Talking clip in this sequence.
    timeline.gunStart = timeline.secondYellingEnd;
    timeline.gunValid = true;

    // The Laughing clip begins only after the full Gun animation has played.
    // A short Gun-final-pose -> Laughing crossfade is evaluated at that point.
    if (laughingAnimation.IsValid() &&
        laughingMatchedChannels > 0 &&
        timeline.laughingDuration > 0.0)
    {
        timeline.laughingStart = timeline.gunStart + timeline.gunDuration;
        timeline.laughingValid = true;
    }

    return timeline;
}

void JokerCinematic::EvaluateJokerAnimation(float timeSinceCameraStop)
{
    if (!valid)
        return;

    const AnimationTimeline timeline = BuildAnimationTimeline();
    if (!timeline.animationValid || timeSinceCameraStop < 0.0f)
    {
        EvaluatePose(idleAnimation, 0.0);
        return;
    }

    const double talkingDuration = timeline.talkingDuration;
    const double yellingDuration = timeline.yellingDuration;
    const double idleDuration = timeline.idleDuration;

    // First Talking performance: fade in from Happy Idle, then crossfade into
    // the first Yelling performance near the end of the Talking clip.
    const double talkingFadeIn = std::min(0.20, talkingDuration * 0.15);
    if (timeSinceCameraStop < talkingFadeIn)
    {
        const float alpha = SmoothStep(static_cast<float>(
            timeSinceCameraStop / std::max(0.0001, talkingFadeIn)
        ));
        EvaluatePose(
            idleAnimation,
            0.0,
            &talkingAnimation,
            timeSinceCameraStop * talkingAnimation.GetTicksPerSecond(),
            alpha
        );
        return;
    }

    if (timeSinceCameraStop < timeline.firstYellingStart)
    {
        EvaluatePose(
            talkingAnimation,
            timeSinceCameraStop * talkingAnimation.GetTicksPerSecond()
        );
        return;
    }

    if (timeSinceCameraStop < talkingDuration)
    {
        const float alpha = SmoothStep(static_cast<float>(
            (timeSinceCameraStop - timeline.firstYellingStart) /
            std::max(0.0001, talkingDuration - timeline.firstYellingStart)
        ));
        EvaluatePose(
            talkingAnimation,
            timeSinceCameraStop * talkingAnimation.GetTicksPerSecond(),
            &yellingAnimation,
            (timeSinceCameraStop - timeline.firstYellingStart) *
                yellingAnimation.GetTicksPerSecond(),
            alpha
        );
        return;
    }

    // First Yelling plays once, then blends back into Happy Idle.
    const double firstYellingElapsed =
        timeSinceCameraStop - timeline.firstYellingStart;
    if (timeSinceCameraStop < timeline.firstYellingEnd)
    {
        EvaluatePose(
            yellingAnimation,
            firstYellingElapsed * yellingAnimation.GetTicksPerSecond()
        );
        return;
    }

    const double timeAfterFirstYelling =
        timeSinceCameraStop - timeline.firstYellingEnd;
    if (timeAfterFirstYelling < timeline.yellingToIdleFade)
    {
        const float alpha = SmoothStep(static_cast<float>(
            timeAfterFirstYelling /
            std::max(0.0001, timeline.yellingToIdleFade)
        ));
        EvaluatePose(
            yellingAnimation,
            yellingDuration * yellingAnimation.GetTicksPerSecond(),
            &idleAnimation,
            timeAfterFirstYelling * idleAnimation.GetTicksPerSecond(),
            alpha
        );
        return;
    }

    // Happy Idle loops until the second Yelling performance begins.
    double idleSampleSeconds = std::fmod(
        timeAfterFirstYelling - timeline.yellingToIdleFade,
        idleDuration
    );
    if (idleSampleSeconds < 0.0)
        idleSampleSeconds += idleDuration;

    if (!timeline.gunValid)
    {
        EvaluatePose(
            idleAnimation,
            idleSampleSeconds * idleAnimation.GetTicksPerSecond()
        );
        return;
    }

    if (timeSinceCameraStop < timeline.secondYellingStart)
    {
        EvaluatePose(
            idleAnimation,
            idleSampleSeconds * idleAnimation.GetTicksPerSecond()
        );
        return;
    }

    // Second Yelling fades in from Happy Idle and plays once.
    const double secondYellingElapsed =
        timeSinceCameraStop - timeline.secondYellingStart;
    if (secondYellingElapsed < timeline.idleToSecondYellingFade)
    {
        const float alpha = SmoothStep(static_cast<float>(
            secondYellingElapsed /
            std::max(0.0001, timeline.idleToSecondYellingFade)
        ));
        EvaluatePose(
            idleAnimation,
            idleSampleSeconds * idleAnimation.GetTicksPerSecond(),
            &yellingAnimation,
            secondYellingElapsed * yellingAnimation.GetTicksPerSecond(),
            alpha
        );
        return;
    }

    if (timeSinceCameraStop < timeline.gunStart)
    {
        EvaluatePose(
            yellingAnimation,
            secondYellingElapsed * yellingAnimation.GetTicksPerSecond()
        );
        return;
    }

    // Gun Motion starts immediately after the second Yelling. Blend directly
    // from the final Yelling pose into the opening Gun pose, then play once.
    // After it completes, crossfade into Laughing and hold its final pose.
    const double gunElapsed = timeSinceCameraStop - timeline.gunStart;
    const double gunDuration = timeline.gunDuration;

    if (timeline.laughingValid && gunElapsed >= gunDuration)
    {
        const double laughingElapsed = std::max(
            0.0, timeSinceCameraStop - timeline.laughingStart
        );
        const double gunToLaughFade = std::min(
            static_cast<double>(kGunToLaughCrossFadeDuration),
            std::min(gunDuration * 0.20, timeline.laughingDuration * 0.20)
        );

        if (laughingElapsed < gunToLaughFade)
        {
            const float alpha = SmoothStep(static_cast<float>(
                laughingElapsed / std::max(0.0001, gunToLaughFade)
            ));
            EvaluatePose(
                gunAnimation,
                gunDuration * gunAnimation.GetTicksPerSecond(),
                &laughingAnimation,
                laughingElapsed * laughingAnimation.GetTicksPerSecond(),
                alpha
            );
            return;
        }

        const double sampledLaughingTime = std::min(
            laughingElapsed, timeline.laughingDuration
        );
        EvaluatePose(
            laughingAnimation,
            sampledLaughingTime * laughingAnimation.GetTicksPerSecond()
        );
        return;
    }

    const double yellingToGunFade = std::min(
        static_cast<double>(kYellingToGunCrossFadeDuration),
        std::min(yellingDuration * 0.15, gunDuration * 0.15)
    );

    if (gunElapsed < yellingToGunFade)
    {
        const float alpha = SmoothStep(static_cast<float>(
            gunElapsed / std::max(0.0001, yellingToGunFade)
        ));
        EvaluatePose(
            yellingAnimation,
            yellingDuration * yellingAnimation.GetTicksPerSecond(),
            &gunAnimation,
            gunElapsed * gunAnimation.GetTicksPerSecond(),
            alpha
        );
        return;
    }

    const double sampledGunTime = std::min(gunElapsed, gunDuration);
    EvaluatePose(
        gunAnimation,
        sampledGunTime * gunAnimation.GetTicksPerSecond()
    );
}

float JokerCinematic::SmoothStep(float value) const
{
    value = std::clamp(value, 0.0f, 1.0f);
    // Quintic smootherstep: zero velocity and acceleration at both ends.
    return value * value * value * (value * (value * 6.0f - 15.0f) + 10.0f);
}

glm::vec3 JokerCinematic::RotateLocalOffset(const glm::vec3& offset, float yaw) const
{
    const glm::mat4 rotation = glm::rotate(
        glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f)
    );
    return glm::vec3(rotation * glm::vec4(offset, 0.0f));
}

CinematicCameraPose JokerCinematic::GetAttachedShoulderPose(float yaw) const
{
    CinematicCameraPose pose;
    pose.enabled = true;
    pose.position = batmanStartPosition + RotateLocalOffset(kCameraOffsetLocal, yaw);
    pose.target = batmanStartPosition + RotateLocalOffset(kLookTargetOffsetLocal, yaw);
    pose.fieldOfViewRadians = glm::radians(39.0f);
    return pose;
}

void JokerCinematic::StartDialogueAudio()
{
    if (dialogueAudioStarted)
        return;

    dialogueAudioStarted = true;

#if defined(__APPLE__)
    namespace fs = std::filesystem;
    std::error_code fileError;
    if (!fs::is_regular_file(dialogueAudioPath, fileError) || fileError)
    {
        std::cerr << "[JOKER AUDIO] MP3 not found: " << dialogueAudioPath
                  << "\\nPlace JokerDialogue.mp3 beside the Joker animation FBXs.\\n";
        dialogueAudioFinished = true;
        return;
    }

    pid_t child = -1;
    char* args[] = {
        const_cast<char*>("afplay"),
        const_cast<char*>(dialogueAudioPath.c_str()),
        nullptr
    };
    const int result = posix_spawnp(
        &child, "/usr/bin/afplay", nullptr, nullptr, args, environ
    );
    if (result != 0)
    {
        std::cerr << "[JOKER AUDIO] Could not start afplay: "
                  << std::strerror(result) << std::endl;
        dialogueAudioFinished = true;
        return;
    }

    audioProcessId = static_cast<int>(child);
    std::cout << "[JOKER AUDIO] Dialogue playback started with Talking."
              << std::endl;
#else
    std::cerr << "[JOKER AUDIO] Automatic playback is currently implemented for macOS (afplay)."
              << std::endl;
    dialogueAudioFinished = true;
#endif
}

void JokerCinematic::StartFollowupAudio()
{
    if (followupAudioStarted || !dialogueAudioFinished)
        return;

    followupAudioStarted = true;

#if defined(__APPLE__)
    namespace fs = std::filesystem;
    std::error_code fileError;
    if (!fs::is_regular_file(followupAudioPath, fileError) || fileError)
    {
        std::cerr << "[JOKER AUDIO] Follow-up MP3 not found: "
                  << followupAudioPath
                  << "\nPlace extra.mp3 beside JokerDialogue.mp3 and the Joker animation FBXs.\n";
        followupAudioFinished = true;
        return;
    }

    pid_t child = -1;
    char* args[] = {
        const_cast<char*>("afplay"),
        const_cast<char*>(followupAudioPath.c_str()),
        nullptr
    };
    const int result = posix_spawnp(
        &child, "/usr/bin/afplay", nullptr, nullptr, args, environ
    );
    if (result != 0)
    {
        std::cerr << "[JOKER AUDIO] Could not start follow-up afplay: "
                  << std::strerror(result) << std::endl;
        followupAudioFinished = true;
        return;
    }

    followupAudioProcessId = static_cast<int>(child);
    std::cout << "[JOKER AUDIO] extra.mp3 started after JokerDialogue.mp3 finished."
              << std::endl;
#else
    std::cerr << "[JOKER AUDIO] Automatic follow-up playback is currently implemented for macOS (afplay)."
              << std::endl;
    followupAudioFinished = true;
#endif
}

void JokerCinematic::ReapDialogueAudio()
{
#if defined(__APPLE__)
    if (audioProcessId > 0)
    {
        int status = 0;
        const pid_t child = static_cast<pid_t>(audioProcessId);
        const pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child || (result == -1 && errno == ECHILD))
        {
            audioProcessId = -1;
            dialogueAudioFinished = true;
            std::cout << "[JOKER AUDIO] Original dialogue finished."
                      << std::endl;
        }
    }

    // Start the extra recording only after afplay has confirmed that the
    // original dialogue process has naturally exited. This does not gate,
    // pause, or modify any animation/camera timeline.
    if (dialogueAudioFinished && !followupAudioStarted)
        StartFollowupAudio();

    if (followupAudioProcessId > 0)
    {
        int status = 0;
        const pid_t child = static_cast<pid_t>(followupAudioProcessId);
        const pid_t result = waitpid(child, &status, WNOHANG);
        if (result == child || (result == -1 && errno == ECHILD))
        {
            followupAudioProcessId = -1;
            followupAudioFinished = true;
            std::cout << "[JOKER AUDIO] Follow-up recording finished."
                      << std::endl;
        }
    }
#endif
}

void JokerCinematic::StopDialogueAudio()
{
#if defined(__APPLE__)
    if (followupAudioProcessId > 0)
    {
        const pid_t child = static_cast<pid_t>(followupAudioProcessId);
        kill(child, SIGTERM);
        int status = 0;
        while (waitpid(child, &status, 0) == -1 && errno == EINTR) {}
        followupAudioProcessId = -1;
    }

    if (audioProcessId > 0)
    {
        const pid_t child = static_cast<pid_t>(audioProcessId);
        kill(child, SIGTERM);
        int status = 0;
        while (waitpid(child, &status, 0) == -1 && errno == EINTR) {}
        audioProcessId = -1;
    }
#endif
}

JokerCinematic::~JokerCinematic()
{
    StopDialogueAudio();
}

void JokerCinematic::UpdateBeat()
{
    const float turnStart = kZoomDuration;
    const float turnEnd = kZoomDuration + kTurnDuration;
    const float revealEnd = turnEnd + kRevealHoldDuration;
    const float firstPersonEnd = revealEnd + kFirstPersonTransitionDuration;

    if (elapsed < turnStart)
        currentBeat = Beat::ZoomToBatman;
    else if (elapsed < turnEnd)
        currentBeat = Beat::TurningWithBatman;
    else if (elapsed < revealEnd)
        currentBeat = Beat::JokerRevealHold;
    else if (elapsed < firstPersonEnd)
        currentBeat = Beat::EnteringFirstPerson;
    else
    {
        currentBeat = Beat::JokerCloseUp;
    }
}

bool JokerCinematic::IsValid() const { return valid; }
bool JokerCinematic::IsActive() const { return active; }
bool JokerCinematic::HasStarted() const { return started; }
bool JokerCinematic::HasPlayed() const { return completed; }
bool JokerCinematic::LocksPlayer() const { return active; }
bool JokerCinematic::IsBatmanApproaching() const { return false; }

bool JokerCinematic::ShouldRenderJoker() const
{
    // Render Joker from the beginning of the turn. Keep him visible through
    // the final camera return, then remove him once Batman's original view is
    // fully restored.
    if (!started || elapsed < kZoomDuration)
        return false;

    return !(finalReturnStarted &&
             finalReturnElapsed >= kReturnToBatmanViewDuration);
}

bool JokerCinematic::IsFirstPersonView() const
{
    // Batman remains hidden while the camera is in the close Joker shots.
    // Re-enable him only once the original third-person POV has been restored.
    if (completed)
        return false;

    const float firstPersonSwitchTime =
        kZoomDuration + kTurnDuration + kRevealHoldDuration +
        kFirstPersonTransitionDuration * kFirstPersonSwitchProgress;
    return started && elapsed >= firstPersonSwitchTime;
}

bool JokerCinematic::Start(
    const glm::vec3& batmanPosition,
    float batmanYawRadians
)
{
    const glm::vec3 forward(
        std::sin(batmanYawRadians), 0.0f, std::cos(batmanYawRadians)
    );
    const glm::vec3 target = batmanPosition + glm::vec3(0.0f, 0.92f, 0.0f);
    const float pitch = glm::radians(14.0f);
    const float distance = 4.5f;
    const glm::vec3 cameraPosition =
        target - forward * (distance * std::cos(pitch)) +
        glm::vec3(0.0f, distance * std::sin(pitch), 0.0f);

    return StartWithCamera(
        batmanPosition, batmanYawRadians,
        cameraPosition, target, glm::radians(45.0f)
    );
}

bool JokerCinematic::Start(
    const glm::vec3& batmanPosition,
    float batmanYawRadians,
    const glm::vec3& chairWorldPosition
)
{
    (void)chairWorldPosition;
    return Start(batmanPosition, batmanYawRadians);
}

bool JokerCinematic::Start(
    const glm::vec3& batmanPosition,
    float batmanYawRadians,
    const glm::vec3& cameraPosition,
    const glm::vec3& cameraTarget,
    float fieldOfViewRadians
)
{
    return StartWithCamera(
        batmanPosition,
        batmanYawRadians,
        cameraPosition,
        cameraTarget,
        fieldOfViewRadians
    );
}

bool JokerCinematic::StartWithCamera(
    const glm::vec3& batmanPosition,
    float batmanYawRadians,
    const glm::vec3& cameraPosition,
    const glm::vec3& cameraTarget,
    float fieldOfViewRadians
)
{
    if (!valid || started)
        return false;

    started = true;
    active = true;
    completed = false;
    animationPerformanceStarted = false;
    happyIdleStarted = false;
    continuousCameraPushStarted = false;
    secondYellingStarted = false;
    gunPerformanceStarted = false;
    laughingPerformanceStarted = false;
    elapsed = 0.0f;
    StopDialogueAudio();
    dialogueAudioStarted = false;
    dialogueAudioFinished = false;
    followupAudioStarted = false;
    followupAudioFinished = false;
    finalReturnStarted = false;
    finalReturnElapsed = 0.0f;

    batmanStartPosition = batmanPosition;
    batmanStartYaw = batmanYawRadians;
    startCameraPosition = cameraPosition;
    startCameraTarget = cameraTarget;
    startFieldOfViewRadians = fieldOfViewRadians;

    initialForward = glm::normalize(glm::vec3(
        std::sin(batmanStartYaw), 0.0f, std::cos(batmanStartYaw)
    ));

    // Joker stands still 3.25 units behind Batman's initial facing direction.
    // After the 180-degree turn, this is directly in front of Batman.
    jokerStagePosition = batmanStartPosition - initialForward * kJokerDistance;
    jokerStageYaw = batmanStartYaw;

    // Reset Joker to the neutral idle pose. Talking does not begin until
    // the complete camera move reaches its final upper-body framing.
    EvaluatePose(idleAnimation, 0.0);

    currentBeat = Beat::ZoomToBatman;
    std::cout << "\n[JOKER CINEMATIC] zoom -> attached turn -> Joker reveal -> move through Batman into first person -> face push-in."
              << "\n  Batman and camera use the same yaw every rendered frame."
              << "\n  Joker is rendered during the turn and remains stationary."
              << "\n  Batman stays visible as the camera moves through him; he is hidden only at the first-person handoff."
              << std::endl;
    return true;
}

void JokerCinematic::Update(float deltaTime)
{
    if (!active)
        return;

    const float safeDelta = std::clamp(deltaTime, 0.0f, 0.05f);
    ReapDialogueAudio();

    const AnimationTimeline timeline = BuildAnimationTimeline();
    const double cameraDuration = timeline.cameraDuration;

    double sequenceTimeAfterCamera = 0.0;
    if (timeline.animationValid)
    {
        if (timeline.gunValid)
        {
            sequenceTimeAfterCamera = timeline.laughingValid
                ? timeline.laughingStart + timeline.laughingDuration
                : timeline.gunStart + timeline.gunDuration;
        }
        else
        {
            sequenceTimeAfterCamera = timeline.firstYellingEnd +
                timeline.yellingToIdleFade + 0.50;
        }
    }

    const float sequenceEnd = static_cast<float>(
        cameraDuration + sequenceTimeAfterCamera
    );

    // Keep the animation timeline clamped at its natural end. If extra.mp3 is
    // still playing, the final Laughing pose and completed orbit simply hold;
    // the animation/camera are never paused mid-Gun or mid-orbit.
    elapsed = std::min(elapsed + safeDelta, sequenceEnd);
    UpdateBeat();

    if (elapsed < cameraDuration)
    {
        EvaluatePose(idleAnimation, 0.0);
        return;
    }

    // Original dialogue begins with the first Talking beat, exactly as in the
    // known-good Laughing Camera Orbit build.
    if (!dialogueAudioStarted)
        StartDialogueAudio();

    if (!animationPerformanceStarted)
    {
        animationPerformanceStarted = true;
        std::cout << "\n[JOKER ANIMATION] Final camera position reached. Starting first Talking."
                  << std::endl;
    }

    const double timeSinceCameraStop = elapsed - cameraDuration;
    if (timeline.animationValid && timeline.gunValid)
    {
        if (!happyIdleStarted && timeSinceCameraStop >= timeline.firstYellingEnd)
        {
            happyIdleStarted = true;
            std::cout << "\n[JOKER ANIMATION] First Yelling finished. Blending back to Happy Idle."
                      << std::endl;
        }

        if (!continuousCameraPushStarted &&
            timeSinceCameraStop >= timeline.talkingDuration)
        {
            continuousCameraPushStarted = true;
            std::cout << "\n[JOKER CAMERA] Continuous slow push-in started after the first Talking."
                      << std::endl;
        }

        if (!secondYellingStarted &&
            timeSinceCameraStop >= timeline.secondYellingStart)
        {
            secondYellingStarted = true;
            std::cout << "\n[JOKER ANIMATION] Happy Idle finished its beat. Starting the second Yelling."
                      << std::endl;
        }

        if (!gunPerformanceStarted && timeSinceCameraStop >= timeline.gunStart)
        {
            gunPerformanceStarted = true;
            std::cout << "\n[JOKER CAMERA] Final Gun Motion starting: immediate lower/closer camera drop, then slow Gun-pose zoom."
                      << std::endl;
        }

        if (!laughingPerformanceStarted && timeline.laughingValid &&
            timeSinceCameraStop >= timeline.laughingStart)
        {
            laughingPerformanceStarted = true;
            std::cout << "\n[JOKER ANIMATION] Gun Motion finished. Starting Laughing; camera begins its close orbit around Joker."
                      << std::endl;
        }
    }

    EvaluateJokerAnimation(static_cast<float>(timeSinceCameraStop));

    const bool animationAndOrbitFinished =
        elapsed >= sequenceEnd - 0.0001f;
    const bool allAudioFinished =
        dialogueAudioFinished && followupAudioStarted && followupAudioFinished;

    // The extra recording is launched only after the original dialogue ends.
    // Wait for both the Laughing/orbit timeline and that follow-up recording
    // to finish before returning to Batman's original point of view.
    if (animationAndOrbitFinished && allAudioFinished)
    {
        if (!finalReturnStarted)
        {
            finalReturnStarted = true;
            finalReturnElapsed = 0.0f;
            std::cout << "\n[JOKER CINEMATIC] Laughing, camera orbit, and both audio tracks finished. Returning to Batman's original POV."
                      << std::endl;
        }

        finalReturnElapsed = std::min(
            finalReturnElapsed + safeDelta,
            kReturnToBatmanViewDuration
        );

        if (finalReturnElapsed >= kReturnToBatmanViewDuration - 0.0001f)
        {
            completed = true;
            active = false;
            std::cout << "\n[JOKER CINEMATIC] Original Batman POV restored. Joker hidden; player control returned."
                      << std::endl;
        }
    }
}

glm::vec3 JokerCinematic::GetBatmanPosition() const
{
    return batmanStartPosition;
}

float JokerCinematic::GetBatmanYaw() const
{
    if (!started)
        return batmanStartYaw;

    if (finalReturnStarted)
    {
        const float returnProgress = SmoothStep(
            finalReturnElapsed / kReturnToBatmanViewDuration
        );
        return glm::mix(batmanStartYaw + kPi, batmanStartYaw, returnProgress);
    }

    const float turnProgress = SmoothStep(
        (elapsed - kZoomDuration) / kTurnDuration
    );
    return batmanStartYaw + kPi * turnProgress;
}

glm::vec3 JokerCinematic::GetJokerPosition() const
{
    return jokerStagePosition;
}

float JokerCinematic::GetJokerYaw() const
{
    return jokerStageYaw;
}

glm::mat4 JokerCinematic::GetJokerWorldTransform(
    const glm::mat4& characterTransform,
    const glm::vec3& previewBatmanPosition,
    float previewBatmanYaw
) const
{
    glm::vec3 position = jokerStagePosition;
    float yaw = jokerStageYaw;

    if (!started)
    {
        const glm::vec3 forward(
            std::sin(previewBatmanYaw), 0.0f, std::cos(previewBatmanYaw)
        );
        position = previewBatmanPosition - forward * kJokerDistance;
        yaw = previewBatmanYaw;
    }

    return glm::translate(glm::mat4(1.0f), position) *
           glm::rotate(glm::mat4(1.0f), yaw, glm::vec3(0.0f, 1.0f, 0.0f)) *
           characterTransform;
}

CinematicCameraPose JokerCinematic::GetCameraPose() const
{
    CinematicCameraPose pose;
    if (!started || completed)
        return pose;

    const float turnEnd = kZoomDuration + kTurnDuration;
    const float revealEnd = turnEnd + kRevealHoldDuration;
    const float firstPersonEnd = revealEnd + kFirstPersonTransitionDuration;

    // Beat 1: zoom from the live navigation camera into the medium close-up.
    // The ending pose is exactly the attached shoulder rig's starting pose.
    const CinematicCameraPose shoulderStart = GetAttachedShoulderPose(batmanStartYaw);
    if (elapsed < kZoomDuration)
    {
        const float t = SmoothStep(elapsed / kZoomDuration);
        pose.enabled = true;
        pose.position = glm::mix(startCameraPosition, shoulderStart.position, t);
        pose.target = glm::mix(startCameraTarget, shoulderStart.target, t);
        pose.fieldOfViewRadians = glm::mix(
            startFieldOfViewRadians, shoulderStart.fieldOfViewRadians, t
        );
        return pose;
    }

    // Beat 2: the camera boom and Batman use precisely the same eased yaw.
    if (elapsed < turnEnd)
        return GetAttachedShoulderPose(GetBatmanYaw());

    // Beat 3: hold the over-the-shoulder reveal before moving the camera.
    const float finalBatmanYaw = batmanStartYaw + kPi;
    const CinematicCameraPose revealPose = GetAttachedShoulderPose(finalBatmanYaw);
    if (elapsed < revealEnd)
        return revealPose;

    // Batman's first-person eye point is expressed in his own local space and
    // rotated by the same final yaw as his model. The camera moves from the
    // rear shoulder position toward this point, passing through the Batman
    // model. Batman remains rendered until the camera is almost at the eyes;
    // IsFirstPersonView() then performs the visual handoff to the player's POV.
    const glm::vec3 up(0.0f, 1.0f, 0.0f);
    const glm::vec3 jokerFaceTarget = jokerStagePosition + up * kJokerShotTargetHeight;
    const glm::vec3 eyePosition = batmanStartPosition + RotateLocalOffset(
        glm::vec3(0.0f, 1.66f, 0.10f), finalBatmanYaw
    );
    // While moving through Batman, smoothly lift the aim from the reveal
    // framing to Joker's face so he stays the destination of the shot.
    const glm::vec3 eyeTarget = jokerFaceTarget;

    if (elapsed < firstPersonEnd)
    {
        const float t = SmoothStep(
            (elapsed - revealEnd) / kFirstPersonTransitionDuration
        );
        pose.enabled = true;
        pose.position = glm::mix(revealPose.position, eyePosition, t);
        pose.target = glm::mix(revealPose.target, eyeTarget, t);
        pose.fieldOfViewRadians = revealPose.fieldOfViewRadians;
        return pose;
    }

    // Beat 4: now in first person, continue forward toward Joker. This is one
    // continuous camera move from Batman's eye point to Joker's face: position,
    // target and FOV all ease together, with no cut at the POV handoff.
    const glm::vec3 closeCamera =
        jokerFaceTarget + initialForward * kJokerFaceCameraDistance;
    const float zoomProgress = SmoothStep(
        (elapsed - firstPersonEnd) / kFaceZoomDuration
    );

    pose.enabled = true;
    pose.position = glm::mix(eyePosition, closeCamera, zoomProgress);
    pose.target = glm::mix(eyeTarget, jokerFaceTarget, zoomProgress);
    pose.fieldOfViewRadians = glm::mix(
        revealPose.fieldOfViewRadians,
        glm::radians(kJokerFinalFieldOfViewDegrees),
        zoomProgress
    );

    // Start the continuous dolly immediately after the FIRST Talking clip ends.
    // It runs at the same constant pace through both performance cycles and
    // the Happy Idle beat, stopping exactly when the final Gun clip begins.
    if (animationSequenceValid)
    {
        const AnimationTimeline timeline = BuildAnimationTimeline();
        if (timeline.animationValid && timeline.gunValid)
        {
            const float talkingEndElapsed = static_cast<float>(
                timeline.cameraDuration + timeline.talkingDuration
            );
            const float gunStartElapsed = static_cast<float>(
                timeline.cameraDuration + timeline.gunStart
            );
            const float pushElapsed = std::clamp(
                elapsed - talkingEndElapsed,
                0.0f,
                std::max(0.0f, gunStartElapsed - talkingEndElapsed)
            );
            const float fullSpeedPush =
                kYellingCameraPushIn / kYellingCameraPushDuration;
            const float referencePushDistance = fullSpeedPush *
                static_cast<float>(timeline.referenceCameraPushDuration);
            const float actualPushDuration = std::max(
                0.0f, gunStartElapsed - talkingEndElapsed
            );
            const float pushProgress = actualPushDuration > 0.0001f
                ? std::clamp(pushElapsed / actualPushDuration, 0.0f, 1.0f)
                : 1.0f;
            // Keep the dolly continuous from the end of Talking until Gun,
            // but preserve the same total travel as the known-good original
            // sequence. The added second Yelling therefore cannot push the
            // camera closer just because the timeline is longer.
            pose.position -= initialForward *
                (referencePushDistance * pushProgress);

            // Preserve the same one-frame camera drop exactly when final Gun
            // Motion begins. The following gentle zoom continues over the Gun clip.
            if (elapsed >= gunStartElapsed)
            {
                pose.position -= initialForward * kGunStartCameraForwardDrop;
                pose.position.y -= kGunStartCameraLowering;
                pose.target.y -= kGunStartTargetLowering;
                pose.position.y += kGunStartCameraLift;
                pose.target.y += kGunStartCameraLift;
                pose.fieldOfViewRadians =
                    glm::radians(kGunStartFinalFieldOfViewDegrees);

                const float gunDuration = static_cast<float>(timeline.gunDuration);
                const float gunElapsed = std::clamp(
                    elapsed - gunStartElapsed,
                    0.0f,
                    std::max(0.0f, gunDuration)
                );
                const float gunProgress = gunDuration > 0.0f
                    ? SmoothStep(gunElapsed / gunDuration)
                    : 1.0f;
                pose.position -= initialForward *
                    (kGunAnimationCameraPushIn * gunProgress);
                pose.fieldOfViewRadians = glm::mix(
                    pose.fieldOfViewRadians,
                    glm::radians(kGunAnimationFinalFieldOfViewDegrees),
                    gunProgress
                );
            }
        }
        else if (timeline.animationValid)
        {
            // Safe fallback if Gun Motion is unavailable: keep the earlier
            // first-Yelling camera push, without inventing a Gun-start reframe.
            const float yellingStartElapsed = static_cast<float>(
                timeline.cameraDuration + timeline.firstYellingStart
            );
            const float pushProgress = SmoothStep(
                (elapsed - yellingStartElapsed) / kYellingCameraPushDuration
            );
            pose.position -= initialForward *
                (kYellingCameraPushIn * pushProgress);
        }
    }

    // Final beat: after Gun Motion has completely finished, ease from the
    // existing Gun close-up into a safe close-up orbit around Joker. The first
    // orbit frame is blended from the exact Gun-end camera pose, so the new
    // shot does not introduce a camera cut or jump inside the model.
    if (animationSequenceValid)
    {
        const AnimationTimeline timeline = BuildAnimationTimeline();
        if (timeline.gunValid && timeline.laughingValid)
        {
            const float laughingStartElapsed = static_cast<float>(
                timeline.cameraDuration + timeline.laughingStart
            );
            if (elapsed >= laughingStartElapsed)
            {
                const float laughingElapsed = elapsed - laughingStartElapsed;
                const float introProgress = SmoothStep(
                    laughingElapsed / kLaughOrbitIntroDuration
                );

                const glm::vec3 up(0.0f, 1.0f, 0.0f);
                const glm::vec3 orbitCenter = jokerStagePosition +
                    up * kLaughOrbitTargetHeight;
                const float orbitDuration = std::max(
                    0.001f,
                    static_cast<float>(timeline.laughingDuration) -
                        kLaughOrbitIntroDuration
                );
                const float orbitProgress = std::clamp(
                    (laughingElapsed - kLaughOrbitIntroDuration) / orbitDuration,
                    0.0f,
                    1.0f
                );
                // Let a small part of the orbit happen during the camera's
                // pull-back/reframe, so the pan begins as soon as Laughing
                // starts instead of pausing for the intro transition.
                const float totalOrbitProgress =
                    0.04f * introProgress +
                    0.96f * SmoothStep(orbitProgress);
                const float orbitAngle = 2.0f * kPi * totalOrbitProgress;
                const glm::mat4 orbitRotation = glm::rotate(
                    glm::mat4(1.0f), orbitAngle, up
                );
                const glm::vec3 orbitDirection = glm::vec3(
                    orbitRotation * glm::vec4(initialForward, 0.0f)
                );
                const glm::vec3 orbitPosition = orbitCenter +
                    orbitDirection * kLaughOrbitCameraRadius +
                    up * kLaughOrbitCameraHeightOffset;

                // pose still represents the clamped final Gun camera pose
                // throughout the Laughing beat, giving us a stable transition
                // origin for every frame during this interpolation.
                pose.position = glm::mix(
                    pose.position, orbitPosition, introProgress
                );
                pose.target = glm::mix(
                    pose.target, orbitCenter, introProgress
                );
                pose.fieldOfViewRadians = glm::mix(
                    pose.fieldOfViewRadians,
                    glm::radians(kLaughOrbitFieldOfViewDegrees),
                    introProgress
                );

                // Once the intro is complete, the camera travels one full
                // circle around the stationary Joker while always aiming at
                // the same upper-body / face-centre target.
                if (laughingElapsed >= kLaughOrbitIntroDuration)
                {
                    pose.position = orbitPosition;
                    pose.target = orbitCenter;
                    pose.fieldOfViewRadians =
                        glm::radians(kLaughOrbitFieldOfViewDegrees);
                }
            }
        }
    }

    // Final shot: after the animation/orbit AND the sequential extra audio have
    // both finished, smoothly return to the exact camera position, target, and
    // field of view captured at the beginning of the cinematic. On completion,
    // GetCameraPose() becomes disabled so main.cpp resumes its normal camera.
    if (finalReturnStarted)
    {
        const float returnProgress = SmoothStep(
            finalReturnElapsed / kReturnToBatmanViewDuration
        );
        pose.position = glm::mix(
            pose.position, startCameraPosition, returnProgress
        );
        pose.target = glm::mix(
            pose.target, startCameraTarget, returnProgress
        );
        pose.fieldOfViewRadians = glm::mix(
            pose.fieldOfViewRadians, startFieldOfViewRadians, returnProgress
        );
    }

    return pose;
}

JokerCinematic::Beat JokerCinematic::GetCurrentBeat() const
{
    return currentBeat;
}

const std::string& JokerCinematic::GetCurrentDialogue() const
{
    return kNoDialogue;
}

Model& JokerCinematic::GetModel()
{
    return jokerModel;
}

const std::vector<glm::mat4>& JokerCinematic::GetBoneMatrices() const
{
    return jokerBoneMatrices;
}
