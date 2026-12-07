#ifndef JOKER_CINEMATIC_H
#define JOKER_CINEMATIC_H

#include "model.h"
#include "animation.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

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
    Model jokerModel;
    AnimationClip idleAnimation;
    BakedAnimator idleAnimator;

    bool valid = false;
    bool started = false;
    bool active = false;
    bool completed = false;
    Beat currentBeat = Beat::Inactive;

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
    static constexpr float kJokerFaceCameraDistance = 0.78f;

    // This is a third-person shoulder rig, not an eye-position camera.
    // Both offsets are in Batman's local coordinates and are rotated by the
    // exact same yaw used to build Batman's world transform in main.cpp.
    static const glm::vec3 kCameraOffsetLocal;
    static const glm::vec3 kLookTargetOffsetLocal;

    void UpdateBeat();
    float SmoothStep(float value) const;
    glm::vec3 RotateLocalOffset(const glm::vec3& offset, float yaw) const;
    CinematicCameraPose GetAttachedShoulderPose(float yaw) const;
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
        const std::string& animationsDirectory
    );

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
