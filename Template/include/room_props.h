// Table + candle + flashlight for the BIG ROOM (room 1) of Scene 2.
// Change the numbers in the "PLACEMENT" block to move things around.

#ifndef ROOM_PROPS_H
#define ROOM_PROPS_H

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

#include "shader.h"
#include "model.h"


class RoomProps
{
private:
    Model table;
    Model candle;
    Model flashlight;

    // ---------------- PLACEMENT (world units = meters, floor is y = 0) ----------------
    // table: against the east wall, north of the side-room opening
    glm::vec3 tablePos = glm::vec3(1.835f, 0.0f, 4.0f);
    float tableYaw = 90.0f;            // add 180 if the desk faces the wall

    // candle: on the table top (table top is at y = 0.79)
    glm::vec3 candlePos = glm::vec3(1.75f, 0.79f, 3.55f);
    float candleYaw = 0.0f;

    // flashlight: lying on the table top
    glm::vec3 flashlightPos = glm::vec3(1.75f, 0.79f, 4.25f);
    float flashlightYaw = 25.0f;

    // table footprint (the player cannot walk into it)
    float blockMinX = 1.40f, blockMaxX = 2.27f;
    float blockMinZ = 3.20f, blockMaxZ = 4.80f;
    // -----------------------------------------------------------------------------------

    void DrawOne(Shader& shader, Model& model, const glm::vec3& pos, float yawDeg, float scale)
    {
        glm::mat4 m = glm::translate(glm::mat4(1.0f), pos);
        m = glm::rotate(m, glm::radians(yawDeg), glm::vec3(0.0f, 1.0f, 0.0f));
        m = glm::scale(m, glm::vec3(scale));
        shader.setMat4("model", m);
        model.Draw(shader);
    }

public:
    RoomProps()
        : table(RESOURCES_DIR "models/table/table.obj"),
          candle(RESOURCES_DIR "models/candle/candle.obj"),
          flashlight(RESOURCES_DIR "models/flashlight/flashlight.obj")
    {
    }

    void Draw(Shader& shader, bool horrorOn = false, float horrorTime = 0.0f)
    {
        shader.setBool("useSkinning", false);
        shader.setFloat("uvScale", 1.0f);
        DrawOne(shader, table, tablePos, tableYaw, 1.0f);
        DrawOne(shader, candle, candlePos, candleYaw, 1.0f);
// the flashlight floats during horror zeyadet ta2keed
        glm::vec3 flashlightPosition = flashlightPos;

        if (horrorOn)
            flashlightPosition.y += 0.12f + std::sin(horrorTime * 1.5f) * 0.06f;

        DrawOne(shader, flashlight, flashlightPosition, flashlightYaw, 1.0f);
        }

    // true if the point is inside the table (used by Scene2::IsWalkable)
    bool Blocks(const glm::vec3& p) const
    {
        return p.x >= blockMinX && p.x <= blockMaxX && p.z >= blockMinZ && p.z <= blockMaxZ;
    }
};

#endif
