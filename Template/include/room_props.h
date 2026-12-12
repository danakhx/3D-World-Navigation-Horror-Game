// Table (sliding drawers), candle (flickering flames) and a flashlight lying on the floor, switched on,
// shining a spotlight beam across the room. All in the BIG ROOM (room 1) of Scene 2.
// The animations come from the original FBX files and are stored in room_props_anim.h.
// Change the numbers in the "PLACEMENT" block to move things around.

#ifndef ROOM_PROPS_H
#define ROOM_PROPS_H

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#include "shader.h"
#include "model.h"
#include "room_props_anim.h"

class RoomProps
{
private:
    struct MovingPart
    {
        std::unique_ptr<Model> model;
        const float* samples;      // baked animation, 12 floats per sample
        int count;                 // number of samples
    };

    std::unique_ptr<Model> table;
    std::unique_ptr<Model> candleWax;
    std::unique_ptr<Model> flashlightBody;
    std::unique_ptr<Model> flashlightLens;
    std::unique_ptr<Model> fridgeBody;
    std::unique_ptr<Model> fridgeDoor;
    std::unique_ptr<Model> plant;
    std::unique_ptr<Model> shelf;
    std::unique_ptr<Model> clock;

    MovingPart flashlightButton;
    std::vector<MovingPart> drawers;
    std::vector<std::unique_ptr<Model>> flames;   // one model per flame frame

    float time = 0.0f;
    static constexpr float kTicksPerSecond = 30.0f;

    // ---------------- PLACEMENT (world units = meters, floor is y = 0) ----------------
    // table: against the east wall, north of the side-room opening, drawers facing into the room
    glm::vec3 tablePos = glm::vec3(1.835f, 0.0f, 4.0f);
    float tableYaw = 270.0f;           // change to 90 if the drawers face the wall

    // candle: on the table top (table top is at y = 0.79)
    glm::vec3 candlePos = glm::vec3(1.75f, 0.79f, 3.55f);
    float candleYaw = 0.0f;
    float candleScale = 2.0f;          // 1 = original size (20 cm tall)

    // flashlight: lying on the floor in front of the table, lens pointing into the room
    glm::vec3 flashlightPos = glm::vec3(-4.44f, 0.0f, 0.75f);
    float flashlightYaw = 15.0f;      // directoin the beam points towards
    float flashlightScale = 2.0f;      // 1 = original size (28 cm long)

    // flashlight beam (spotlight)
    glm::vec3 beamColor = glm::vec3(1.0f, 0.92f, 0.75f) * 3.0f;   // warm white, x3 = brightness
    float beamInnerAngle = 14.0f;      // degrees: full brightness inside this
    float beamOuterAngle = 22.0f;      // degrees: fades to dark at this edge

    // table footprint, including the drawers when they are pulled out (the player cannot walk into it)
    float blockMinX = 1.15f, blockMaxX = 2.27f;
    float blockMinZ = 3.20f, blockMaxZ = 4.80f;
    
    // fridge plant and shelf, kol wahda fe corner
    glm::vec3 fridgePos = glm::vec3(-4.41f, 0.0f, 4.88f);
    float fridgeYaw = 180.0f;
    glm::vec3 fridgeHinge = glm::vec3(0.358f, 0.0f, 0.255f);
    float fridgeDoorMaxAngle = 85.0f;
    glm::vec3 plantPos = glm::vec3(-4.22f, 0.0f, -4.76f);
    float plantYaw = 0.0f;
    glm::vec3 shelfPos = glm::vec3(2.02f, 0.0f, -4.80f);
    float shelfYaw = 180.0f;
    glm::vec3 clockPos = glm::vec3(-4.77f, 1.9f, 1.35f);
    float clockYaw = 270.0f;
    float clockSize = 0.6f;

    // el interactions
    float interactReach = 2.0f;
    float interactAngle = 45.0f;
    
    enum ShotType { NoShot, FridgeShot, DeskShot, FlashlightShot };
    ShotType shot = NoShot;
    float shotTimer = 0.0f;

public:
    bool playTable = false;             // keda el drawer mesh hayefta7 lewa7do
    bool playCandle = true;            // flames sha8ala
    bool flashlightOn = false;          // lens glows and the beam shines
    bool beamFlicker = true;           // the beam dips now and then, like a weak battery

private:
    static glm::mat4 Place(const glm::vec3& pos, float yawDeg)
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
        return glm::rotate(m, glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
    }

