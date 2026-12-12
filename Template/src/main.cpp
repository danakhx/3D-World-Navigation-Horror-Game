#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <algorithm>
#include <cfloat>
#include <cmath>
#include <iostream>
#include <string>
#include <vector>
#include "AudioManager.h"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include "CameraControls.h"
#include "shader.h"
#include "model.h"
#include "animation.h"
#include "JokerCinematic.h"
#include "scene.h"
#include "scene2.h"
// Dear ImGui
#include "imgui.h"
#include "backends/imgui_impl_glfw.h"
#include "backends/imgui_impl_opengl3.h"

namespace
{
    float gCameraDistance = 4.5f;
    // Orthographic views use projection size for zoom, not camera distance.
    // A larger zoom value makes the visible area smaller.
    float gOrthographicZoom = 1.0f;
    bool gOrthographicCameraActive = false;
    constexpr float kTargetCharacterHeight = 1.85f;

    void ScrollCallback(GLFWwindow*, double, double yOffset)
    {
        // Do not zoom the 3D scene when the mouse is interacting with ImGui.
        if (ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse)
            return;

        if (gOrthographicCameraActive)
        {
            // Scroll up = zoom in; scroll down = zoom out.
            gOrthographicZoom = std::clamp(
                gOrthographicZoom * std::pow(1.18f, static_cast<float>(yOffset)),
                0.50f,
                10.0f
            );
        }
        else
        {
            // Preserve the existing perspective-camera zoom.
            gCameraDistance = std::clamp(
                gCameraDistance - static_cast<float>(yOffset) * 0.25f,
                2.0f,
                8.0f
            );
        }
    }

    void FramebufferSizeCallback(GLFWwindow*, int width, int height)
    {
        glViewport(0, 0, width, height);
    }

    glm::mat4 BuildCharacterTransform(const Model& character)
    {
        if (!character.hasBounds)
            return glm::mat4(1.0f);

        const glm::vec3 extent = character.boundsMax - character.boundsMin;
        glm::mat4 axisCorrection(1.0f);

        // Mixamo FBX is normally Y-up. If the imported vertex bounds show
        // another axis is clearly the height axis, rotate that axis to Y-up.
        if (extent.z > extent.y * 1.05f && extent.z > extent.x)
        {
            axisCorrection = glm::rotate(
                glm::mat4(1.0f), glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)
            );
            std::cout << "Detected Z-up geometry; applying Z-up to Y-up conversion.\n";
        }
        else if (extent.x > extent.y * 1.05f && extent.x > extent.z)
        {
            axisCorrection = glm::rotate(
                glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(0.0f, 0.0f, 1.0f)
            );
            std::cout << "Detected X-up geometry; applying X-up to Y-up conversion.\n";
        }
        else
        {
            std::cout << "Detected Y-up geometry; no axis conversion needed.\n";
        }

        glm::vec3 correctedMin(FLT_MAX);
        glm::vec3 correctedMax(-FLT_MAX);

        for (int x = 0; x < 2; ++x)
        for (int y = 0; y < 2; ++y)
        for (int z = 0; z < 2; ++z)
        {
            const glm::vec3 corner(
                x ? character.boundsMax.x : character.boundsMin.x,
                y ? character.boundsMax.y : character.boundsMin.y,
                z ? character.boundsMax.z : character.boundsMin.z
            );
            const glm::vec3 corrected = glm::vec3(axisCorrection * glm::vec4(corner, 1.0f));
            correctedMin = glm::min(correctedMin, corrected);
            correctedMax = glm::max(correctedMax, corrected);
        }

        const glm::vec3 correctedSize = correctedMax - correctedMin;
        if (correctedSize.y <= 0.0001f)
        {
            std::cerr << "WARNING: Character bounds have no usable height; using unit scale.\n";
            return axisCorrection;
        }

        const float scale = kTargetCharacterHeight / correctedSize.y;
        const glm::vec3 center = (correctedMin + correctedMax) * 0.5f;
        const float liftToGround = (center.y - correctedMin.y) * scale;

        std::cout << "Character auto-scale: " << scale
                  << " | target height: " << kTargetCharacterHeight
                  << " | imported dimensions: "
                  << extent.x << ", " << extent.y << ", " << extent.z
                  << std::endl;

