//HERE WILL BE SCENE 2 EL HWA GOWA EL ASYLUM
//room 1 = brick room (main_room), room 2 = theRoom (creepy), a door in each one leads to the other

#ifndef SCENE2_H
#define SCENE2_H
#include "robin_character.h"
#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"
#include "room_props.h"

struct RoomDoor
{
    glm::vec3 position;     // middle of the door on the floor
    float facing;           // to adjust the door bybos n7yeten hasab el room
    bool open = false;
    float angle = 0.0f;     // 0 = closed, 90 = open
};

class Scene2
{
private:
    Model room;             // room 1
    Model wheelchair;  //ashan haythat fe room 1
    float wheelchairAnimationTime = -1.0f; //-1 ma3na eno not working
    Model theRoom;          // room 2
    Model metalRack; //btban abl el crowbar
    Model crowbar;     // crowbar object
    Model blood; ///blod bas taht robin
    RobinCharacter robin;
   

    Model doorFrame;
    Model doorLeaf;
    Model doorway;          // black rectangle behind the door
    RoomProps props;

    // Reuse the same textured ground as the outdoor scene. It sits just below
    // the room floors and fills the surrounding area in cutaway camera views.
    Model surroundingGround;
    glm::mat4 surroundingGroundTransform;

    // door1 on the far wall of the side room (room 1), door2 on the back wall of room 2
    RoomDoor door1 = { glm::vec3(5.69f, 0.0f, 1.4f), -90.0f };
    RoomDoor door2 = { glm::vec3(0.0f, 0.0f, -2.97f*2.4f+0.145f), 0.0f }; //SCALED CHANGE 2.4 IF NEED MORE

    // a rectangle on the floor
    struct Area { float minX, maxX, minZ, maxZ; };

    // where batman can walk perimeters and avoiding middle chair
    Area mainPart = { -4.39f, 1.89f, -4.98f, 4.85f };   // big part of room 1
    Area sidePart = { 1.80f, 5.44f, -2.55f, 2.19f };    // the side room of room 1
    Area room2Area = { -2.45f*2.4f+0.4f, 2.45f*2.4F -0.4f, -2.97f*2.4f+0.4f, 2.97f*2.4f-0.4f };  // room 2 SCALED
    Area chairArea = { -0.74f, 0.74f, -0.68f, 0.68f };  // chair in the middle of room 2

    bool IsIn(const glm::vec3& p, const Area& a) const //to indicate batman mmkn ymshy hena or no only in the allowed areas not thru walls and stuff
    {
        return p.x >= a.minX && p.x <= a.maxX && p.z >= a.minZ && p.z <= a.maxZ;
    }

    bool IsWalkable(const glm::vec3& p) const
    {
        if (currentRoom == 1)
        {
            // Invisible collision area around the wheelchair
            bool hitsWheelchair =
                p.x >= 3.31f && p.x <= 4.51f &&
                p.z >= -1.98f && p.z <= -0.42f;

            return (IsIn(p, mainPart) || IsIn(p, sidePart))
                && !props.Blocks(p)
                && !hitsWheelchair;
        }

        return IsIn(p, room2Area) && !IsIn(p, chairArea);
    }

    RoomDoor& CurrentDoor() { return currentRoom == 1 ? door1 : door2; } //CAN MODIFY FOR PRESSE AND TRYUSEDOOR
    const RoomDoor& CurrentDoor() const { return currentRoom == 1 ? door1 : door2; } //READ ONLY FOR ISNEARDOOR AND DRAW

    // the way a door looks
    static glm::vec3 FrontOf(const RoomDoor& door)
    {
        return glm::vec3(std::sin(glm::radians(door.facing)), 0.0f, std::cos(glm::radians(door.facing)));
    }