    // reads the baked matrix at "ticks" (30 per second) and blends between the two nearest samples
    static glm::mat4 Sample(const float* s, int count, float ticks)
    {
        const int last = count - 1;
        const float t = std::min(std::max(ticks, 0.0f), static_cast<float>(last));
        const int i = std::min(static_cast<int>(t), last);
        const int j = std::min(i + 1, last);
        const float f = t - static_cast<float>(i);
        glm::mat4 m(1.0f);
        for (int row = 0; row < 3; ++row)
            for (int col = 0; col < 4; ++col)
                m[col][row] = s[i * 12 + row * 4 + col] * (1.0f - f) + s[j * 12 + row * 4 + col] * f;
        return m;
    }

    glm::mat4 FlashlightMatrix() const
    {
        return Place(flashlightPos, flashlightYaw) * glm::scale(glm::mat4(1.0f), glm::vec3(flashlightScale));
    }

    // 1.0 most of the time, with short dips
    float BeamFlicker() const
    {
        if (!beamFlicker)
            return 1.0f;
        const float wave = std::sin(time * 1.7f) * std::sin(time * 4.3f + 1.0f) * std::sin(time * 0.6f + 2.0f);
        return wave > 0.55f ? 0.35f : 1.0f - 0.08f * std::sin(time * 23.0f);
    }

    float ShotLength() const
    {
        if (shot == FridgeShot)
            return 4.0f;
        if (shot == DeskShot)
            return kTableAnimSeconds + 1.0f;
        if (shot == FlashlightShot)
            return 1.6f;
        return 0.0f;
    }

    float ShotBlend() const
    {
        const float t = std::min(shotTimer, ShotLength() - shotTimer) / 0.5f;
        return std::min(std::max(t, 0.0f), 1.0f);
    }

    static float Smooth(float x)
    {
        x = std::min(std::max(x, 0.0f), 1.0f);
        return x * x * (3.0f - 2.0f * x);
    }

    float FridgeDoorAngle() const
    {
        if (shot != FridgeShot)
            return 0.0f;
        const float open = Smooth(shotTimer - 0.5f) - Smooth(shotTimer - 2.5f);
        return fridgeDoorMaxAngle * open;
    }

    float DeskTicks() const
    {
        if (shot != DeskShot)
            return 0.0f;
        const float t = std::min(std::max(shotTimer - 0.5f, 0.0f), kTableAnimSeconds);
        return t * kTicksPerSecond;
    }

    bool FlashlightLit() const
    {
        if (shot == FlashlightShot && shotTimer >= 0.57f)
            return !flashlightOn;
        return flashlightOn;
    }

    glm::vec3 FlashlightColor() const
    {
        if (shot == FlashlightShot && shotTimer >= 0.57f)
        {
            const float f = std::min((shotTimer - 0.57f) / 1.5f, 1.0f);
            return glm::mix(beamColor, beamColor, f);
        }
        return beamColor;
    }

    bool CanReach(const glm::vec3& target, const glm::vec3& playerPos, float playerYaw, float& distanceOut) const
    {
        glm::vec3 toTarget = target - playerPos;
        toTarget.y = 0.0f;
        const float distance = glm::length(toTarget);
        if (distance > interactReach || distance < 0.001f)
            return false;
        const glm::vec3 forward(std::sin(playerYaw), 0.0f, std::cos(playerYaw));
        if (glm::dot(forward, toTarget / distance) < std::cos(glm::radians(interactAngle)))
            return false;
        distanceOut = distance;
        return true;
    }

    float LoopTicks(float lengthSeconds) const
    {
        return lengthSeconds > 0.0f ? std::fmod(time, lengthSeconds) * kTicksPerSecond : 0.0f;
    }

    static std::unique_ptr<Model> Load(const std::string& file)
    {
        return std::make_unique<Model>(std::string(RESOURCES_DIR) + file);
    }

public:
    RoomProps()
    {
        table = Load("models/table/table.obj");
        const float* drawerSamples[] = { kTableDrawer0, kTableDrawer1, kTableDrawer2, kTableDrawer3, kTableDrawer4 };
        const int drawerCounts[] = { kTableDrawer0_COUNT, kTableDrawer1_COUNT, kTableDrawer2_COUNT,
                                     kTableDrawer3_COUNT, kTableDrawer4_COUNT };
        for (int i = 0; i < 5; ++i)
        {
            MovingPart d;
            d.model = Load("models/table/table_drawer" + std::to_string(i) + ".obj");
            d.samples = drawerSamples[i];
            d.count = drawerCounts[i];
            drawers.push_back(std::move(d));
        }

        candleWax = Load("models/candle/candle.obj");
        fridgeBody = Load("models/fridge/fridge_body.obj");
        fridgeDoor = Load("models/fridge/fridge_door.obj");
        plant = Load("models/plant/plant.obj");
        shelf = Load("models/shelf/shelf.obj");
        clock = Load("models/clock/source/Saat.fbx");

        for (int i = 0; i < kCandleFrames; ++i)
        {
            char name[64];
            std::snprintf(name, sizeof(name), "models/candle/candle_flame_%02d.obj", i);
            flames.push_back(Load(name));
        }

        flashlightBody = Load("models/flashlight/flashlight.obj");
        flashlightLens = Load("models/flashlight/flashlight_light.obj");
        flashlightButton.model = Load("models/flashlight/flashlight_button.obj");
        flashlightButton.samples = kFlashlight_button;
        flashlightButton.count = kFlashlight_button_COUNT;
    }