        return glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, liftToGround, 0.0f)) *
               glm::scale(glm::mat4(1.0f), glm::vec3(scale)) *
               glm::translate(glm::mat4(1.0f), -center) *
               axisCorrection;
    }
}
using namespace glm;
int main()
{
    if (!glfwInit())
    {
        std::cerr << "Failed to initialize GLFW.\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1200, 800, "Asylum Horror - Batman Player Movement", nullptr, nullptr);
    if (!window)
    {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, FramebufferSizeCallback);
    glfwSetScrollCallback(window, ScrollCallback);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress)))
    {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    int framebufferWidth = 0;
    int framebufferHeight = 0;
    glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
    glViewport(0, 0, framebufferWidth, framebufferHeight);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);
    glfwSwapInterval(1);

    Shader shader(
        RESOURCES_DIR "model.vert",
        RESOURCES_DIR "model.frag"
    );

    const std::string characterPath =
        RESOURCES_DIR "models/batman_legendary/source/Batman_Standing_Idle.fbx";

    Model batman(characterPath);
    const std::string walkingPath =
        RESOURCES_DIR "models/batman_legendary/animations/Walking.fbx";

    AnimationClip standingIdle(characterPath, "mixamo.com");
    AnimationClip walkingAnimation(walkingPath, "mixamo.com");

    if (batman.meshes.empty() || batman.boneInfo.empty() || !standingIdle.IsValid())
    {
        std::cerr << "\nBATMAN SETUP FAILED. Check the model/animation import messages above.\n";
        std::cerr << "Expected model: " << characterPath << "\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    if (!walkingAnimation.IsValid())
    {
        std::cerr << "\nWARNING: Walking clip could not be loaded. "
                     "Batman will still run the Standing Idle animation.\n"
                  << "Expected walking clip: " << walkingPath << "\n";
    }

    BlendedAnimator animator(batman, standingIdle, walkingAnimation);
    const glm::mat4 characterTransform = BuildCharacterTransform(batman);
    AudioManager audioManager;
    if (!audioManager.Initialize())
    {
    std::cout << "Audio will be unavailable." << std::endl;
    }
    // Joker character and idle animation.
    const std::string jokerPath =
        RESOURCES_DIR "models/joker/source/Happy Idle.fbx";
    const std::string jokerAnimationsPath =
        RESOURCES_DIR "models/joker/animations/";


    JokerCinematic joker(jokerPath, jokerAnimationsPath, audioManager);
    const glm::mat4 jokerCharacterTransform =
    joker.IsValid()
        ? BuildCharacterTransform(joker.GetModel())
        : glm::mat4(1.0f);

    if (!joker.IsValid())
    {
        std::cerr << "JOKER SETUP FAILED. Check the FBX import messages above.\n";
    }

    // Separate Room 1 Male Laying Pose model.
    const std::string layingPosePath =RESOURCES_DIR "models/joker/source/Male_Laying_Pose.fbx";

    Model layingPoseModel(layingPosePath);

    // Load the animation data from the same FBX.
    // An empty animation name selects the first available animation.
    AnimationClip layingPoseClip(layingPosePath, "");

    // Print information so we can verify the imported model.
    std::cout << "\n========== ROOM 1 LAYING POSE CHECK =========="
            << "\nModel path: " << layingPosePath
            << "\nLoaded meshes: " << layingPoseModel.meshes.size()
            << "\nWeighted bones: " << layingPoseModel.boneInfo.size()
            << "\nAnimation valid: "
            << (layingPoseClip.IsValid() ? "YES" : "NO")
            << "\nAnimation name: "
            << (layingPoseClip.IsValid()
                ? layingPoseClip.GetName()
                : "Unavailable")
            << "\nAnimation channels: " << layingPoseClip.GetChannelCount()
            << "\nAnimation duration: "
            << layingPoseClip.GetDurationSeconds() << " seconds"
            << "\n==============================================="
            << std::endl;
            // Calculate the initial lying pose and keep it there.
            BakedAnimator layingPoseAnimator(layingPoseModel, layingPoseClip);

            //keda odam el bab// Scale the character consistently with the existing Joker model.
            const glm::mat4 layingPoseCharacterTransform =
                BuildCharacterTransform(layingPoseModel);

            // Position the figure 1.2 units in front of Room 1's door.
            const glm::vec3 layingPosePosition(4.49f, 0.0f, 1.4f);

            const glm::mat4 layingPoseWorldTransform = glm::translate(glm::mat4(1.0f), layingPosePosition) *
            glm::rotate(glm::mat4(1.0f),glm::radians(-90.0f),glm::vec3(0.0f, 1.0f, 0.0f)) *layingPoseCharacterTransform;
            const std::string layingPoseVoicePath = RESOURCES_DIR "models/joker/animations/LayingPoseVoice.mp3";

    Scene1 scene1;
    Scene2 scene2;
    int currentScene=1;
    // Bone matrices use texture unit 2. Units 0 and 1 are reserved for the
    // diffuse and emissive 2D textures used by each material.
    GLuint boneBuffer = 0;
    GLuint boneTexture = 0;
    GLuint jokerBoneBuffer = 0;
    GLuint jokerBoneTexture = 0;
    //el oda horo
    GLuint layingPoseBoneBuffer = 0;
    GLuint layingPoseBoneTexture = 0;

    const auto& initialMatrices = animator.GetFinalBoneMatrices();
    const GLsizeiptr boneBufferBytes = static_cast<GLsizeiptr>(
        initialMatrices.size() * sizeof(glm::mat4)
    );

    glGenBuffers(1, &boneBuffer);
    glBindBuffer(GL_TEXTURE_BUFFER, boneBuffer);
    glBufferData(
        GL_TEXTURE_BUFFER,
        boneBufferBytes,
        initialMatrices.data(),
        GL_DYNAMIC_DRAW
    );

    glGenTextures(1, &boneTexture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
    glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, boneBuffer);
    glActiveTexture(GL_TEXTURE0);
    glBindBuffer(GL_TEXTURE_BUFFER, 0);
    if (joker.IsValid()) //da el joker buffer
    {
        const auto& initialJokerMatrices = joker.GetBoneMatrices();
        const GLsizeiptr jokerBufferBytes = static_cast<GLsizeiptr>(
            initialJokerMatrices.size() * sizeof(glm::mat4)
        );

        glGenBuffers(1, &jokerBoneBuffer);
        glBindBuffer(GL_TEXTURE_BUFFER, jokerBoneBuffer);

        glBufferData(
            GL_TEXTURE_BUFFER,
            jokerBufferBytes,
            initialJokerMatrices.data(),
            GL_DYNAMIC_DRAW
        );

        glGenTextures(1, &jokerBoneTexture);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, jokerBoneTexture);

        glTexBuffer(
            GL_TEXTURE_BUFFER,
            GL_RGBA32F,
            jokerBoneBuffer
        );

        glActiveTexture(GL_TEXTURE0);
        glBindBuffer(GL_TEXTURE_BUFFER, 0);
    }

        // Create a separate GPU buffer for the Room 1 laying pose.
    const auto& initialLayingPoseMatrices =
        layingPoseAnimator.GetFinalBoneMatrices();

    if (!initialLayingPoseMatrices.empty())
    {
        const GLsizeiptr layingPoseBufferBytes =
            static_cast<GLsizeiptr>(
                initialLayingPoseMatrices.size() * sizeof(glm::mat4)
            );

        glGenBuffers(1, &layingPoseBoneBuffer);
        glBindBuffer(GL_TEXTURE_BUFFER, layingPoseBoneBuffer);

        glBufferData(
            GL_TEXTURE_BUFFER,
            layingPoseBufferBytes,
            initialLayingPoseMatrices.data(),
            GL_STATIC_DRAW
        );

        glGenTextures(1, &layingPoseBoneTexture);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, layingPoseBoneTexture);

        glTexBuffer(
            GL_TEXTURE_BUFFER,
            GL_RGBA32F,
            layingPoseBoneBuffer
        );

        glActiveTexture(GL_TEXTURE0);
        glBindBuffer(GL_TEXTURE_BUFFER, 0);

        std::cout << "\nROOM 1 LAYING POSE GPU BUFFER READY"
                  << "\nBone matrices uploaded: "
                  << initialLayingPoseMatrices.size()
                  << std::endl;
    }

    shader.use();
    shader.setInt("boneMatrices", 2);
    shader.setInt("texture_diffuse1", 0);
    shader.setInt("texture_emissive1", 1);

    std::cout << "\nBATMAN IDLE + WALKING TEST READY"
              << "\n  Character: " << characterPath
              << "\n  Walking clip: " << walkingPath
              << "\n  Mesh pieces: " << batman.meshes.size()
              << "\n  Weighted bones: " << batman.boneInfo.size()
              << "\n  Idle animation: " << standingIdle.GetName()
              << "\n  Walking animation: "
              << (walkingAnimation.IsValid() ? walkingAnimation.GetName() : "unavailable")
              << "\n  Animation system: Walking while moving, Idle when stopped"
              << std::endl;

    // Player-controller state. The temporary square boundary gives this
    // movement test a defined play area until the imported asylum scenes exist.
    glm::vec3 playerPosition(0.0f, 0.0f, -7.4f);
    float playerYaw = 0.0f;                 // Batman faces local +Z initially.
    float cameraYaw = 0.0f;                 // Camera starts behind him.
    float cameraPitchDegrees = 14.0f;
    constexpr float kMoveSpeed = 2.4f;      // World units per second.
    constexpr float kTurnSpeed = 540.0f;    // Degrees per second.
    constexpr float kPi = 3.14159265358979323846f;

    float previousFrame = static_cast<float>(glfwGetTime());
    float movementLogTimer = 0.0f;
    const float fieldOfView = glm::radians(45.0f);
    bool jokerKeyWasDown = false;
    bool eKeyWasDown = false;
    bool tKeyWasDown = false;
    float lightIntensity = 1.0f;
    bool lightKeyWasDown = false;
    bool horrorOn = false;
    bool horrorKeyWasDown = false;
    float horrorTime = 0.0f;
    bool room2CrowbarAudioStarted = false;

    float doorSoundTimer= 0.0f;


    // Room 2 crowbar cinematic camera.
    int room2CrowbarCameraPhase = 0;
    float room2CrowbarCameraTimer = 0.0f;

    vec3 room2CrowbarCameraOriginalPosition(0.0f);
    vec3 room2CrowbarCameraOriginalTarget(0.0f);
    vec3 room2CrowbarCameraOriginalUp(0.0f, 1.0f, 0.0f);

    bool room2CrowbarOriginalOrthographic = false;
    float room2CrowbarOriginalHalfHeight = 1.0f;
    float room2CrowbarOriginalFOV = radians(45.0f);
    CameraControls cameraControls;
    // Room 1 horror camera sequence.
    int layingPoseCameraPhase = 0;
    // 0 = inactive, 1 = waiting to capture the original view,
    // 2 = turning toward Joker, 3 = playing audio, 4 = returning.

    float layingPoseCameraTimer = 0.0f;

    // Remember where the camera was looking before the sequence.
    glm::vec3 layingPoseCameraOriginalTarget(0.0f);


    // Preset camera orientation is captured when the user changes views.
    // It must not continuously follow playerYaw, otherwise turning Batman
    // while moving makes the entire room appear to spin around him.
    CameraView previousCameraView = cameraControls.GetCurrentView();
    float presetCameraYaw = playerYaw;
    int previousPresetScene = currentScene;
    int previousPresetRoom = scene2.currentRoom;


    std::cout << "\nPLAYER MOVEMENT READY"
              << "\n  W / S: move forward / backward"
              << "\n  A / D: move left / right"
              << "\n  Arrow Left / Right: rotate camera around Batman"
              << "\n  Arrow Up / Down: adjust camera elevation"
              << "\n  J: zoom to Batman -> attached 180-degree turn -> reveal Joker -> face cut"
              << "\n  Scroll: zoom | ESC: quit"
              << "\n  Movement speed: " << kMoveSpeed << " units/second"
              << std::endl;
        // Initialize Dear ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    // Set the default ImGui appearance
    ImGui::StyleColorsDark();

    // Connect ImGui to GLFW.
    // true means ImGui installs its callbacks and chains existing callbacks.
    if (!ImGui_ImplGlfw_InitForOpenGL(window, true))
    {
        std::cerr << "Failed to initialize ImGui GLFW backend.\n";
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    // Connect ImGui to OpenGL 4.1
    if (!ImGui_ImplOpenGL3_Init("#version 410"))
    {
        std::cerr << "Failed to initialize ImGui OpenGL backend.\n";
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    std::cout << "Dear ImGui initialized successfully.\n";
    while (!glfwWindowShouldClose(window))
    {
        // Start a new ImGui frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        cameraControls.Draw();

        const float currentFrame = static_cast<float>(glfwGetTime());
        // Clamp unusually long frames to avoid a large movement jump after a pause.
        const float deltaTime = std::clamp(currentFrame - previousFrame, 0.0f, 0.05f);
        previousFrame = currentFrame;
// light different intensities ben
        bool lightKeyDown = glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS;

if (lightKeyDown && !lightKeyWasDown)
{
    if (lightIntensity == 1.0f)
        lightIntensity = 0.5f;
    else if (lightIntensity == 0.5f)
        lightIntensity = 1.4f;
    else
        lightIntensity = 1.0f;
}

lightKeyWasDown = lightKeyDown;

        // H toggles all horror effects (joker is the best btw) ben
        bool horrorKeyDown = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;

        if (horrorKeyDown && !horrorKeyWasDown)
        {
            horrorOn = !horrorOn;

            // Start the camera reveal only when entering Horror Mode in Room 1.
            if (
                horrorOn &&
                currentScene == 2 &&
                scene2.currentRoom == 1 &&
                !joker.LocksPlayer() &&
                !scene2.IsDoorShotPlaying() &&
                layingPoseCameraPhase == 0
            )
            {
                layingPoseCameraPhase = 1;
                layingPoseCameraTimer = 0.0f;

                std::cout << "[H HORROR] Starting Room 1 camera reveal."
                        << std::endl;
            }
            // Room 2 crowbar horror audio.
            if (horrorOn && currentScene == 2 && scene2.currentRoom == 2)
            {   room2CrowbarCameraPhase = 1;
                room2CrowbarCameraTimer = 0.0f;
                room2CrowbarAudioStarted = audioManager.PlayDialogue(
                    RESOURCES_DIR "audio/moonknight.mp3"
                );

                std::cout << "[ROOM 2 HORROR] Crowbar audio "
                        << (room2CrowbarAudioStarted ? "started." : "failed.")
                        << std::endl;
            }
            else if (!horrorOn && room2CrowbarAudioStarted)
            {
                audioManager.StopDialogue();
                room2CrowbarAudioStarted = false;
                room2CrowbarCameraPhase = 0;
                room2CrowbarCameraTimer = 0.0f;
            }
        }

        horrorKeyWasDown = horrorKeyDown;

        if (horrorOn)
            horrorTime += deltaTime;
        else
            horrorTime = 0.0f;

        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
            glfwSetWindowShouldClose(window, true);

        // Record a single J-key press now, but start the cinematic after the
        // navigation camera pose has been calculated for this frame. That lets
        // the opening zoom begin from the exact view already on screen.
        const bool jokerKeyDown = glfwGetKey(window, GLFW_KEY_J) == GLFW_PRESS;
        const bool jokerStartRequested = jokerKeyDown && !jokerKeyWasDown;
        jokerKeyWasDown = jokerKeyDown;
        //camera shot is playing?
        const bool focusShot =
            (currentScene == 1 && (scene1.IsCatPlaying() || scene1.IsSwitchShotPlaying() || scene1.IsGateShotPlaying() || scene1.IsTrashPlaying())) ||
            (currentScene == 2 && scene2.IsDoorShotPlaying());

        // Camera controls are disabled while a cinematic or interaction shot owns the camera.
        if (!joker.LocksPlayer() &&!jokerStartRequested &&!focusShot &&layingPoseCameraPhase == 0 && room2CrowbarCameraPhase == 0)
        {
            // Let ImGui handle keyboard input while one of its widgets is using it.
            if (!ImGui::GetIO().WantCaptureKeyboard)
                cameraControls.ProcessInput(window);

            const float cameraTurnRate = glm::radians(100.0f) * deltaTime;
            const float cameraPitchRate = 75.0f * deltaTime;
            if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
                cameraYaw += cameraTurnRate;
            if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
                cameraYaw -= cameraTurnRate;
            if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
                cameraPitchDegrees -= cameraPitchRate;
            if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
                cameraPitchDegrees += cameraPitchRate;
            cameraPitchDegrees = std::clamp(cameraPitchDegrees, -12.0f, 58.0f);
        }

        // Calculate movement relative to the camera's horizontal direction.
        const float cameraCos = std::cos(cameraYaw);
        const float cameraSin = std::sin(cameraYaw);
        const glm::vec3 cameraForward(cameraSin, 0.0f, cameraCos);
        const glm::vec3 cameraRight(-cameraCos, 0.0f, cameraSin);

        // in the TOP / FRONT / SIDE views, WASD follows the screen
        float moveYaw = cameraYaw;
        const CameraView moveView = cameraControls.GetCurrentView();
        if (moveView == TOP_VIEW || moveView == FRONT_VIEW)
        {
            moveYaw = 0.0f;
            if (currentScene == 2 && scene2.currentRoom == 2)
                moveYaw = glm::radians(-90.0f);     // room 2 is drawn turned in these views
        }
        else if (moveView == SIDE_VIEW)
            moveYaw = glm::radians(90.0f);
        const glm::vec3 moveForward(std::sin(moveYaw), 0.0f, std::cos(moveYaw));
        const glm::vec3 moveRight(-std::cos(moveYaw), 0.0f, std::sin(moveYaw));

        bool isActuallyMoving = false;
        if (!joker.LocksPlayer() && !jokerStartRequested && !focusShot &&layingPoseCameraPhase == 0 && room2CrowbarCameraPhase == 0)
        {
            float forwardInput = 0.0f;
            float strafeInput = 0.0f;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forwardInput += 1.0f;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forwardInput -= 1.0f;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) strafeInput += 1.0f;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) strafeInput -= 1.0f;

                        glm::vec3 moveDirection = moveForward * forwardInput + moveRight * strafeInput;
            const float inputLength = glm::length(moveDirection);
            const bool movementInput = inputLength > 0.0001f;

            if (movementInput)
            {
                // Normalize so diagonal movement is not faster than straight movement.
                moveDirection /= inputLength;

                const glm::vec3 oldPosition = playerPosition;
                const glm::vec3 proposedPosition =
                    oldPosition + moveDirection * kMoveSpeed * deltaTime;
                 if (currentScene == 1)
                        playerPosition = scene1.ClampMove(oldPosition, proposedPosition);
                    else
                        playerPosition = scene2.ClampMove(oldPosition, proposedPosition);
                const glm::vec3 actualDisplacement = playerPosition - oldPosition;
                const float actualDistance = glm::length(actualDisplacement);
                isActuallyMoving = actualDistance > 0.00001f;

                if (isActuallyMoving)
                {
                    const glm::vec3 actualDirection = actualDisplacement / actualDistance;
                    const float targetYaw = std::atan2(actualDirection.x, actualDirection.z);
                    const float yawDifference = std::remainder(targetYaw - playerYaw, 2.0f * kPi);
                    const float maxYawStep = glm::radians(kTurnSpeed) * deltaTime;
                    playerYaw += std::clamp(yawDifference, -maxYawStep, maxYawStep);
                }
            }
        }

        // If J was pressed, capture the live third-person view as the starting
        // camera pose. The cinematic will zoom from this exact position, rather
        // than snapping to a hand-authored camera location.
        if (jokerStartRequested && joker.IsValid() && !joker.HasStarted() && layingPoseCameraPhase == 0)
        {
            const glm::vec3 startCameraTarget =
                playerPosition + glm::vec3(0.0f, 0.92f, 0.0f);
            const float startPitchRadians = glm::radians(cameraPitchDegrees);
            const glm::vec3 startCameraPosition =
                startCameraTarget - cameraForward *
                    (gCameraDistance * std::cos(startPitchRadians)) +
                glm::vec3(0.0f, gCameraDistance * std::sin(startPitchRadians), 0.0f);

            joker.Start(
                playerPosition,
                playerYaw,
                startCameraPosition,
                startCameraTarget,
                fieldOfView
            );
        }

        // The cinematic owns Batman's yaw and camera, but never moves him.
        // His existing animator therefore stays in Idle rather than walking in place.
        const bool cinematicWasActive = joker.IsActive();
        if (joker.IsValid())
            joker.Update(deltaTime);

        if (cinematicWasActive || joker.IsActive())
        {
            playerPosition = joker.GetBatmanPosition();
            playerYaw = joker.GetBatmanYaw();
        }

        const bool eKeyDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
              // outside door switch
        if (eKeyDown && !eKeyWasDown && currentScene == 1 && scene1.isNearSwitch(playerPosition, playerYaw))
        {
            if (!scene1.IsSwitchShotPlaying() && !scene1.IsDoorOpen())
                doorSoundTimer = 1.2f;      // same as doorDelay in scene.h
            scene1.PressSwitch();
        }

        // cat
        if (eKeyDown && !eKeyWasDown && currentScene == 1 && scene1.IsNearCat(playerPosition, playerYaw))
        {
            if (!scene1.IsCatPlaying())
                audioManager.PlayEffect(RESOURCES_DIR "audio/meow.mp3");
            scene1.PressCat();
        }

        // gate
               if (eKeyDown && !eKeyWasDown && currentScene == 1 && scene1.IsNearGate(playerPosition, playerYaw))
        {
            const bool gateWasMoving = scene1.IsGateShotPlaying();
            scene1.PressGate(playerPosition);
            if (!gateWasMoving && scene1.IsGateShotPlaying())
                audioManager.PlayEffect(RESOURCES_DIR "audio/door.mp3");
        }
        // trashcan
        if (eKeyDown && !eKeyWasDown && currentScene == 1 && scene1.IsNearTrash(playerPosition, playerYaw))
        {
            if (!scene1.IsTrashPlaying())
                audioManager.PlayEffect(RESOURCES_DIR "audio/door.mp3");
            scene1.PressTrash();
        }

        // room doors inside
        if (eKeyDown && !eKeyWasDown && currentScene == 2 && layingPoseCameraPhase == 0)
        {
            const bool doorWasMoving = scene2.IsDoorShotPlaying();
            scene2.PressE(playerPosition, playerYaw);
            if (!doorWasMoving && scene2.IsDoorShotPlaying())
                audioManager.PlayEffect(RESOURCES_DIR "audio/door.mp3");
        }

        eKeyWasDown = eKeyDown;

        scene1.Update(deltaTime, playerPosition);
        scene2.Update(deltaTime);

        // outside door sound, once the door starts moving
        if (doorSoundTimer > 0.0f)
        {
            doorSoundTimer -= deltaTime;
            if (doorSoundTimer <= 0.0f)
                audioManager.PlayEffect(RESOURCES_DIR "audio/door.mp3");
        }

        if (currentScene == 1 && scene1.IsInside(playerPosition))
        {
            currentScene = 2;
            playerPosition = scene2.spawnPosition;
            playerYaw = 0.0f;       // face into the room
            cameraYaw = 0.0f;       // camera behind him
            std::cout << "Entered the asylum -> scene 2\n";
        }
        // walking through a room door inside
        if (currentScene == 2 && scene2.TryUseDoor(playerPosition, playerYaw))
            cameraYaw = playerYaw;      // camera behind him in the new room
             const bool tKeyDown = glfwGetKey(window, GLFW_KEY_T) == GLFW_PRESS;
        if (tKeyDown && !tKeyWasDown && !focusShot && !joker.LocksPlayer() && layingPoseCameraPhase == 0)
        {
            if (currentScene == 1)
            {
                currentScene = 2;
                scene2.currentRoom = 1;                     // start in the first room
                playerPosition = scene2.spawnPosition;
                std::cout << "T -> scene 2 (inside the asylum)\n";
            }
            else
            {
                currentScene = 1;
                playerPosition = glm::vec3(0.0f, 0.0f, -7.4f);   // same start as when the game opens
                std::cout << "T -> scene 1 (outside)\n";
            }
            playerYaw = 0.0f;      // face forward
            cameraYaw = 0.0f;      // camera behind him
        }
        if (currentScene != previousPresetScene)
            audioManager.PlayEffect(RESOURCES_DIR "audio/sparkle.mp3");
        tKeyWasDown = tKeyDown;

        // Outside the cinematic, preserve Batman's normal walk/idle behaviour.
        // During the cinematic, movement input is locked so this remains false.
        animator.Update(deltaTime, isActuallyMoving);
        audioManager.UpdateWalking(isActuallyMoving, RESOURCES_DIR "audio/walking.mp3");

        audioManager.UpdateMusic(!horrorOn, RESOURCES_DIR "audio/music.mp3");

        if (joker.IsValid())
        {
            const auto& jokerMatrices = joker.GetBoneMatrices();
            glBindBuffer(GL_TEXTURE_BUFFER, jokerBoneBuffer);
            glBufferSubData(
                GL_TEXTURE_BUFFER,
                0,
                static_cast<GLsizeiptr>(jokerMatrices.size() * sizeof(glm::mat4)),
                jokerMatrices.data()
            );
            glBindBuffer(GL_TEXTURE_BUFFER, 0);
        }

        // The current character test has no imported environment yet, and the
        // third-person camera follows Batman. Log world position occasionally
        // so movement can still be verified before the scene is added.
        if (isActuallyMoving)
        {
            movementLogTimer += deltaTime;
            if (movementLogTimer >= 0.5f)
            {
                std::cout << "Player position: ("
                          << playerPosition.x << ", " << playerPosition.y
                          << ", " << playerPosition.z << ")\n";
                movementLogTimer = 0.0f;
            }
        }
        else
        {
            movementLogTimer = 0.0f;
        }

        const auto& currentMatrices = animator.GetFinalBoneMatrices();
        glBindBuffer(GL_TEXTURE_BUFFER, boneBuffer);
        glBufferSubData(
            GL_TEXTURE_BUFFER,
            0,
            static_cast<GLsizeiptr>(currentMatrices.size() * sizeof(glm::mat4)),
            currentMatrices.data()
        );
        glBindBuffer(GL_TEXTURE_BUFFER, 0);

        glClearColor(0.035f, 0.045f, 0.065f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
        const float aspect = framebufferHeight > 0
            ? static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight)
            : 1.0f;

        // Lock the preset view's compass direction when a camera button is
        // selected, or when Batman enters a different scene/room. Do not derive
        // these axes from playerYaw every frame: playerYaw changes as Batman
        // turns during WASD movement, which would rotate the whole environment
        // around the screen. The camera still follows Batman's position.
        const CameraView selectedView = cameraControls.GetCurrentView();
        const int activeRoom = (currentScene == 2) ? scene2.currentRoom : -1;

        if (selectedView != previousCameraView ||
            currentScene != previousPresetScene ||
            activeRoom != previousPresetRoom)
        {
            presetCameraYaw = playerYaw;
            previousCameraView = selectedView;
            previousPresetScene = currentScene;
            previousPresetRoom = activeRoom;
        }

        const glm::vec3 characterForward(
            std::sin(presetCameraYaw), 0.0f, std::cos(presetCameraYaw)
        );
        const glm::vec3 characterRight(
            std::cos(presetCameraYaw), 0.0f, -std::sin(presetCameraYaw)
        );

        glm::vec3 cameraPosition(0.0f);
        glm::vec3 cameraTarget(0.0f);
        glm::vec3 cameraUp(0.0f, 1.0f, 0.0f);
        float renderFieldOfView = fieldOfView;
        bool useOrthographicProjection = false;
        float orthographicHalfHeight = 1.0f;

        // The clipping plane is used only for indoor FRONT/SIDE cutaway views.
        // It is disabled again before Batman, Joker, and doors are drawn.
        bool useClipPlane = false;
        glm::vec3 clipPlaneNormal(0.0f);
        float clipPlaneOffset = 0.0f;


        // where room 2 goes so its door touches room 1's door (TOP and FRONT views)
        glm::mat4 room2Place = glm::mat4(1.0f);
        room2Place = glm::translate(room2Place, glm::vec3(13.0f, 0.0f, 1.4f));
        room2Place = glm::rotate(room2Place, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        // FRONT view inside: hide the front walls (same cut, as seen from each room)
        const glm::vec3 room1ClipNormal(0.0f, 0.0f, 1.0f);
        const float room1ClipOffset = 2.6f;
        const glm::vec3 room2ClipNormal(-1.0f, 0.0f, 0.0f);
        const float room2ClipOffset = 4.0f;

        const CinematicCameraPose cinematicCamera = joker.GetCameraPose();
        const bool orthographicView =
            selectedView == TOP_VIEW ||
            selectedView == FRONT_VIEW ||
            selectedView == SIDE_VIEW;

        gOrthographicCameraActive =
            !cinematicCamera.enabled && !focusShot && orthographicView;

        const bool userFirstPersonView =
            !cinematicCamera.enabled &&
            !focusShot &&
            selectedView == FIRST_PERSON_VIEW;

        // 1. Joker cinematic has highest camera priority.
        if (cinematicCamera.enabled)
        {
            cameraPosition = cinematicCamera.position;
            cameraTarget = cinematicCamera.target;
            renderFieldOfView = cinematicCamera.fieldOfViewRadians;
        }
        // 2. Cat, switch, and door interaction shots retain their existing poses.
        else if (focusShot)
        {
            cameraTarget = playerPosition + glm::vec3(0.0f, 0.92f, 0.0f);
            const float pitchRadians = glm::radians(cameraPitchDegrees);
            cameraPosition = cameraTarget - cameraForward *
                (gCameraDistance * std::cos(pitchRadians)) +
                glm::vec3(0.0f, gCameraDistance * std::sin(pitchRadians), 0.0f);

            if (currentScene == 2)
                cameraPosition = scene2.ClampCamera(cameraPosition);

            if (currentScene == 1 && scene1.IsCatPlaying())
                scene1.CatCamera(cameraPosition, cameraTarget);
            if (currentScene == 1 && scene1.IsSwitchShotPlaying())
                scene1.SwitchCamera(cameraPosition, cameraTarget);
            if (currentScene == 1 && scene1.IsGateShotPlaying())
                scene1.GateCamera(cameraPosition, cameraTarget);

            if (currentScene == 1 && scene1.IsTrashPlaying())
                scene1.TrashCamera(cameraPosition, cameraTarget);

            if (currentScene == 2 && scene2.IsDoorShotPlaying())
                scene2.DoorCamera(cameraPosition, cameraTarget);
        }
        // 3. User-selected orthographic views.
        else if (orthographicView)
        {
                        useOrthographicProjection = true;

            // 1. the box that has to fit on the screen
            glm::vec3 boxMin, boxMax;
            if (currentScene == 1)                    // the whole yard + the building
            {
                boxMin = glm::vec3(-29.0f, 0.0f, -29.0f);
                boxMax = glm::vec3( 29.0f, 20.0f, 35.0f);
            }
            else if (selectedView != SIDE_VIEW)       // room 1 and room 2 next to each other
            {
                boxMin = glm::vec3(-4.913f, 0.0f, -5.505f);
                boxMax = glm::vec3(20.14f, 3.15f, 7.28f);
            }
            else if (scene2.currentRoom == 1)         // side of room 1
            {
                boxMin = glm::vec3(-4.913f, 0.0f, -5.505f);
                boxMax = glm::vec3( 5.839f, 2.762f, 5.373f);
            }
            else                                      // side of room 2
            {
                boxMin = glm::vec3(-5.88f, 0.0f, -7.14f);
                boxMax = glm::vec3( 5.88f, 3.15f, 7.14f);
            }
            const glm::vec3 center = (boxMin + boxMax) * 0.5f;
            const glm::vec3 half = (boxMax - boxMin) * 0.5f;

            // 2. which way the camera looks, and how much has to fit
            glm::vec3 lookDirection;
            if (selectedView == TOP_VIEW)
            {
                lookDirection = glm::vec3(0.0f, -1.0f, 0.0f);     // straight down
                cameraUp = glm::vec3(0.0f, 0.0f, 1.0f);
                orthographicHalfHeight = std::max(half.z, half.x / aspect) * 1.06f;
            }
            else if (selectedView == FRONT_VIEW)
            {
                lookDirection = glm::vec3(0.0f, 0.0f, 1.0f);      // straight at the front
                orthographicHalfHeight = std::max(half.y, half.x / aspect) * 1.06f;
            }
            else
            {
                lookDirection = glm::vec3(1.0f, 0.0f, 0.0f);      // straight at the side
                orthographicHalfHeight = std::max(half.y, half.z / aspect) * 1.06f;
            }

            // 3. normal zoom = middle of the scene, zooming in = moves to batman
            glm::vec3 batmanSpot = playerPosition;
            if (currentScene == 2 && scene2.currentRoom == 2 && selectedView != SIDE_VIEW)
                batmanSpot = glm::vec3(room2Place * glm::vec4(playerPosition, 1.0f));
            batmanSpot.y += 1.0f;
            const float zoomIn = std::max(gOrthographicZoom, 1.0f);
            cameraTarget = glm::mix(batmanSpot, center, 1.0f / zoomIn);
            // outside: keep the ground near the bottom of the screen
            if (currentScene == 1 && selectedView != TOP_VIEW)
                cameraTarget.y = orthographicHalfHeight / gOrthographicZoom - 1.0f;
            cameraPosition = cameraTarget - lookDirection * 60.0f;

            // 4. inside: cut away the wall between the camera and the room
            if (currentScene == 2 && selectedView == FRONT_VIEW)
            {
                useClipPlane = true;
                clipPlaneNormal = (scene2.currentRoom == 1) ? room1ClipNormal : room2ClipNormal;
                clipPlaneOffset = (scene2.currentRoom == 1) ? room1ClipOffset : room2ClipOffset;
            }
            if (currentScene == 2 && selectedView == SIDE_VIEW)
            {
                useClipPlane = true;
                clipPlaneNormal = glm::vec3(1.0f, 0.0f, 0.0f);
                clipPlaneOffset = -(boxMin.x + 0.4f);
            }
        }
        // 4. Perspective: first-person or the existing third-person follow camera.
        else if (userFirstPersonView)
        {
            cameraPosition = playerPosition + glm::vec3(0.0f, 1.62f, 0.0f);
            const float pitchRadians = glm::radians(cameraPitchDegrees);
            const glm::vec3 lookDirection =
                cameraForward * std::cos(pitchRadians) -
                glm::vec3(0.0f, std::sin(pitchRadians), 0.0f);
            cameraTarget = cameraPosition + lookDirection * 10.0f;
        }
        else
        {
            cameraTarget = playerPosition + glm::vec3(0.0f, 0.92f, 0.0f);
            const float pitchRadians = glm::radians(cameraPitchDegrees);
            cameraPosition = cameraTarget - cameraForward *
                (gCameraDistance * std::cos(pitchRadians)) +
                glm::vec3(0.0f, gCameraDistance * std::sin(pitchRadians), 0.0f);

            if (currentScene == 2)
                cameraPosition = scene2.ClampCamera(cameraPosition);
        }
         // ana henaaaa: camera shake ben 
        if (horrorOn)
        {
            glm::vec3 shake(
                std::sin(horrorTime * 19.0f) * 0.06f,
                std::sin(horrorTime * 27.0f) * 0.04f,
                std::cos(horrorTime * 15.0f) * 0.04f
            );

            cameraPosition += shake;
            cameraTarget += shake * 0.25f;
        }

        // =============================================
        // ROOM 1 HORROR CAMERA SEQUENCE
        // =============================================

        const glm::vec3 layingPoseFocusTarget =
            layingPosePosition + glm::vec3(0.0f, 0.9f, 0.0f);

        // PHASE 1: Capture the player's original camera view.
        if (layingPoseCameraPhase == 1)
        {
            layingPoseCameraOriginalTarget = cameraTarget;
            layingPoseCameraTimer = 0.0f;

            layingPoseCameraPhase = 2;

            std::cout << "[H HORROR] Original camera view captured."
                    << std::endl;
        }

        // PHASE 2: Smoothly turn the camera toward the seated figure.
        if (layingPoseCameraPhase == 2)
        {
            layingPoseCameraTimer += deltaTime;

            const float turnDuration = 1.25f;

            const float progress = std::clamp(
                layingPoseCameraTimer / turnDuration,
                0.0f,
                1.0f
            );

            // Smooth acceleration and deceleration.
            const float easedProgress =
                progress * progress * (3.0f - 2.0f * progress);

            cameraTarget = glm::mix(
                layingPoseCameraOriginalTarget,
                layingPoseFocusTarget,
                easedProgress
            );

            // Camera has reached Joker. Now start the voice.
            if (progress >= 1.0f)
            {
                cameraTarget = layingPoseFocusTarget;
                layingPoseCameraTimer = 0.0f;

                if (audioManager.PlayDialogue(layingPoseVoicePath))
                {
                    layingPoseCameraPhase = 3;

                    std::cout << "[H HORROR] Joker voice started."
                            << std::endl;
                }
                else
                {
                    // If audio cannot play, still restore the camera.
                    layingPoseCameraPhase = 4;
                }
            }
        }

        // PHASE 3: Keep the camera focused while the audio plays.
        else if (layingPoseCameraPhase == 3)
        {
            cameraTarget = layingPoseFocusTarget;

            if (audioManager.IsDialogueFinished())
            {
                layingPoseCameraPhase = 4;
                layingPoseCameraTimer = 0.0f;

                std::cout << "[H HORROR] Joker voice finished."
                        << std::endl;
            }
        }

        // PHASE 4: Smoothly restore the original camera view.
        else if (layingPoseCameraPhase == 4)
        {
            layingPoseCameraTimer += deltaTime;

            const float returnDuration = 1.25f;

            const float progress = std::clamp(
                layingPoseCameraTimer / returnDuration,
                0.0f,
                1.0f
            );

            const float easedProgress =
                progress * progress * (3.0f - 2.0f * progress);

            cameraTarget = glm::mix(
                layingPoseFocusTarget,
                layingPoseCameraOriginalTarget,
                easedProgress
            );

            if (progress >= 1.0f)
            {
                cameraTarget = layingPoseCameraOriginalTarget;

                layingPoseCameraPhase = 0;
                layingPoseCameraTimer = 0.0f;

                std::cout << "[H HORROR] Original camera view restored."
                        << std::endl;
            }
        }
                    // =============================================
            // ROOM 2 CROWBAR CAMERA CINEMATIC
            // =============================================

            const vec3 crowbarStart(0.95f, 0.032f, 1.1f);
            const vec3 crowbarEnd(2.1f, 0.032f, 2.55f);

            const vec3 crowbarCameraOffset(-0.78f, 0.65f, -0.85f);
            const vec3 crowbarTargetOffset(0.0f, 0.06f, 0.0f);

            // Camera position for the close pass over Robin.
            const vec3 robinCameraPosition(4.2f, 1.8f, 2.0f);
            const vec3 robinCameraTarget(3.0f, 0.42f, 3.0f);

            if (room2CrowbarCameraPhase == 1)
            {
                // Remember Batman's current camera before taking control.
                room2CrowbarCameraOriginalPosition = cameraPosition;
                room2CrowbarCameraOriginalTarget = cameraTarget;
                room2CrowbarCameraOriginalUp = cameraUp;

                room2CrowbarOriginalOrthographic = useOrthographicProjection;
                room2CrowbarOriginalHalfHeight = orthographicHalfHeight;
                room2CrowbarOriginalFOV = renderFieldOfView;

                room2CrowbarCameraTimer = 0.0f;
                room2CrowbarCameraPhase = 2;

                std::cout << "[ROOM 2 CAMERA] Starting close-up."
                << "\nOriginal position: "
                << room2CrowbarCameraOriginalPosition.x << ", "
                << room2CrowbarCameraOriginalPosition.y << ", "
                << room2CrowbarCameraOriginalPosition.z
                << "\nTarget: "
                << room2CrowbarCameraOriginalTarget.x << ", "
                << room2CrowbarCameraOriginalTarget.y << ", "
                << room2CrowbarCameraOriginalTarget.z
                << std::endl;
            }

            if (room2CrowbarCameraPhase > 0)
            {
                // Cinematic uses a perspective camera.
                useOrthographicProjection = false;
                cameraUp = vec3(0.0f, 1.0f, 0.0f);

                // PHASE 2: Move from Batman's view to the crowbar close-up.
                if (room2CrowbarCameraPhase == 2)
                {
                    room2CrowbarCameraTimer += deltaTime;

                    float progress = room2CrowbarCameraTimer / 1.0f;
                    if (progress > 1.0f)
                        progress = 1.0f;

                    float eased = progress * progress * (3.0f - 2.0f * progress);

                    vec3 closePosition = crowbarStart + crowbarCameraOffset;
                    vec3 closeTarget = crowbarStart + crowbarTargetOffset;

                    cameraPosition = mix(
                        room2CrowbarCameraOriginalPosition,
                        closePosition,
                        eased
                    );

                    cameraTarget = mix(
                        room2CrowbarCameraOriginalTarget,
                        closeTarget,
                        eased
                    );

                    renderFieldOfView = mix(
                        room2CrowbarOriginalFOV,
                       radians(42.0f),
                        eased
                    );

                    if (progress >= 1.0f)
                    {
                        room2CrowbarCameraPhase = 3;
                        room2CrowbarCameraTimer = 0.0f;
                    }
                }

                // PHASE 3: Follow the actual crowbar movement.
                else if (room2CrowbarCameraPhase == 3)
                {
                    float moveProgress = (horrorTime - 1.0f) / 3.0f;

                    if (moveProgress < 0.0f)
                        moveProgress = 0.0f;

                    if (moveProgress > 1.0f)
                        moveProgress = 1.0f;

                    moveProgress = moveProgress * moveProgress *
                        (3.0f - 2.0f * moveProgress);

                    vec3 currentCrowbarPosition = mix(
                        crowbarStart,
                        crowbarEnd,
                        moveProgress
                    );

                    cameraPosition = currentCrowbarPosition + crowbarCameraOffset;
                    cameraTarget = currentCrowbarPosition + crowbarTargetOffset;

                    renderFieldOfView = radians(42.0f);

                    if (horrorTime >= 4.0f)
                    {
                        room2CrowbarCameraPhase = 4;
                        room2CrowbarCameraTimer = 0.0f;
                    }
                }

                // PHASE 4: Move from the crowbar toward Robin.
                else if (room2CrowbarCameraPhase == 4)
                {
                    room2CrowbarCameraTimer += deltaTime;

                    float progress = room2CrowbarCameraTimer / 1.4f;
                    if (progress > 1.0f)
                        progress = 1.0f;

                    float eased = progress * progress * (3.0f - 2.0f * progress);

                    vec3 crowbarEndCamera = crowbarEnd + crowbarCameraOffset;
                    vec3 crowbarEndTarget = crowbarEnd + crowbarTargetOffset;

                    cameraPosition = mix(
                        crowbarEndCamera,
                        robinCameraPosition,
                        eased
                    );

                    cameraTarget = mix(
                        crowbarEndTarget,
                        robinCameraTarget,
                        eased
                    );

                    renderFieldOfView = radians(40.0f);

                    if (progress >= 1.0f)
                    {
                        room2CrowbarCameraPhase = 5;
                        room2CrowbarCameraTimer = 0.0f;
                        std::cout << "[ROOM 2 CAMERA] Close-up finished. Following crowbar."
                        << std::endl;
                    }
                }

                // PHASE 5: Hold the view on Robin.
                else if (room2CrowbarCameraPhase == 5)
                {
                    cameraPosition = robinCameraPosition;
                    cameraTarget = robinCameraTarget;
                    renderFieldOfView = radians(40.0f);

                    room2CrowbarCameraTimer += deltaTime;

                    if (room2CrowbarCameraTimer >= 1.0f)
                    {
                        room2CrowbarCameraPhase = 6;
                        room2CrowbarCameraTimer = 0.0f;
                    }
                }

                // PHASE 6: Return smoothly to Batman's original camera.
                else if (room2CrowbarCameraPhase == 6)
                {
                    room2CrowbarCameraTimer += deltaTime;

                    float progress = room2CrowbarCameraTimer / 1.4f;
                    if (progress > 1.0f)
                        progress = 1.0f;

                    float eased = progress * progress * (3.0f - 2.0f * progress);

                    cameraPosition = mix(
                        robinCameraPosition,
                        room2CrowbarCameraOriginalPosition,
                        eased
                    );

                    cameraTarget = mix(
                        robinCameraTarget,
                        room2CrowbarCameraOriginalTarget,
                        eased
                    );

                    renderFieldOfView = mix(
                        radians(40.0f),
                        room2CrowbarOriginalFOV,
                        eased
                    );

                    if (progress >= 1.0f)
                    {
                        cameraPosition = room2CrowbarCameraOriginalPosition;
                        cameraTarget = room2CrowbarCameraOriginalTarget;
                        cameraUp = room2CrowbarCameraOriginalUp;

                        useOrthographicProjection = room2CrowbarOriginalOrthographic;
                        orthographicHalfHeight = room2CrowbarOriginalHalfHeight;
                        renderFieldOfView = room2CrowbarOriginalFOV;

                        room2CrowbarCameraPhase = 0;
                        room2CrowbarCameraTimer = 0.0f;


                    }
                }
            }

            glm::mat4 view = glm::lookAt(
            cameraPosition, cameraTarget, cameraUp
        );
        // TOP and FRONT inside show both rooms: room 2 moves next to room 1
        const bool linkedRooms = currentScene == 2 && useOrthographicProjection && selectedView != SIDE_VIEW;
        const glm::mat4 room1View = view;
        const glm::mat4 room2View = view * room2Place;
        if (linkedRooms && scene2.currentRoom == 2)
            view = room2View;
        glm::mat4 projection(1.0f);
        if (useOrthographicProjection)
        {
            // Scroll zoom scales the visible world area without moving Batman.
            orthographicHalfHeight = std::max(
                orthographicHalfHeight / gOrthographicZoom,
                0.55f
            );
            const float halfWidth = orthographicHalfHeight * aspect;
            projection = glm::ortho(
                -halfWidth,
                halfWidth,
                -orthographicHalfHeight,
                orthographicHalfHeight,
                0.1f,
                350.0f
            );
        }
        else
        {
            projection = glm::perspective(
                renderFieldOfView, aspect, 0.05f, 100.0f);
            
            
        }

        const glm::mat4 playerWorldTransform =
            glm::translate(glm::mat4(1.0f), playerPosition) *
            glm::rotate(glm::mat4(1.0f), playerYaw, glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 finalCharacterTransform = playerWorldTransform * characterTransform;

        shader.use();
        shader.setMat4("model", finalCharacterTransform);
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);
        shader.setVec3("cameraPosition", cameraPosition);

        // moonlight ben meowwwwwww
shader.setVec3("moonDirection", glm::vec3(0.35f, -0.85f, -0.45f));
shader.setVec3("moonAmbient", glm::vec3(0.12f, 0.14f, 0.18f));
shader.setVec3("moonColor", glm::vec3(0.25f, 0.30f, 0.40f));


        // TOP and FRONT inside: draw the other room too, so both rooms show
if (linkedRooms)
{
const int batmanRoom = scene2.currentRoom;
scene2.currentRoom = (batmanRoom == 1) ? 2 : 1;        // pretend we are in the other room
const bool room1 = (scene2.currentRoom == 1);

shader.setMat4("view", room1 ? room1View : room2View);
shader.setBool("useClipPlane", useClipPlane);
shader.setVec3("clipPlaneNormal", room1 ? room1ClipNormal : room2ClipNormal);
shader.setFloat("clipPlaneOffset", room1 ? room1ClipOffset : room2ClipOffset);

// that room's own lamp and spotlight (room 1's flashlight sets itself)
shader.setInt("numPointLights", 1);
shader.setVec3("pointLights[0].position", room1 ? glm::vec3(1.75f, 1.14f, 3.55f) : glm::vec3(0.0f, 2.6f, 0.0f));
shader.setVec3("spotPosition", glm::vec3(2.0f, 2.7f, 1.0f));
shader.setVec3("spotDirection", glm::normalize(glm::vec3(-2.0f, -1.9f, -1.0f)));

scene2.Draw(shader, selectedView == TOP_VIEW, horrorOn, horrorTime);

scene2.currentRoom = batmanRoom;                       // back to batman's real room
shader.setMat4("view", view);
}



// spotlight ben
glm::vec3 spotPosition;
glm::vec3 spotTarget;

if (currentScene == 1)
{
    spotPosition = glm::vec3(-2.0f, 5.5f, 12.0f);
    spotTarget = glm::vec3(0.0f, 1.5f, 15.3f); // entrance
}
else if (scene2.currentRoom == 1)
{
    spotPosition = glm::vec3(1.75f, 1.08f, 4.25f); // flashlight
    spotTarget = glm::vec3(-1.0f, 0.3f, 1.0f);
}
else
{
    spotPosition = glm::vec3(2.0f, 2.7f, 1.0f);
    spotTarget = glm::vec3(0.0f, 0.8f, 0.0f); // chair
}

shader.setVec3("spotPosition", spotPosition);
shader.setVec3("spotDirection", glm::normalize(spotTarget - spotPosition));
shader.setVec3("spotColor", glm::vec3(7.0f, 6.0f, 4.5f));
shader.setFloat("spotInner", std::cos(glm::radians(18.0f)));
shader.setFloat("spotOuter", std::cos(glm::radians(28.0f)));
 // lights dim and flicker during horror
        float horrorFlicker = 1.0f;

        if (horrorOn)
        {
            horrorFlicker = 0.25f + 0.60f *
                (0.5f + 0.5f *
                    std::sin(horrorTime * 17.0f) *
                    std::sin(horrorTime * 6.0f));
        }
// ben
        shader.setFloat("lightIntensity", lightIntensity * horrorFlicker);
        //STREET LIGHTS LIGHTING WILL BE HERE !!!
        if (currentScene == 1)
        {
            shader.setInt("numPointLights", 8);
            const float r = glm::radians(scene1.streetLampFacing);
            const glm::vec3 bulbOffset(std::cos(r) * 1.61f, 4.37f, -std::sin(r) * 1.61f); // end of the arm
            for (int i = 0; i < 6; i++) //street lamps
            {
                const std::string light = "pointLights[" + std::to_string(i) + "]";
                shader.setVec3(light + ".position", scene1.streetLampPos(i) + bulbOffset);
                shader.setVec3(light + ".ambient",  glm::vec3(0.05f, 0.04f, 0.02f)); //min brightness
                shader.setVec3(light + ".diffuse",  glm::vec3(9.0f, 6.75f, 3.6f)); //one side brighter than other
                shader.setVec3(light + ".specular", glm::vec3(1.0f, 0.75f, 0.4f));
                shader.setFloat(light + ".constant",  1.0f);
                shader.setFloat(light + ".linear",    0.35f);
                shader.setFloat(light + ".quadratic", 0.44f); //3obal ma twsal lel ard
            }

            //lamps inside the fence
             for (int i = 0; i < 2; i++)
            {
                const std::string light = "pointLights[" + std::to_string(6 + i) + "]";
                shader.setVec3(light + ".position", scene1.oldLampPos(i) + glm::vec3(0.0f, 0.45f, 0.0f));
                shader.setVec3(light + ".ambient",  glm::vec3(0.10f, 0.06f, 0.03f));
                shader.setVec3(light + ".diffuse",  glm::vec3(4.0f, 2.4f, 1.0f));
                shader.setVec3(light + ".specular", glm::vec3(0.5f, 0.3f, 0.1f));
                shader.setFloat(light + ".constant",  1.0f);
                shader.setFloat(light + ".linear",    0.22f);
                shader.setFloat(light + ".quadratic", 0.20f);
            }
        }
        else
        //ben cancle and ceiling lamp in room 1 and 2
        { 
            shader.setInt("numPointLights", 1);
            glm::vec3 lampPosition;
            if (scene2.currentRoom == 1)
                lampPosition = glm::vec3(1.75f, 1.14f, 3.55f); // candle
            else
                lampPosition = glm::vec3(0.0f, 2.6f, 0.0f); // ceiling lamp

    shader.setVec3("pointLights[0].position", lampPosition);
    shader.setVec3("pointLights[0].ambient", glm::vec3(0.04f));
    shader.setVec3("pointLights[0].diffuse", glm::vec3(3.4f, 2.2f, 1.1f));
    shader.setVec3("pointLights[0].specular", glm::vec3(0.4f));
    shader.setFloat("pointLights[0].constant", 1.0f);
    shader.setFloat("pointLights[0].linear", 0.14f);
    shader.setFloat("pointLights[0].quadratic", 0.12f);
}

        // Apply cutaway only while drawing indoor room geometry.
        shader.setBool("useClipPlane", useClipPlane);
        shader.setVec3("clipPlaneNormal", clipPlaneNormal);
        shader.setFloat("clipPlaneOffset", clipPlaneOffset);

        if (currentScene == 1)
        {
            shader.setBool("spotLightOn", false);
            scene1.Draw(shader, horrorOn, horrorTime);
        }
        else
        {
            const bool cutawayView =
                !cinematicCamera.enabled &&
                !focusShot &&
                selectedView == TOP_VIEW;
            scene2.Draw(shader, cutawayView, horrorOn, horrorTime);
        }

        // Never clip the player or cinematic character models.
        shader.setBool("useClipPlane", false);

        shader.setMat4("model", finalCharacterTransform); //reset for batman
        shader.setInt("boneMatrices", 2);
        shader.setBool("useSkinning", true);

        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
        glActiveTexture(GL_TEXTURE0);

                // Draw Batman using Batman's bone matrices.
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, boneTexture);
        glActiveTexture(GL_TEXTURE0);

        shader.setMat4("model", finalCharacterTransform);
        if (!joker.IsFirstPersonView() &&
            !focusShot &&
            !userFirstPersonView)
        {
            batman.Draw(shader);
        }


        // Joker is revealed naturally near the end of Batman's turn, then the
        // camera physically pushes closer to his face. No alpha fade is used.
        if (joker.IsValid() && joker.ShouldRenderJoker())
        {
            const glm::mat4 jokerTransform = joker.GetJokerWorldTransform(
                jokerCharacterTransform,
                playerPosition,
                playerYaw
            );

            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_BUFFER, jokerBoneTexture);
            glActiveTexture(GL_TEXTURE0);

            shader.setBool("useSkinning", true);
            shader.setMat4("model", jokerTransform);
            joker.GetModel().Draw(shader);
        }
        // Display the Male Laying Pose only in Room 1 when Horror Mode is ON.
        if (
            horrorOn &&
            currentScene == 2 &&
            scene2.currentRoom == 1 &&
            !layingPoseModel.meshes.empty() &&
            layingPoseBoneTexture != 0
        )
        {
            // Use the laying pose character's own bone matrices.
            glActiveTexture(GL_TEXTURE2);
            glBindTexture(GL_TEXTURE_BUFFER, layingPoseBoneTexture);
            glActiveTexture(GL_TEXTURE0);

            shader.setBool("useSkinning", true);
            shader.setMat4("model", layingPoseWorldTransform);

            layingPoseModel.Draw(shader);
        }
         // controls display (3alashan nefham meen raye7 fen)
        ImGui::SetNextWindowPos(
            ImVec2(15.0f, ImGui::GetIO().DisplaySize.y - 15.0f),
            ImGuiCond_Always,
            ImVec2(0.0f, 1.0f)
        );
        ImGui::SetNextWindowBgAlpha(0.8f);

        ImGui::Begin(
            "Controls",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoInputs |
            ImGuiWindowFlags_NoSavedSettings
        );

        ImGui::TextUnformatted("WASD: Move");
        ImGui::TextUnformatted("Arrow keys: Look around");
        ImGui::TextUnformatted("Scroll: Zoom");
        ImGui::TextUnformatted("E: Interact when close and facing the object");
        ImGui::TextUnformatted("T: Change scene");
        ImGui::TextUnformatted("1: Top | 2: Front | 3: Side");
        ImGui::TextUnformatted("4: First / third person");
        ImGui::Text("H: Horror (%s)", horrorOn ? "ON" : "OFF");
        ImGui::TextUnformatted("L: Change brightness");
        ImGui::TextUnformatted("J: Joker cinematic");
        ImGui::TextUnformatted("Esc: Quit");

        ImGui::End();

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    audioManager.Shutdown();
    glDeleteTextures(1, &boneTexture);
    glDeleteBuffers(1, &boneBuffer);
    glDeleteTextures(1, &jokerBoneTexture);
    glDeleteBuffers(1, &jokerBoneBuffer);
     glDeleteTextures(1, &layingPoseBoneTexture);
     glDeleteBuffers(1, &layingPoseBoneBuffer);
    // Shut down ImGui while the GLFW window and OpenGL context still exist.
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
