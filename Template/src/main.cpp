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

#include "shader.h"
#include "model.h"
#include "animation.h"
#include "JokerCinematic.h"
#include "scene.h"
#include "scene2.h"

namespace
{
    float gCameraDistance = 4.5f;
    constexpr float kTargetCharacterHeight = 1.85f;

    void ScrollCallback(GLFWwindow*, double, double yOffset)
    {
        gCameraDistance = std::clamp(
            gCameraDistance - static_cast<float>(yOffset) * 0.25f,
            2.0f,
            8.0f
        );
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

    Scene1 scene1;
    Scene2 scene2;
    int currentScene=1;
    // Bone matrices use texture unit 2. Units 0 and 1 are reserved for the
    // diffuse and emissive 2D textures used by each material.
    GLuint boneBuffer = 0;
    GLuint boneTexture = 0;
    GLuint jokerBoneBuffer = 0;
    GLuint jokerBoneTexture = 0;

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
    if (joker.IsValid())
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
    glm::vec3 playerPosition(0.0f, 0.0f, 0.0f);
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

    std::cout << "\nPLAYER MOVEMENT READY"
              << "\n  W / S: move forward / backward"
              << "\n  A / D: move left / right"
              << "\n  Arrow Left / Right: rotate camera around Batman"
              << "\n  Arrow Up / Down: adjust camera elevation"
              << "\n  J: zoom to Batman -> attached 180-degree turn -> reveal Joker -> face cut"
              << "\n  Scroll: zoom | ESC: quit"
              << "\n  Movement speed: " << kMoveSpeed << " units/second"
              << std::endl;

    while (!glfwWindowShouldClose(window))
    {
        const float currentFrame = static_cast<float>(glfwGetTime());
        // Clamp unusually long frames to avoid a large movement jump after a pause.
        const float deltaTime = std::clamp(currentFrame - previousFrame, 0.0f, 0.05f);
        previousFrame = currentFrame;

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
            (currentScene == 1 && (scene1.IsCatPlaying() || scene1.IsSwitchShotPlaying())) ||
            (currentScene == 2 && scene2.IsDoorShotPlaying());

        // Camera orbit controls are disabled while the cinematic owns the camera.
                if (!joker.LocksPlayer() && !jokerStartRequested && !focusShot)
        {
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

        bool isActuallyMoving = false;
        if (!joker.LocksPlayer() && !jokerStartRequested)
        {
            float forwardInput = 0.0f;
            float strafeInput = 0.0f;
            if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) forwardInput += 1.0f;
            if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) forwardInput -= 1.0f;
            if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) strafeInput += 1.0f;
            if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) strafeInput -= 1.0f;

            glm::vec3 moveDirection = cameraForward * forwardInput + cameraRight * strafeInput;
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
        if (jokerStartRequested && joker.IsValid() && !joker.HasStarted())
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
        if (eKeyDown && !eKeyWasDown && currentScene == 1 && scene1.isNearSwitch(playerPosition, playerYaw))
            scene1.PressSwitch();

        if (eKeyDown && !eKeyWasDown && currentScene == 1 && scene1.IsNearCat(playerPosition, playerYaw))
            scene1.PressCat();

        if (eKeyDown && !eKeyWasDown && currentScene == 2)
            scene2.PressE(playerPosition, playerYaw);

        eKeyWasDown = eKeyDown;

        scene1.Update(deltaTime); 
        scene2.Update(deltaTime);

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
        if (tKeyDown && !tKeyWasDown && !focusShot && !joker.LocksPlayer())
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
                playerPosition = glm::vec3(0.0f, 0.0f, 0.0f);   // same start as when the game opens
                std::cout << "T -> scene 1 (outside)\n";
            }
            playerYaw = 0.0f;      // face forward
            cameraYaw = 0.0f;      // camera behind him
        }
        tKeyWasDown = tKeyDown;

        // Outside the cinematic, preserve Batman's normal walk/idle behaviour.
        // During the cinematic, movement input is locked so this remains false.
        animator.Update(deltaTime, isActuallyMoving);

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

        // The cinematic temporarily takes control of the camera. Outside the
        // sequence, the original third-person follow camera remains unchanged.
        glm::vec3 cameraPosition;
        glm::vec3 cameraTarget;
        float renderFieldOfView = fieldOfView;

        const CinematicCameraPose cinematicCamera = joker.GetCameraPose();
        if (cinematicCamera.enabled)
        {
            cameraPosition = cinematicCamera.position;
            cameraTarget = cinematicCamera.target;
            renderFieldOfView = cinematicCamera.fieldOfViewRadians;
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

            if (currentScene == 1 && scene1.IsCatPlaying())
                scene1.CatCamera(cameraPosition, cameraTarget);

            if (currentScene == 1 && scene1.IsSwitchShotPlaying())
                scene1.SwitchCamera(cameraPosition, cameraTarget);

            if (currentScene == 2 && scene2.IsDoorShotPlaying())
                scene2.DoorCamera(cameraPosition, cameraTarget);
        }

        const glm::mat4 view = glm::lookAt(
            cameraPosition, cameraTarget, glm::vec3(0.0f, 1.0f, 0.0f)
        );
        const glm::mat4 projection = glm::perspective(
            renderFieldOfView, aspect, 0.05f, 100.0f
        );

        const glm::mat4 playerWorldTransform =
            glm::translate(glm::mat4(1.0f), playerPosition) *
            glm::rotate(glm::mat4(1.0f), playerYaw, glm::vec3(0.0f, 1.0f, 0.0f));
        const glm::mat4 finalCharacterTransform = playerWorldTransform * characterTransform;

        shader.use();
        shader.setMat4("model", finalCharacterTransform);
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);
        shader.setVec3("cameraPosition", cameraPosition);
        //STREET LIGHTS LIGHTING WILL BE HERE !!!
        if (currentScene == 1)
        {
            shader.setInt("numPointLights", 6);
            const float r = glm::radians(scene1.streetLampFacing);
            const glm::vec3 bulbOffset(std::cos(r) * 1.61f, 4.37f, -std::sin(r) * 1.61f); // end of the arm
            for (int i = 0; i < 6; i++)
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
        }
        else
        {
            shader.setInt("numPointLights", 0);   // no street lamps inside
        }

        if (currentScene == 1)
            scene1.Draw(shader);
        else
            scene2.Draw(shader);
        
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
        if (!joker.IsFirstPersonView() && !focusShot)
            batman.Draw(shader);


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

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    audioManager.Shutdown();// ashan n2fl sound completely after weve used itt hasab ma ayzeen woohoo
    glDeleteTextures(1, &boneTexture);
    glDeleteBuffers(1, &boneBuffer);
    glDeleteTextures(1, &jokerBoneTexture);
    glDeleteBuffers(1, &jokerBoneBuffer);
    glfwDestroyWindow(window);

    glfwTerminate();
    return 0;
}
