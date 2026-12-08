#ifndef JOKER_CINEMATIC_H
#define JOKER_CINEMATIC_H

#include "model.h"
#include "animation.h"
#include "AudioManager.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include <string>
#include <vector>

struct CinematicCameraPose
{
    bool enabled = false;
    glm::vec3 position{0.0f};
    glm::vec3 target{0.0f};
    float fieldOfViewRadians = glm::radians(45.0f);
};

// Cinematic sequence:
// 1) zoom to Batman's upper-back / head / cape framing;
// 2) the camera boom is rigidly attached to Batman's yaw and rotates with him;
// 3) Joker is rendered during the turn and naturally enters the shot;
// 4) hold the over-the-shoulder reveal briefly;
// 5) move through Batman into his first-person eye position;
// 6) continue the push-in from first person toward Joker's face.
class JokerCinematic
{
public:
    enum class Beat
    {
        Inactive,
        ZoomToBatman,
        TurningWithBatman,
        JokerRevealHold,
        EnteringFirstPerson,
        JokerCloseUp
    };

private:
    AudioManager& audioManager;

    Model jokerModel;
    AnimationClip idleAnimation;
    AnimationClip talkingAnimation;
    AnimationClip yellingAnimation;
    AnimationClip gunAnimation;
    AnimationClip laughingAnimation;
    std::vector<glm::mat4> jokerBoneMatrices;

    bool valid = false;
    bool animationSequenceValid = false;
    bool gunSequenceValid = false;
    bool animationPerformanceStarted = false;
    bool happyIdleStarted = false;
    bool continuousCameraPushStarted = false;
    bool secondYellingStarted = false;
    bool gunPerformanceStarted = false;
    bool laughingPerformanceStarted = false;
    std::string dialogueAudioPath;
    std::string followupAudioPath;
    bool dialogueAudioStarted = false;
    bool dialogueAudioFinished = false;
    bool followupAudioStarted = false;
    bool followupAudioFinished = false;
    bool finalReturnStarted = false;
    float finalReturnElapsed = 0.0f;
    bool started = false;
    bool active = false;
    bool completed = false;
    Beat currentBeat = Beat::Inactive;

    unsigned int idleMatchedChannels = 0;
    unsigned int talkingMatchedChannels = 0;
    unsigned int yellingMatchedChannels = 0;
    unsigned int gunMatchedChannels = 0;
    unsigned int laughingMatchedChannels = 0;

    float elapsed = 0.0f;
    float batmanStartYaw = 0.0f;
    glm::vec3 batmanStartPosition{0.0f};
    glm::vec3 initialForward{0.0f, 0.0f, 1.0f};
    glm::vec3 jokerStagePosition{0.0f};
    float jokerStageYaw = 0.0f;

    glm::vec3 startCameraPosition{0.0f};
    glm::vec3 startCameraTarget{0.0f};
    float startFieldOfViewRadians = glm::radians(45.0f);

    static constexpr float kPi = 3.14159265358979323846f;
    static constexpr float kZoomDuration = 0.90f;
    static constexpr float kTurnDuration = 2.10f;
    static constexpr float kRevealHoldDuration = 0.45f;
    // Move the camera from the shoulder rig through Batman to his eye point.
    // Batman remains rendered until the camera is almost at that point.
    static constexpr float kFirstPersonTransitionDuration = 0.78f;
    static constexpr float kFirstPersonSwitchProgress = 0.92f;
    static constexpr float kFaceZoomDuration = 1.40f;
    static constexpr float kJokerDistance = 3.25f;
    static constexpr float kJokerFaceHeight = 1.69f;

    // Final medium close-up: keep Joker's head and upper torso visible.
    // Only the endpoint of the final camera move changes; Batman's shoulder rig,
    // synchronized turn, and first-person handoff remain unchanged.
    static constexpr float kJokerShotTargetHeight = 1.35f;
    static constexpr float kJokerFaceCameraDistance = 2.50f;
    static constexpr float kJokerFinalFieldOfViewDegrees = 40.0f;

    // Calibrates the total pre-Gun camera dolly to the known-good original
    // sequence: 0.15 world units over 1.60 seconds. When the second Yelling
    // extends the timeline, that same total travel is spread across the longer
    // interval so it cannot accumulate extra forward distance.
    static constexpr float kYellingCameraPushIn = 0.15f;
    static constexpr float kYellingCameraPushDuration = 1.60f;

    // Crossfade back to Happy Idle before its short beat ahead of the
    // second Yelling performance.
    static constexpr float kYellingToIdleCrossFadeDuration = 0.25f;

    // Immediate, one-time reframe on the exact frame Gun Motion starts.
    // These are NOT eased during Happy Idle; after this drop the camera locks.
    static constexpr float kGunStartCameraForwardDrop = 0.42f;
    static constexpr float kGunStartCameraLowering = 0.28f;
    static constexpr float kGunStartTargetLowering = 0.38f;
    // Raise the entire final camera rig slightly to keep the top of Joker's head inside the Gun-pose frame.
    static constexpr float kGunStartCameraLift = 0.18f;
    static constexpr float kGunStartFinalFieldOfViewDegrees = 37.5f;
    // After the first Yelling -> Happy Idle transition, let Happy Idle play
    // briefly before the second Yelling, which leads directly into Gun Motion.
    static constexpr float kHappyIdleBeforeSecondYellingDuration = 1.60f;
    static constexpr float kYellingToGunCrossFadeDuration = 0.25f;