        void Update(float dt)
    {
        time += dt;
        if (shot != NoShot)
        {
            shotTimer += dt;
            if (shotTimer >= ShotLength())
            {
                if (shot == FlashlightShot)
                    flashlightOn = !flashlightOn;
                shot = NoShot;
                shotTimer = 0.0f;
            }
        }
    }

    bool PressE(const glm::vec3& playerPos, float playerYaw)
    {
        if (shot != NoShot)
            return true;
        float best = 1.0e9f;
        float distance = 0.0f;
        ShotType pick = NoShot;
        if (CanReach(fridgePos, playerPos, playerYaw, distance) && distance < best)
        {
            best = distance;
            pick = FridgeShot;
        }
        if (CanReach(tablePos, playerPos, playerYaw, distance) && distance < best)
        {
            best = distance;
            pick = DeskShot;
        }
        if (CanReach(flashlightPos, playerPos, playerYaw, distance) && distance < best)
        {
            best = distance;
            pick = FlashlightShot;
        }
        if (pick == NoShot)
            return false;
        shot = pick;
        shotTimer = 0.0f;
        return true;
    }

    bool IsShotPlaying() const
    {
        return shot != NoShot;
    }

    void ShotCamera(glm::vec3& cameraPosition, glm::vec3& cameraTarget) const
    {
        glm::vec3 shotPosition;
        glm::vec3 shotTarget;
        if (shot == FridgeShot)
        {
            shotPosition = fridgePos + glm::vec3(1.3f, 1.35f, -2.3f);
            shotTarget = fridgePos + glm::vec3(0.35f, 0.8f, -0.35f);
        }
        else if (shot == DeskShot)
        {
            shotPosition = tablePos + glm::vec3(-2.0f, 1.3f, -0.3f);
            shotTarget = tablePos + glm::vec3(0.0f, 0.55f, 0.0f);
        }
        else
        {
            shotPosition = flashlightPos + glm::vec3(0.35f, 0.75f, -0.65f);
            shotTarget = flashlightPos + glm::vec3(-0.15f, 0.05f, -0.1f);
        }

        const float blend = ShotBlend();
        cameraPosition = glm::mix(cameraPosition, shotPosition, blend);
        cameraTarget = glm::mix(cameraTarget, shotTarget, blend);
    }

    // Sends the flashlight beam to the shader. Called before the room is drawn so the walls and floor are lit.
    void ApplyLight(Shader& shader, bool inThisRoom) const
    {
        const bool on = inThisRoom && FlashlightLit();
        shader.setBool("spotLightOn", on);
        if (!on)
            return;
        const glm::mat4 m = FlashlightMatrix();
        // the lens is at the +X end of the flashlight model, 2.5 cm above its bottom
        const glm::vec3 lens = glm::vec3(m * glm::vec4(0.145f, 0.0245f, 0.0f, 1.0f));
        const glm::vec3 forward = glm::normalize(glm::vec3(m * glm::vec4(1.0f, 0.0f, 0.0f, 0.0f)));
        shader.setVec3("spotPosition", lens);
        shader.setVec3("spotDirection", forward);
        shader.setVec3("spotColor", FlashlightColor() * BeamFlicker());
        shader.setFloat("spotCutOff", std::cos(glm::radians(beamInnerAngle)));
        shader.setFloat("spotOuterCutOff", std::cos(glm::radians(beamOuterAngle)));
        shader.setFloat("spotConstant", 1.0f);      // these three set how far the light reaches (about 30 m)
        shader.setFloat("spotLinear", 0.14f);
        shader.setFloat("spotQuadratic", 0.07f);
    }