    void DrawDoor(Shader& shader, const RoomDoor& door)
    {   //place the door
        glm::mat4 place = glm::mat4(1.0f);
        place = glm::translate(place, door.position);
        place = glm::rotate(place, glm::radians(door.facing), glm::vec3(0.0f, 1.0f, 0.0f));
        //place frame
        shader.setMat4("model", place);
        doorFrame.Draw(shader);
        //place the void behind the door
        glm::mat4 dark = glm::translate(place, glm::vec3(0.0f, 0.0f, -0.06f));
        dark = glm::scale(dark, glm::vec3(0.98f, 2.06f, 1.0f));
        shader.setMat4("model", dark);
        doorway.Draw(shader);
        //moving door leaf
        const glm::vec3 hinge(0.484f, 0.0f, 0.0f);
        glm::mat4 leaf = glm::translate(place, hinge);
        leaf = glm::rotate(leaf, glm::radians(door.angle), glm::vec3(0.0f, 1.0f, 0.0f));
        leaf = glm::translate(leaf, -hinge);
        shader.setMat4("model", leaf);
        doorLeaf.Draw(shader);
    }

public:
    int currentRoom = 1;
    glm::vec3 spawnPosition = glm::vec3(-1.3f, 0.0f, -4.3f);   // coming in from outside
        float doorReach = 2.0f;                                     // how close to press E
    float doorViewAngle = 50.0f;                                // how far batman can look away from the door

    // camera shot while a door opens or closes
    bool doorShotPlaying = false;
    float doorShotTimer = 0.0f;
    float doorShotTime = 2.6f;