    // After the immediate Gun-start reframe, keep a gentle dolly-in running
    // for the full Gun animation. This is deliberately modest to preserve
    // the full-head framing established at the start of the pose.
    static constexpr float kGunAnimationCameraPushIn = 0.24f;
    static constexpr float kGunAnimationFinalFieldOfViewDegrees = 36.5f;

    // Final beat: blend from the completed Gun pose into the supplied Laughing
    // clip, then make one smooth 360-degree orbit while keeping Joker centered.
    static constexpr float kGunToLaughCrossFadeDuration = 0.30f;
    static constexpr float kLaughOrbitIntroDuration = 0.65f;
    static constexpr float kLaughOrbitTargetHeight = 1.58f;
    static constexpr float kLaughOrbitCameraRadius = 2.35f;
    static constexpr float kLaughOrbitCameraHeightOffset = 0.08f;
    static constexpr float kLaughOrbitFieldOfViewDegrees = 36.5f;

    // Once both the Laughing animation and the follow-up recording have
    // finished, smoothly return to the exact camera pose captured when the
    // cinematic started. Batman's yaw is restored over the same interval.
    static constexpr float kReturnToBatmanViewDuration = 1.80f;

    struct AnimationTimeline
    {
        double cameraDuration = 0.0;
        double talkingDuration = 0.0;
        double yellingDuration = 0.0;
        double idleDuration = 0.0;
        double gunDuration = 0.0;
        double laughingDuration = 0.0;

        double firstYellingStart = 0.0;
        double firstYellingEnd = 0.0;
        double yellingToIdleFade = 0.0;
        double secondYellingStart = 0.0;
        double idleToSecondYellingFade = 0.0;
        double secondYellingEnd = 0.0;
        double gunStart = 0.0;
        double laughingStart = 0.0;

        // Total pre-Gun camera travel used by the original single-Yelling
        // sequence. The second Yelling stretches this same travel over a
        // longer interval instead of adding another full-speed push-in.
        double referenceCameraPushDuration = 0.0;

        bool animationValid = false;
        bool gunValid = false;
        bool laughingValid = false;
    };

    AnimationTimeline BuildAnimationTimeline() const;

    // This is a third-person shoulder rig, not an eye-position camera.
    // Both offsets are in Batman's local coordinates and are rotated by the
    // exact same yaw used to build Batman's world transform in main.cpp.
    static const glm::vec3 kCameraOffsetLocal;
    static const glm::vec3 kLookTargetOffsetLocal;

    void UpdateBeat();
    void StartDialogueAudio();
    void StartFollowupAudio();
    void StopDialogueAudio();
    void ReapDialogueAudio();
    float SmoothStep(float value) const;
    glm::vec3 RotateLocalOffset(const glm::vec3& offset, float yaw) const;
    CinematicCameraPose GetAttachedShoulderPose(float yaw) const;

    static unsigned int CountMatchedChannels(
        const SkeletonNode& node,
        const AnimationClip& clip
    );

    static void DecomposeTransform(
        const glm::mat4& matrix,
        glm::vec3& position,
        glm::quat& rotation,
        glm::vec3& scale
    );

    static glm::mat4 ComposeTransform(
        const glm::vec3& position,
        const glm::quat& rotation,
        const glm::vec3& scale
    );

    static glm::mat4 SampleLocalTransform(
        const SkeletonNode& node,
        const AnimationClip& clip,
        double animationTime
    );

    void CalculatePoseNode(
        const SkeletonNode& node,
        const glm::mat4& parentGlobal,
        const AnimationClip& firstClip,
        double firstTime,
        const AnimationClip* secondClip,
        double secondTime,
        float blend
    );

    void EvaluatePose(
        const AnimationClip& firstClip,
        double firstTime,
        const AnimationClip* secondClip = nullptr,
        double secondTime = 0.0,
        float blend = 0.0f
    );

    void EvaluateJokerAnimation(float timeSinceReveal);

    bool StartWithCamera(
        const glm::vec3& batmanPosition,
        float batmanYawRadians,
        const glm::vec3& cameraPosition,
        const glm::vec3& cameraTarget,
        float fieldOfViewRadians
    );

public:
    JokerCinematic(
        const std::string& modelPath,
        const std::string& animationsDirectory,
        AudioManager& audioManager
    );
    ~JokerCinematic();

    bool IsValid() const;
    bool IsActive() const;
    bool HasStarted() const;
    bool HasPlayed() const;
    bool LocksPlayer() const;
    bool IsBatmanApproaching() const;
    bool ShouldRenderJoker() const;
    bool IsFirstPersonView() const;

    bool Start(const glm::vec3& batmanPosition, float batmanYawRadians);
    bool Start(
        const glm::vec3& batmanPosition,
        float batmanYawRadians,
        const glm::vec3& chairWorldPosition
    );
    bool Start(
        const glm::vec3& batmanPosition,
        float batmanYawRadians,
        const glm::vec3& cameraPosition,
        const glm::vec3& cameraTarget,
        float fieldOfViewRadians
    );

    void Update(float deltaTime);

    glm::vec3 GetBatmanPosition() const;
    float GetBatmanYaw() const;
    glm::vec3 GetJokerPosition() const;
    float GetJokerYaw() const;

    glm::mat4 GetJokerWorldTransform(
        const glm::mat4& characterTransform,
        const glm::vec3& previewBatmanPosition,
        float previewBatmanYaw
    ) const;

    CinematicCameraPose GetCameraPose() const;
    Beat GetCurrentBeat() const;
    const std::string& GetCurrentDialogue() const;

    Model& GetModel();
    const std::vector<glm::mat4>& GetBoneMatrices() const;
};

#endif // JOKER_CINEMATIC_H