    void Draw(Shader& shader, bool horrorOn = false, float horrorTime = 0.0f)
    {
        shader.setBool("useSkinning", false);
        shader.setFloat("uvScale", 1.0f);

       
        const glm::mat4 tablePlace = Place(tablePos, tableYaw);
        const float tableTicks = playTable ? LoopTicks(kTableAnimSeconds) : DeskTicks();
        shader.setMat4("model", tablePlace);
        table->Draw(shader);
        for (MovingPart& d : drawers)
        {
            shader.setMat4("model", tablePlace * Sample(d.samples, d.count, tableTicks));
            d.model->Draw(shader);
        }

        // el candle
glm::mat4 candlePlace =
    Place(candlePos, candleYaw) *
    glm::scale(glm::mat4(1.0f), glm::vec3(candleScale));
//horror effect
if (horrorOn)
{
    float rise = std::min(horrorTime / 2.0f, 1.0f);
    float height = rise * (0.35f + 0.08f * std::sin(horrorTime * 2.0f));

    candlePlace = glm::translate(
        glm::mat4(1.0f),
        glm::vec3(0.0f, height, 0.0f)
    ) * candlePlace;
}        shader.setMat4("model", candlePlace);
        candleWax->Draw(shader);
        int frame = 0;
        if (playCandle && kCandleFrames > 1)
        {
          
            const int cycle = 2 * (kCandleFrames - 1);
            const int k = static_cast<int>(time * kTicksPerSecond) % cycle;
            frame = (k < kCandleFrames) ? k : cycle - k;
        }
        flames[frame]->Draw(shader);

        // ---- flashlight: lying on the floor, button pressed in, lens glowing while it is on ----
        glm::mat4 flashPlace = FlashlightMatrix();
        // the flashlight floats during horror zeyadet ta2keed
        if (horrorOn)
            flashPlace = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.12f + std::sin(horrorTime * 1.5f) * 0.06f, 0.0f)) * flashPlace;
        shader.setMat4("model", flashPlace);
        flashlightBody->Draw(shader);
                float buttonTicks = 0.0f;
        if (shot == FlashlightShot)
                        buttonTicks = std::min(shotTimer * kTicksPerSecond, 35.0f);        
        shader.setMat4("model", flashPlace * Sample(flashlightButton.samples, flashlightButton.count, buttonTicks));
        flashlightButton.model->Draw(shader);
                if (FlashlightLit())
        {
        
            shader.setMat4("model", flashPlace * glm::translate(glm::mat4(1.0f), glm::vec3(0.001f, 0.0f, 0.0f)));
            flashlightLens->Draw(shader);
        }

        
        const glm::mat4 fridgePlace = Place(fridgePos, fridgeYaw);
        shader.setMat4("model", fridgePlace);
        fridgeBody->Draw(shader);
        glm::mat4 door = glm::translate(fridgePlace, fridgeHinge);
        door = glm::rotate(door, glm::radians(FridgeDoorAngle()), glm::vec3(0.0f, 1.0f, 0.0f));
        door = glm::translate(door, -fridgeHinge);
        shader.setMat4("model", door);
        fridgeDoor->Draw(shader);
        shader.setMat4("model", Place(plantPos, plantYaw));
        plant->Draw(shader);
        shader.setMat4("model", Place(shelfPos, shelfYaw));
        shelf->Draw(shader);
        
        const float clockScale = clockSize / 84.47f;
        const glm::mat4 clockPlace = glm::scale(Place(clockPos, clockYaw), glm::vec3(clockScale));
        const float minuteAngle = horrorOn ? -time * 720.0f : -(time * 6.0f);
        const float hourAngle = minuteAngle / 12.0f;
        shader.setMat4("model", clockPlace);
        clock->meshes[1].Draw(shader);
        shader.setMat4("model", glm::rotate(clockPlace, glm::radians(hourAngle), glm::vec3(0.0f, 0.0f, 1.0f)));
        clock->meshes[0].Draw(shader);
        shader.setMat4("model", glm::rotate(clockPlace, glm::radians(minuteAngle), glm::vec3(0.0f, 0.0f, 1.0f)));
        clock->meshes[2].Draw(shader);
    }

    // true if the point is inside the table (used by Scene2::IsWalkable)
    bool Blocks(const glm::vec3& p) const
    {
        if (p.x <= -3.80f && p.z >= 4.28f) return true;
        if (p.x <= -3.79f && p.z <= -4.32f) return true;
        if (p.x >= 1.52f && p.z <= -4.00f) return true;
        return p.x >= blockMinX && p.x <= blockMaxX && p.z >= blockMinZ && p.z <= blockMaxZ;
    }
};

#endif