    Scene2()
        : room(RESOURCES_DIR "models/main_room/room.obj"),
          wheelchair(RESOURCES_DIR "models/wheelchair/source/wheelchair_old.fbx"),
          theRoom(RESOURCES_DIR "models/theroom/theRoom.obj"),
          metalRack(RESOURCES_DIR "models/metal_rack/source/worn_metal_rack.fbx"),
          crowbar(RESOURCES_DIR "models/crowbar/source/Crowbar.FBX"),// crowbar initilaizer
          blood(RESOURCES_DIR "models/blood/source/sangre.fbx"), // 3ashan yetresm before robin
          robin(RESOURCES_DIR "models/robin/source/Dying.fbx"), //robin iniitalizer
          doorFrame(RESOURCES_DIR "models/roomdoor/door1_frame.obj"),
          doorLeaf(RESOURCES_DIR "models/roomdoor/door1_leaf.obj"),
          doorway(RESOURCES_DIR "models/doorway/doorway.obj"),
          surroundingGround(RESOURCES_DIR "models/outsideground/plane.fbx")
    {
        // Match Scene1's outdoor ground size and texture. Re-centre the imported
        // plane from its actual bounds, then lower it slightly so the room's
        // own floor meshes remain visible above it without z-fighting.
        glm::vec3 groundLocalCenter(0.0f);
        if (surroundingGround.hasBounds)
        {
            groundLocalCenter.x =
                (surroundingGround.boundsMin.x + surroundingGround.boundsMax.x) * 0.5f;
            groundLocalCenter.y = surroundingGround.boundsMin.y;
            groundLocalCenter.z =
                (surroundingGround.boundsMin.z + surroundingGround.boundsMax.z) * 0.5f;
        }

        constexpr float groundScale = 0.75f; // same approximately 300x300 ground as Scene1
        surroundingGroundTransform =
            glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -0.06f, 0.0f)) *
            glm::scale(glm::mat4(1.0f), glm::vec3(groundScale)) *
            glm::translate(glm::mat4(1.0f), -groundLocalCenter);
    }

    glm::vec3 ClampMove(const glm::vec3& oldPos, glm::vec3 prop) const
    {
        prop.y = 0.0f;
        if (!IsWalkable(prop))
        {
            // hit a wall means slide along the wall
            const glm::vec3 onlyX(prop.x, 0.0f, oldPos.z);
            const glm::vec3 onlyZ(oldPos.x, 0.0f, prop.z);
            if (IsWalkable(onlyX)) prop = onlyX;
            else if (IsWalkable(onlyZ)) prop = onlyZ;
            else prop = oldPos;
        }
        return prop;
    }

    // keep the follow camera inside the walls and under the ceiling
    glm::vec3 ClampCamera(glm::vec3 cam) const
    {
        if (currentRoom == 1)
        {
            cam.x = std::clamp(cam.x, -4.59f, 5.64f);
            if (cam.x > 2.29f) cam.z = std::clamp(cam.z, -2.75f, 2.39f);   // inside the side room
            else cam.z = std::clamp(cam.z, -5.18f, 5.05f);
            cam.y = std::min(cam.y, 2.56f);
        }
        else
        {
            cam.x = std::clamp(cam.x, -2.45f*2.4f+0.2f, 2.45f*2.4f-0.2f); //SCALING HERE TOO SCALING ROOM SCALE ROOM
            cam.z = std::clamp(cam.z, -2.97f*2.4f+0.2f, 2.97f*2.4f-0.2f);
            cam.y = std::min(cam.y, 2.95f);
        }
        return cam;
    }

        bool IsNearDoor(const glm::vec3& playerPos, float playerYaw) const
    {
        glm::vec3 toDoor = CurrentDoor().position - playerPos;
        toDoor.y = 0.0f;
        const float distance = glm::length(toDoor);
        if (distance > doorReach)
            return false;
        // batman has to look at the door
        const glm::vec3 forward(std::sin(playerYaw), 0.0f, std::cos(playerYaw));
        return glm::dot(forward, toDoor / distance) >= std::cos(glm::radians(doorViewAngle));
    }

    // E to open/close the door of the room batman is in
    void PressE(const glm::vec3& playerPos, float playerYaw)
    {
        if (doorShotPlaying)
            return;

         if (currentRoom == 1 && props.PressE(playerPos, playerYaw))
            return;

        // Check whether Batman is interacting with the wheelchair
        if (currentRoom == 1 && wheelchairAnimationTime < 0.0f)
        {
            glm::vec3 toChair =
                glm::vec3(3.91f, 0.0f, -1.2f) - playerPos;

            toChair.y = 0.0f;

            float distance = glm::length(toChair);

            glm::mat4 facingRotation = glm::rotate(
                glm::mat4(1.0f),
                playerYaw,
                glm::vec3(0.0f, 1.0f, 0.0f)
            );

            glm::vec3 forward = glm::vec3(
                facingRotation * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)
            );

            if (distance <= 2.5f && distance > 0.001f &&
                glm::dot(forward, toChair / distance) >=
                glm::cos(glm::radians(45.0f)))
            {
                wheelchairAnimationTime = 0.0f;
                return;
            }
        }

        // Existing door interaction
        if (!IsNearDoor(playerPos, playerYaw))
            return;

        CurrentDoor().open = !CurrentDoor().open;
        doorShotPlaying = true;
        doorShotTimer = 0.0f;
    }

    bool IsDoorShotPlaying() const
    {
        return doorShotPlaying || props.IsShotPlaying();
    }

    // camera slides in front of the door, watches it swing, then slides back to batman
    void DoorCamera(glm::vec3& cameraPosition, glm::vec3& cameraTarget) const
    {
        if (props.IsShotPlaying())
        {
            props.ShotCamera(cameraPosition, cameraTarget);
            return;
        }
        const RoomDoor& door = CurrentDoor();
        const glm::vec3 shotPosition = door.position + FrontOf(door) * 2.4f + glm::vec3(0.0f, 1.2f, 0.0f);
        const glm::vec3 shotTarget = door.position + glm::vec3(0.0f, 1.0f, 0.0f);

        // 0 = normal camera, 1 = door camera (0.5 s to slide in, 0.5 s to slide out)
        const float blend = std::clamp(std::min(doorShotTimer, doorShotTime - doorShotTimer) / 0.5f, 0.0f, 1.0f);
        cameraPosition = glm::mix(cameraPosition, shotPosition, blend);
        cameraTarget = glm::mix(cameraTarget, shotTarget, blend);
    }

    void Update(float dt)
    {
        props.Update(dt);

         if (wheelchairAnimationTime >= 0.0f)
        {
            wheelchairAnimationTime += dt;

            if (wheelchairAnimationTime >= 2.0f)
                wheelchairAnimationTime = -1.0f;
        }

        if (doorShotPlaying)
        {   doorShotTimer += dt;
            if (doorShotTimer >= doorShotTime)
                doorShotPlaying = false;                  // back to normal navigation
        }
        const float step = 60.0f * dt;                    // 90 degrees in 1.5 s
        for (RoomDoor* door : { &door1, &door2 })
        {
            const float target = door->open ? 90.0f : 0.0f;
            door->angle += std::clamp(target - door->angle, -step, step);
        }

    }

    // walking into an open door makes u appear in front of the other room's door
    bool TryUseDoor(glm::vec3& playerPos, float& playerYaw)
    {
        RoomDoor& door = CurrentDoor();
        if (door.angle < 80.0f)
            return false;                                 // not open enough

        const glm::vec3 front = FrontOf(door);
        const glm::vec3 d = playerPos - door.position;
        const float distanceFromDoor = glm::dot(d, front);                   // how far into the room must be in correct position to tp
        const float sideways = glm::length(d - front * distanceFromDoor);    // how far from the middle must be at the door msh gambo
        if (distanceFromDoor > 0.6f || sideways > 0.45f)
            return false;                                 // not standing in the doorway

        door.open = false;                                // close it behind him
        door.angle = 0.0f;
        currentRoom = (currentRoom == 1) ? 2 : 1;

        const RoomDoor& arrive = CurrentDoor();
        const glm::vec3 arriveFront = FrontOf(arrive);
        playerPos = arrive.position + arriveFront * 1.0f;                     // in front of the door
        playerYaw = std::atan2(arriveFront.x, arriveFront.z);                 // looking into the room
        return true;
    }

   // void Draw(Shader& shader)
   // {
       // shader.setBool("useSkinning", false);
       // shader.setFloat("uvScale", 1.0f);
       // shader.setMat4("model", glm::mat4(1.0f));
      //  if (currentRoom == 1)
     //       room.Draw(shader);
       // else
       //     theRoom.Draw(shader);
     //   DrawDoor(shader, CurrentDoor());
   // }
