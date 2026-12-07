#include "JokerCinematic.h"

#include <algorithm>
#include <cmath>
#include <iostream>

namespace
{
    const std::string kNoDialogue;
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
      idleAnimator(jokerModel, idleAnimation)
{
    (void)animationsDirectory; // This camera pass intentionally uses no Joker motion clips.

    valid =
        !jokerModel.meshes.empty() &&
        !jokerModel.boneInfo.empty() &&
        idleAnimation.IsValid();

    if (valid)
    {
        std::cout << "\n========== JOKER TURN REVEAL READY =========="
                  << "\nModel meshes: " << jokerModel.meshes.size()
                  << "\nWeighted bones: " << jokerModel.boneInfo.size()
                  << "\nJoker motion: frozen at the first Happy Idle pose"
                  << "\nCamera: Batman-attached shoulder rig"
                  << "\nSequence: zoom -> follow turn -> Joker reveal -> smooth face push-in"
                  << "\n============================================="
                  << std::endl;
    }
    else
    {
        std::cerr << "JOKER CINEMATIC INITIALIZATION FAILED. Check Happy Idle.fbx and its model path.\n";
    }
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

void JokerCinematic::UpdateBeat()
{
    const float turnStart = kZoomDuration;
    const float turnEnd = kZoomDuration + kTurnDuration;
    const float revealEnd = turnEnd + kRevealHoldDuration;
    const float firstPersonEnd = revealEnd + kFirstPersonTransitionDuration;
    const float faceZoomEnd = firstPersonEnd + kFaceZoomDuration;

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
        completed = elapsed >= faceZoomEnd;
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
    // Render Joker from the beginning of the turn. He is physically staged
    // behind Batman and starts outside the view; he enters the frame naturally
    // as the attached camera rig rotates around with Batman.
    return started && elapsed >= kZoomDuration;
}

bool JokerCinematic::IsFirstPersonView() const
{
    // Batman remains visible as the camera pushes off the shoulder and moves
    // through his back/head toward his eyes. Hide him only at the very end of
    // that move, when the camera has effectively reached first-person view.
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
    elapsed = 0.0f;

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

    // Keep Joker in a neutral standing pose: BakedAnimator was initialized at
    // time zero by its constructor. Reset once, then never advance its clock.
    idleAnimator.Reset();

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
    const float totalDuration =
        kZoomDuration + kTurnDuration + kRevealHoldDuration +
        kFirstPersonTransitionDuration + kFaceZoomDuration;
    elapsed = std::min(elapsed + safeDelta, totalDuration);
    UpdateBeat();

    // Intentionally do not update idleAnimator here. Joker remains in the
    // first standing pose for the whole reveal; no waving, walking or talking.
}

glm::vec3 JokerCinematic::GetBatmanPosition() const
{
    return batmanStartPosition;
}

float JokerCinematic::GetBatmanYaw() const
{
    if (!started)
        return batmanStartYaw;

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
    if (!started)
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
    const glm::vec3 jokerFaceTarget = jokerStagePosition + up * kJokerFaceHeight;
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
        glm::radians(24.5f),
        zoomProgress
    );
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
    return idleAnimator.GetFinalBoneMatrices();
}