void Draw(Shader& shader, bool cutawayView = false, bool horrorOn = false, float horrorTime = 0.0f)    {
        shader.setBool("useSkinning", false);
        shader.setFloat("uvScale", 1.0f);
        shader.setMat4("model", glm::mat4(1.0f));
        props.ApplyLight(shader, currentRoom == 1);

        if (currentRoom == 1)
        {
           for (int i = 0; i < static_cast<int>(room.meshes.size()); i++)
            {
                if (cutawayView && i == 3)      // mesh 3 is the ceiling
                    continue;
                room.meshes[i].Draw(shader);
            }

              //est3mlt hena ellmafrood refernce dimensions el bab          // Wheelchair in Room 1
                        // Wheelchair in Room 1
            glm::mat4 wheelchairTransform(1.0f);

            // Position in the room
            wheelchairTransform = glm::translate(
                wheelchairTransform,
                glm::vec3(3.91f, 0.0f, -1.2f)
            );

            // Convert Z-up to Y-up
            wheelchairTransform = glm::rotate(
                wheelchairTransform,
                glm::radians(-90.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            );

            // Calculate animation size
            float scaleMultiplier = 1.0f;

            if (wheelchairAnimationTime >= 0.0f)
            {
                float progress = wheelchairAnimationTime / 2.0f;

                scaleMultiplier =
                    1.0f + 0.8f * 4.0f * progress * (1.0f - progress);
            }

            // Apply original scale and animation
            wheelchairTransform = glm::scale(
                wheelchairTransform,
                glm::vec3(0.015f * scaleMultiplier)
            );

            // Recenter the imported model around its bottom
            wheelchairTransform = glm::translate(
                wheelchairTransform,
                glm::vec3(-0.2006f, -0.9154f, 0.566107f)
            );

            shader.setMat4("model", wheelchairTransform);
            wheelchair.Draw(shader);

            shader.setMat4("model", glm::mat4(1.0f));

           
            props.Draw(shader, horrorOn, horrorTime);
    }
        else
        {

            glm::mat4 roomScale = glm::scale(glm::mat4(1.0f), glm::vec3(2.4f, 1.0f, 2.4f));
            shader.setMat4("model", roomScale);
            if (!cutawayView)
                theRoom.meshes[0].Draw(shader);   // ceiling
            theRoom.meshes[1].Draw(shader);   // walls + floor
            theRoom.meshes[3].Draw(shader);   // light + cable

                        // Metal rack in the left corner of Room 2
            glm::mat4 rackTransform(1.0f);

            // Position it in the far-left corner
            rackTransform = glm::translate(
                rackTransform,
                glm::vec3(-4.7f, 0.0f, 5.9f)
            );

            // Convert Z-up to Y-up
            rackTransform = glm::rotate(
                rackTransform,
                glm::radians(-90.0f),
                glm::vec3(1.0f, 0.0f, 0.0f)
            );

            shader.setMat4("model", rackTransform);
            metalRack.Draw(shader);
            // chair stays normal size in the middle
 // the chair turns slowly during horror ben 
            glm::mat4 chairTransform(1.0f);
            if (horrorOn)
{
    float rise = std::min(horrorTime / 2.0f, 1.0f);
    float height = rise * (0.45f + 0.10f * std::sin(horrorTime * 1.5f));

    chairTransform = glm::translate(
        chairTransform,
        glm::vec3(0.0f, height, 0.0f)
    );
}

            // Animate the crowbar sliding away from the chair during horror.

            const glm::vec3 crowbarStart(0.95f, 0.032f, 1.1f);
            const glm::vec3 crowbarEnd(2.1f, 0.032f, 2.55f);

            float moveProgress = 0.0f;

            if (horrorOn)
            {
                // Wait 1 second, then move over 3 seconds.
                moveProgress = std::clamp(
                    (horrorTime - 1.0f) / 3.0f,
                    0.0f,
                    1.0f
                );

                // Smooth the beginning and ending of the movement.
                moveProgress = moveProgress * moveProgress *
                    (3.0f - 2.0f * moveProgress);
            }

            // Move the crowbar between its starting and ending positions.
            glm::vec3 crowbarPosition = glm::mix(
                crowbarStart,
                crowbarEnd,
                moveProgress
            );

            glm::mat4 crowbarTransform(1.0f);

            crowbarTransform = glm::translate(
                crowbarTransform,
                crowbarPosition
            );

            // Slightly turn the crowbar as it moves.
            crowbarTransform = glm::rotate(
                crowbarTransform,
                glm::radians(12.0f * moveProgress),
                glm::vec3(0.0f, 1.0f, 0.0f)
            );

            // Keep it lying horizontally on the floor.
            crowbarTransform = glm::rotate(
                crowbarTransform,
                glm::radians(90.0f),
                glm::vec3(0.0f, 0.0f, 1.0f)
            );

            // Keep its imported scale.
            crowbarTransform = glm::scale(
                crowbarTransform,
                glm::vec3(0.001f)
            );

        shader.setMat4("model", crowbarTransform);
        crowbar.Draw(shader);

        shader.setMat4("model", chairTransform);
        theRoom.meshes[2].Draw(shader);   // chair

        if (horrorOn)
        {
            using namespace glm;

            // Blood grows over 3 seconds.
            float progress = std::clamp(
                horrorTime / 3.0f,
                0.0f,
                1.0f
            );

            // Smooth growth rather than a sudden linear expansion.
            progress = progress * progress * (3.0f - 2.0f * progress);

            // Start small, then reach the final size.
            float growth = 0.06f + 0.94f * progress;

            if (blood.hasBounds)
            {
                vec3 bloodMin = blood.boundsMin;
                vec3 bloodMax = blood.boundsMax;
                vec3 bloodCenter = (bloodMin + bloodMax) * 0.5f;
                vec3 bloodDimensions = bloodMax - bloodMin;

                if (bloodDimensions.x > 0.0001f &&
                    bloodDimensions.z > 0.0001f)
                {
                    // Final blood footprint: 1.65 wide and 0.82 deep.
                    // These are initial values we can fine-tune after testing.
                    vec3 bloodScale(
                        (1.75f / bloodDimensions.x) * growth,
                        0.00005f,
                        (0.87f / bloodDimensions.z) * growth
                    );

                    mat4 bloodTransform(1.0f);

                    // Place the pool beneath Robin, slightly above the floor.
                    bloodTransform = translate(
                        bloodTransform,
                        vec3(3.0f, 0.004f, 3.0f)
                    );

                    bloodTransform = scale(
                        bloodTransform,
                        bloodScale
                    );

                    // Center the pool and place its lowest point on the floor.
                    bloodTransform = translate(
                        bloodTransform,
                        vec3(-bloodCenter.x, -bloodMin.y, -bloodCenter.z)
                    );

                    shader.setBool("useSkinning", false);
                    shader.setFloat("uvScale", 1.0f);
                    shader.setMat4("model", bloodTransform);

                    blood.Draw(shader);
                }
            }

            // Robin appears at the same time as the blood.
            robin.Draw(shader);
        }
        }
        DrawDoor(shader, CurrentDoor());
    }
};

#endif
