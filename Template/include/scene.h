#ifndef SCENE_H
#define SCENE_H

#include <algorithm>
#include <cmath>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "shader.h"
#include "model.h"
#include "animation.h"

// SCENE 1 aka outside the asylum at night (ground, fence, building, plants, etc)
class Scene1
{
private:
    Model ground;
    glm::mat4 groundTransform;
    Model building;
    glm::mat4 buildingTransform;
    Model doorFrame;
    Model doorLeft;
    Model doorRight;
    Model doorway;
    glm::mat4 doorwayTransform;
    Model doorSwitch;
    glm::mat4 doorSwitchTransform;

    bool switchOn= false;
    float doorAngle=0.0f;//-90 when opened
    float leverAngle=-90.0f; //0 when on
    //lever camera change
    bool switchShotPlaying = false;
    float switchShotTimer = 0.0f;
    float switchShotTime = 3.8f;   
    float doorDelay = 1.2f;
    //cat :3
    Model cat;
    AnimationClip catClip;
    BakedAnimator catAnimator;
    GLuint catBoneBuffer = 0;
    GLuint catBoneTexture = 0;
    bool catPlaying = false;
    float catTimer = 0.0f;

    //street lamps
    Model streetLamp;
    Model streetLampGlow;

    //fence and gate and speedsign
    Model fence;
    Model gateFrame;
    Model gateLeaf;
    Model speedSign;
    bool gateOpen = false;
    float gateAngle = 0.0f;          // 90 when open
    bool gateShotPlaying = false;
    float gateShotTimer = 0.0f;
    float gateShotTime = 2.6f;
    float gateShotSide = -1.0f;      // which side batman is on -1 outside, 1 inside


    //trash and tree
    Model tree;
    Model trashBody;
    Model trashLid;
    bool trashPlaying = false;
    float trashTimer = 0.0f;
    float trashTime = 3.2f;
    float trashLidAngle = 0.0f;

    //lamp and boxes
    Model boxes;
    Model oldLamp;
    Model oldLampGlow;

public:
    // so batman doesnt walk off edge
    float minX= -29.0f; // playable area; the ground extends beyond these limits
    float maxX= 29.0f;
    float minZ= -29.0f;
    float maxZ= 29.0f;

    //everything related to batman walking up the stairs w opening door w keda
    float porchHalfWidth=3.0f;
    float stairsStartZ= 11.1f; //first selema
    float stairsEndZ= 12.3f; //akher selema
    float porchHeight= 0.5f;
    float wallZ= 14.95f; //dont walk into wall yaany
    float doorHalfWidth= 1.2f; //walkable doorway
    float insideZ= 15.4f; //akhrak before scene switch

    // building walls seen from above (measured from building.obj)
    float playerRadius= 0.4f;          // how close batman can get to a wall
    float porchOuterHalfWidth= 3.5f;   // stone sides of the stairs
    float porchFrontZ= 11.2f;          // front of the stairs
    float buildingHalfWidth= 9.0f;     // building walls are at x = -9 and x = 9
    float buildingFrontZ= 15.35f;      // front wall

    glm::vec3 doorSwitchPosition= glm::vec3(-2.4f, 1.7f, 15.3f);
    float doorSwitchReach= 2.0f;
    float doorSwitchViewAngle= 50.0f;   // how far batman can look away from the switch

    // cat in front of the building on batman's left
    glm::vec3 catPosition = glm::vec3(5.5f, 0.0f, 13.0f);
    float catFacing = 180.0f;     // looks forward
    float catScale = 0.90f;
    float catReach = 2.0f;        // how close batman has to be
    float catViewAngle = 45.0f;   // how far batman can look away from her and still press E
    float catRadius = 0.6f;       // batman cant walk through her

    //street lamps
    float streetLampSpacing=10.0f;
    float streetLampFacing= 90.0f;
    float streetLampRadius=0.3f;

    //fence and gate
    glm::vec3 gatePosition = glm::vec3(0.0f, 0.0f, 2.6f);   // middle of the gate
    float gateReach = 2.0f;          // how close batman has to be
    float gateViewAngle = 50.0f;     // how far batman can look away from the gate


    //tree and trash
    glm::vec3 treePosition= glm::vec3(-10.5f, 0.0f, 10.5f);
    float treeRadius= 0.4f; //only wood blocks batman leaves are fine
    glm::vec3 trashPosition=glm::vec3(-5.5f,0.0f,13.0f);
    float trashRadius= 0.4f;
    float trashReach = 2.0f;         // how close batman has to be
    float trashViewAngle = 45.0f;

    //lamp and boxes
    glm::vec3 boxesPosition = glm::vec3(7.1f, 0.0f, 13.4f);   // next to the cat
    float boxesRadius = 0.6f;
    float oldLampRadius = 0.2f;
    glm::vec3 oldLampPos(int i) const{
        if (i == 0)
            return treePosition + glm::vec3(0.9f, 0.0f, -1.0f);   // next to the tree
        return catPosition + glm::vec3(0.8f, 0.0f, -0.9f);        // near the cat and the boxes
    }

    // loading everything in scene1 (outside)
    Scene1()
        : ground(RESOURCES_DIR "models/outsideground/plane.fbx"),
        building(RESOURCES_DIR "models/building/building.obj"),
        doorFrame(RESOURCES_DIR "models/outsidedoor/door_frame.obj"),
        doorLeft(RESOURCES_DIR "models/outsidedoor/door_left.obj"),
        doorRight(RESOURCES_DIR "models/outsidedoor/door_right.obj"),
        doorway(RESOURCES_DIR "models/doorway/doorway.obj"),
        doorSwitch(RESOURCES_DIR "models/doorswitch/Switch.fbx"),
        cat(RESOURCES_DIR "models/blackcat/source/BlackCat.fbx"),
        catClip(RESOURCES_DIR "models/blackcat/animations/CatAnimations.fbx", "LookingAround"),
        catAnimator(cat, catClip),
        streetLamp(RESOURCES_DIR "models/streetlamp/streetlamp_body.obj"),
        streetLampGlow(RESOURCES_DIR "models/streetlamp/streetlamp_glow.obj"),
        fence(RESOURCES_DIR "models/fence/fence.obj"),
        gateFrame(RESOURCES_DIR "models/gate/gate_frame.obj"),
        gateLeaf(RESOURCES_DIR "models/gate/gate_leaf.obj"),
        speedSign(RESOURCES_DIR "models/speedsign/speedsign.obj"),
        tree(RESOURCES_DIR "models/tree/tree.obj"),
        trashBody(RESOURCES_DIR "models/trashcan/trashcan_body.obj"),
        trashLid(RESOURCES_DIR "models/trashcan/trashcan_lid.obj"),
        boxes(RESOURCES_DIR "models/boxes/boxes.obj"),
        oldLamp(RESOURCES_DIR "models/oldlamp/oldlamp.obj"),
        oldLampGlow(RESOURCES_DIR "models/oldlamp/oldlamp_glow.obj")
    {
        // the cat's bones get their own buffer (same as batman and the joker in main.cpp)
        const auto& catBones = catAnimator.GetFinalBoneMatrices();
        glGenBuffers(1, &catBoneBuffer);
        glBindBuffer(GL_TEXTURE_BUFFER, catBoneBuffer);
        glBufferData(GL_TEXTURE_BUFFER, catBones.size() * sizeof(glm::mat4), catBones.data(), GL_DYNAMIC_DRAW);
        glGenTextures(1, &catBoneTexture);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, catBoneTexture);
        glTexBuffer(GL_TEXTURE_BUFFER, GL_RGBA32F, catBoneBuffer);
        glActiveTexture(GL_TEXTURE0);
        glBindBuffer(GL_TEXTURE_BUFFER, 0);
        // The imported plane may not have its origin at its centre. Re-centre it
        // from its actual bounds, then extend it beyond the playable 58x58 area.
        // This prevents the camera from looking past an edge into a black void.
        glm::vec3 groundLocalCenter(0.0f);
        if (ground.hasBounds)
        {
            groundLocalCenter.x = (ground.boundsMin.x + ground.boundsMax.x) * 0.5f;
            groundLocalCenter.y = ground.boundsMin.y;
            groundLocalCenter.z = (ground.boundsMin.z + ground.boundsMax.z) * 0.5f;
        }
        constexpr float groundScale = 0.75f; // approximately 300x300 if source is 400x400
        groundTransform =
            glm::scale(glm::mat4(1.0f), glm::vec3(groundScale)) *
            glm::translate(glm::mat4(1.0f), -groundLocalCenter);
        buildingTransform= glm::mat4(1.0f); //set identity matrix
        buildingTransform= glm::translate(buildingTransform, glm::vec3(0.0f,9.42f,20.0f));
        buildingTransform=glm::rotate(buildingTransform, glm::radians(180.0f), glm::vec3(0.0f,1.0f,0.0f));
        buildingTransform=glm::scale(buildingTransform, glm::vec3(10.0f));

        doorwayTransform= glm::mat4(1.0f);
        doorwayTransform= glm::translate(doorwayTransform, glm::vec3(0.06f,0.5f,15.58f));
        doorwayTransform= glm::scale(doorwayTransform, glm::vec3(3.0f, 2.9f,1.0f));

        doorSwitchTransform= glm::mat4(1.0f);
        doorSwitchTransform= glm::translate(doorSwitchTransform, doorSwitchPosition);
        doorSwitchTransform= glm::rotate(doorSwitchTransform, glm::radians(-90.0f), glm::vec3(1.0f,0.0f,0.0f));
        doorSwitchTransform= glm::scale(doorSwitchTransform, glm::vec3(0.8f));
    }

    //street lamps POSITION CALCULATION
    glm::vec3 streetLampPos(int i) const{
        return glm::vec3(-25.5f + streetLampSpacing*i, 0.0f, 1.0f);
    }

    //to walk UP the stairs far2 Z height
    float groundHeight(float z) const {
        if(z<= stairsStartZ) return 0.0f; //taht
        if(z>= stairsEndZ) return porchHeight; //fo2
        const float t= (z-stairsStartZ)/(stairsEndZ-stairsStartZ); //fl nos
        return t*porchHeight;
    }

    // true if batman standing at p would be inside a wall
    //HENA 3SHAN MAYKHBATSH FE HAGA THIS IS THE AREA HE CANNOT WALK THRU
    bool IsBlocked(const glm::vec3& p) const {
        // meow
        if (glm::length(glm::vec2(p.x - catPosition.x, p.z - catPosition.z)) < catRadius)
            return true;
        
        if(glm::length(glm::vec2(p.x - treePosition.x, p.z - treePosition.z))< treeRadius + playerRadius) 
            return true;   
        
        if (glm::length(glm::vec2(p.x - trashPosition.x, p.z - trashPosition.z)) < trashRadius + playerRadius)
            return true;
        
        // boxes and lamps areA
        if (glm::length(glm::vec2(p.x - boxesPosition.x, p.z - boxesPosition.z)) < boxesRadius + playerRadius)
            return true;
        for (int i = 0; i < 2; i++){
            const glm::vec3 old = oldLampPos(i);
            if (glm::length(glm::vec2(p.x - old.x, p.z - old.z)) < oldLampRadius + playerRadius)
                return true;
        }


        for(int i=0; i<6; i++){
            const glm::vec3 lamp= streetLampPos(i);
            if(glm::length(glm::vec2(p.x-lamp.x, p.z-lamp.z))< streetLampRadius+playerRadius)
                return true;
        }
        const float ax = std::fabs(p.x);   // distance from the middle of the building
        //speed sign
        const glm::vec3 sign = streetLampPos(3) + glm::vec3(0.0f, 0.0f, -0.8f);
        if(glm::length(glm::vec2(p.x-sign.x, p.z-sign.z))< 0.2f+playerRadius)
            return true;
        // front fence can only walk thru gate and when its open
        if(std::fabs(p.z-(glm::vec3(0.0f, 0.0f, 2.6f)).z)<playerRadius && ax<17.0f+playerRadius){
            if(!(IsGateOpen() && ax<=0.45f))
                return true;
        }
        // side fences
        if(std::fabs(ax-17.0f)<playerRadius && p.z>(glm::vec3(0.0f, 0.0f, 2.6f)).z-playerRadius && p.z<34.0f)
            return true;
        if(IsDoorOpen() && ax<=doorHalfWidth && p.z>wallZ)
            return p.z > insideZ+0.5f;
        // stairs and porch lane
        if(ax<=porchHalfWidth && p.z>porchFrontZ-playerRadius)
            return p.z > wallZ;
        // stone sides of the stairs
        if(ax<porchOuterHalfWidth+playerRadius && p.z>porchFrontZ-playerRadius)
            return true;
        // building walls
        if(ax<buildingHalfWidth+playerRadius && p.z>buildingFrontZ-playerRadius)
            return true;
        return false;
    }

    //for batman movement down and on stairs and thru door
    glm::vec3 ClampMove(const glm::vec3& oldPos, glm::vec3 prop) const{
        prop.x=std::clamp(prop.x, minX, maxX);
        prop.z=std::clamp(prop.z, minZ, maxZ);
        if(IsBlocked(prop)){
            // hit a wall: keep only the part of the step that is free (slide along the wall)
            const glm::vec3 onlyX(prop.x, oldPos.y, oldPos.z);
            const glm::vec3 onlyZ(oldPos.x, oldPos.y, prop.z);
            if(!IsBlocked(onlyX)) prop=onlyX;
            else if(!IsBlocked(onlyZ)) prop=onlyZ;
            else prop=oldPos;
        }
        // stairs/porch height only in the lane, everywhere else the ground
        prop.y= (std::fabs(prop.x)<=porchHalfWidth) ? groundHeight(prop.z) : 0.0f;
        return prop;
    }

        bool isNearSwitch(const glm::vec3& playerPos, float playerYaw)const{
        const glm::vec2 toSwitch(doorSwitchPosition.x-playerPos.x, doorSwitchPosition.z-playerPos.z);
        const float distance = glm::length(toSwitch);
        if(playerPos.z<=stairsEndZ || playerPos.z>wallZ || distance>doorSwitchReach) return false;
        // batman has to look at the switch
        const glm::vec2 forward(std::sin(playerYaw), std::cos(playerYaw));
        return glm::dot(forward, toSwitch/distance) >= std::cos(glm::radians(doorSwitchViewAngle));
    }

    void PressSwitch()
    {
        if (switchShotPlaying)
            return;                // wait until the shot is over
        switchOn = !switchOn;
        switchShotPlaying = true;
        switchShotTimer = 0.0f;
    }

    bool IsSwitchShotPlaying() const
    {
        return switchShotPlaying;
    }

    // slide to the switch, turn to the door while it opens, slide back to batman
    void SwitchCamera(glm::vec3& cameraPosition, glm::vec3& cameraTarget) const
    {
        const glm::vec3 switchCameraPosition = doorSwitchPosition + glm::vec3(0.3f, 0.1f, -1.0f);
        const glm::vec3 switchCameraTarget = doorSwitchPosition;
        const glm::vec3 doorCameraPosition(0.06f, 2.0f, 10.8f);
        const glm::vec3 doorCameraTarget(0.06f, 1.8f, 15.4f);

        // 0 = looking at the switch 1 = looking at the door
        const float toDoor = std::clamp((switchShotTimer - 0.7f) / 0.5f, 0.0f, 1.0f);
        const glm::vec3 shotPosition = glm::mix(switchCameraPosition, doorCameraPosition, toDoor);
        const glm::vec3 shotTarget = glm::mix(switchCameraTarget, doorCameraTarget, toDoor);

        // 0 = normal camera 1 = shot camera 
        const float blend = std::clamp(std::min(switchShotTimer, switchShotTime - switchShotTimer) / 0.5f, 0.0f, 1.0f);
        cameraPosition = glm::mix(cameraPosition, shotPosition, blend);
        cameraTarget = glm::mix(cameraTarget, shotTarget, blend);
    }

    bool IsDoorOpen() const
    {
        return doorAngle <= -80.0f;      // open enough to walk through
    }

    bool IsInside(const glm::vec3& playerPosition) const
    {
        return IsDoorOpen() && std::fabs(playerPosition.x) <= doorHalfWidth && playerPosition.z >= insideZ;
    }

    bool IsGateOpen() const
    {
        return gateAngle >= 80.0f;       // open enough to walk through
    }

    bool IsNearGate(const glm::vec3& playerPos, float playerYaw) const
    {
        glm::vec3 toGate = gatePosition - playerPos;
        toGate.y = 0.0f;
        const float distance = glm::length(toGate);
        if (distance > gateReach)
            return false;
        const glm::vec3 forward(std::sin(playerYaw), 0.0f, std::cos(playerYaw));   // where batman faces
        return glm::dot(forward, toGate) >= distance * std::cos(glm::radians(gateViewAngle));
    }

    void PressGate(const glm::vec3& playerPos)
    {
        if (gateShotPlaying || gateOpen)
            return;               // already opening or open
        gateOpen = true;
        gateShotPlaying = true;
        gateShotTimer = 0.0f;
        gateShotSide = (playerPos.z < gatePosition.z) ? -1.0f : 1.0f;
    }

    bool IsGateShotPlaying() const //mat2ate3hash
    {
        return gateShotPlaying;
    }

    // camera slides to the gate watch it open slide back
    void GateCamera(glm::vec3& cameraPosition, glm::vec3& cameraTarget) const
    {
        const glm::vec3 shotPosition = gatePosition + glm::vec3(0.0f, 1.6f, gateShotSide * 2.8f);
        const glm::vec3 shotTarget = gatePosition + glm::vec3(0.0f, 1.5f, 0.0f);

        // 0 is normal camera 1 is gate camera
        const float blend = std::clamp(std::min(gateShotTimer, gateShotTime - gateShotTimer) / 0.5f, 0.0f, 1.0f);
        cameraPosition = glm::mix(cameraPosition, shotPosition, blend);
        cameraTarget = glm::mix(cameraTarget, shotTarget, blend);
    }

    void Update(float dt, const glm::vec3& playerPos){
        // gate opens with e and closes by itself when batman walks away
        if (gateShotPlaying)
        {
            gateShotTimer += dt;
            if (gateShotTimer >= gateShotTime)
                gateShotPlaying = false;       // back to normal 
        }
        else if ((gatePosition.z - playerPos.z) * gateShotSide > 1.4f || glm::length(glm::vec2(playerPos.x - gatePosition.x, playerPos.z - gatePosition.z)) > 3.5f)
            gateOpen = false;
        const float gateTarget = gateOpen ? 90.0f : 0.0f;
        const float gateStep = 60.0f * dt;     
        gateAngle += std::clamp(gateTarget - gateAngle, -gateStep, gateStep);

        const float leverTarget = switchOn? 0.0f:-90.0f;
        const float doorTarget= switchOn? -90.0f:0.0f;
        const float leverStep= 360.0f*dt;
        const float doorStep= 60.0f*dt;
        leverAngle+=std::clamp(leverTarget-leverAngle, -leverStep, leverStep);
        
        // switch shot timer
        if (switchShotPlaying)
        {
            switchShotTimer += dt;
            if (switchShotTimer >= switchShotTime)
                switchShotPlaying = false;     // back to normal
        }
        // the door only starts moving once the camera is looking at it
        if (!switchShotPlaying || switchShotTimer >= doorDelay)
            doorAngle+=std::clamp(doorTarget-doorAngle, -doorStep, doorStep);
        //cat part
        if (catPlaying)
        {
            catTimer += dt;
            catAnimator.Update(dt);
            if (catTimer >= catClip.GetDurationSeconds())
            {
                catPlaying = false;
                catAnimator.Reset();   //stand still again
            }
        }
        if (trashPlaying)
        {
            trashTimer += dt;
            if (trashTimer >= trashTime)
                trashPlaying = false;          // back to normal
        }
        const bool lidOpen = trashPlaying && trashTimer > 0.4f && trashTimer < 1.9f;
        const float lidTarget = lidOpen ? 100.0f : 0.0f;
        const float lidStep = 140.0f * dt;
        trashLidAngle += std::clamp(lidTarget - trashLidAngle, -lidStep, lidStep);
    }
    

    // place a door part: turn it around its hinge, then shrink + face batman
    glm::mat4 DoorPartTransform(const glm::vec3& hinge, float angle) const
    {
        const glm::vec3 doorCenter(0.06f, 0.5f, 15.4f);
        glm::mat4 t = glm::mat4(1.0f);
        t = glm::translate(t, hinge);                                              // 4. back to the hinge
        t = glm::rotate(t, glm::radians(angle), glm::vec3(0.0f, 1.0f, 0.0f));      // 3. swing
        t = glm::translate(t, doorCenter - hinge);                                 // 2. put door so hinge is at origin
        t = glm::rotate(t, glm::radians(180.0f), glm::vec3(0.0f, 1.0f, 0.0f));     // 1b. face batman
        t = glm::scale(t, glm::vec3(0.008f));                                      // 1a. cm -> 3 m wide
        return t;
    }

    // draw every model of this scene
void Draw(Shader& shader, bool horrorOn = false, float horrorTime = 0.0f)    {
        shader.setBool("useSkinning", false);   // no bending
        shader.setFloat("uvScale", 50.0f);     // preserve the original ground-texture tile size
        shader.setMat4("model", groundTransform);
        ground.Draw(shader);

        shader.setFloat("uvScale", 1.0f);       // back to normal for the next model
        shader.setMat4("model", buildingTransform);
        building.Draw(shader);

        shader.setMat4("model", doorwayTransform);
        doorway.Draw(shader);

        const glm::vec3 doorCenter(0.06f, 0.5f, 15.4f);
        const glm::vec3 leftHinge = doorCenter + glm::vec3(1.33f, 0.0f, 0.0f);   // batman's left (+x)
        const glm::vec3 rightHinge = doorCenter - glm::vec3(1.33f, 0.0f, 0.0f);  // batman's right (-x)

        shader.setMat4("model", DoorPartTransform(doorCenter, 0.0f));            // frame never moves
        doorFrame.Draw(shader);
        shader.setMat4("model", DoorPartTransform(leftHinge, doorAngle));        // left half swings one way
        doorLeft.Draw(shader);
        shader.setMat4("model", DoorPartTransform(rightHinge, -doorAngle));      // right half the other way
        doorRight.Draw(shader);

        shader.setMat4("model", doorSwitchTransform);
        doorSwitch.meshes[0].Draw(shader);
        glm::mat4 leverTransform = glm::translate(doorSwitchTransform, glm::vec3(0.0688f, -0.0019f, 0.0f));
        leverTransform = glm::rotate(leverTransform, glm::radians(leverAngle), glm::vec3(1.0f, 0.0f, 0.0f));
        shader.setMat4("model", leverTransform);
        doorSwitch.meshes[1].Draw(shader);

        //STREET LAMPS STREET LIGHTS
        for (int i = 0; i <6; i++)
        {
            glm::mat4 lampTransform = glm::mat4(1.0f);
            lampTransform = glm::translate(lampTransform, streetLampPos(i));
            lampTransform = glm::rotate(lampTransform, glm::radians(streetLampFacing), glm::vec3(0.0f, 1.0f, 0.0f));
             // lamps slowly sway on their own har3ebko frfr
            if (horrorOn)
            {
                float sway = std::sin(horrorTime * 1.4f + float(i)) * 2.0f;
                lampTransform = glm::rotate(
                    lampTransform,
                    glm::radians(sway),
                    glm::vec3(0.0f, 0.0f, 1.0f)
                );
            }
            shader.setMat4("model", lampTransform);
            streetLamp.Draw(shader);
            for (Mesh& mesh : streetLampGlow.meshes)
                mesh.emissiveStrength = 1.6f;
            streetLampGlow.Draw(shader);
        }

        //FENCE AND GATE tazbetet el rasm
        shader.setBool("cutOut", true); //to see thru it
        glm::mat4 gateTransform = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, 2.6f)); //mid gate fence around
        shader.setMat4("model", gateTransform);
        fence.Draw(shader);
        gateFrame.Draw(shader);
        const glm::vec3 gateHinge(0.66f, 0.0f, 0.0f);
        glm::mat4 leafTransform = glm::translate(gateTransform, gateHinge);
        leafTransform = glm::rotate(leafTransform, glm::radians(gateAngle), glm::vec3(0.0f, 1.0f, 0.0f));
        leafTransform = glm::translate(leafTransform, -gateHinge);
        shader.setMat4("model", leafTransform);
        gateLeaf.Draw(shader);
        shader.setBool("cutOut", false);

        //SPEED SIGN
        shader.setMat4("model", glm::translate(glm::mat4(1.0f), streetLampPos(3) + glm::vec3(0.0f, 0.0f, -0.8f)));
        speedSign.Draw(shader);

        //CAT
        const auto& catBones = catAnimator.GetFinalBoneMatrices();
        glBindBuffer(GL_TEXTURE_BUFFER, catBoneBuffer);
        glBufferSubData(GL_TEXTURE_BUFFER, 0, catBones.size() * sizeof(glm::mat4), catBones.data());
        glBindBuffer(GL_TEXTURE_BUFFER, 0);
        glActiveTexture(GL_TEXTURE2);
        glBindTexture(GL_TEXTURE_BUFFER, catBoneTexture);
        glActiveTexture(GL_TEXTURE0);

        glm::mat4 catTransform = glm::mat4(1.0f);
        catTransform = glm::translate(catTransform, catPosition);
        catTransform = glm::rotate(catTransform, glm::radians(catFacing), glm::vec3(0.0f, 1.0f, 0.0f));
        catTransform = glm::scale(catTransform, glm::vec3(catScale));
        shader.setBool("useSkinning", true);
        shader.setMat4("model", catTransform);
        cat.Draw(shader);
        shader.setBool("useSkinning", false);

        //TRASH AND TREE
        shader.setMat4("model", glm::translate(glm::mat4(1.0f), treePosition));
        tree.Draw(shader);
        shader.setMat4("model", glm::translate(glm::mat4(1.0f), trashPosition));
        trashBody.Draw(shader);
        const glm::vec3 lidHinge(0.0f, 1.1f, 0.36f);      // back edge of the lid
        glm::mat4 lidTransform = glm::translate(glm::mat4(1.0f), trashPosition + lidHinge);
        lidTransform = glm::rotate(lidTransform, glm::radians(trashLidAngle), glm::vec3(1.0f, 0.0f, 0.0f));
        lidTransform = glm::translate(lidTransform, -lidHinge);
        shader.setMat4("model", lidTransform);
        trashLid.Draw(shader);

        //BOXES AND LAMP
        shader.setMat4("model", glm::translate(glm::mat4(1.0f), boxesPosition));
        boxes.Draw(shader);
        for (int i = 0; i < 2; i++)
        {
            shader.setMat4("model", glm::translate(glm::mat4(1.0f), oldLampPos(i)));
            oldLamp.Draw(shader);
            for (Mesh& mesh : oldLampGlow.meshes)
                mesh.emissiveStrength = 1.6f;
            oldLampGlow.Draw(shader);
        }
    }

    //HAGAT TRASHCAN INTERACTION
    //TRASH CAN STUFF
    bool IsNearTrash(const glm::vec3& playerPos, float playerYaw) const
    {
        glm::vec3 toTrash = trashPosition - playerPos;
        toTrash.y = 0.0f;
        const float distance = glm::length(toTrash);
        if (distance > trashReach)
            return false;
        const glm::vec3 forward(std::sin(playerYaw), 0.0f, std::cos(playerYaw));   // where batman faces
        return glm::dot(forward, toTrash / distance) >= std::cos(glm::radians(trashViewAngle));
    }

    void PressTrash()
    {
        if (trashPlaying)
            return;               // already opening
        trashPlaying = true;
        trashTimer = 0.0f;
    }

    bool IsTrashPlaying() const
    {
        return trashPlaying;
    }

    // camera slides to the trash can watches the lid then slides back
    void TrashCamera(glm::vec3& cameraPosition, glm::vec3& cameraTarget) const
    {
        const glm::vec3 trashCameraPosition = trashPosition + glm::vec3(0.9f, 1.9f, -2.0f);
        const glm::vec3 trashCameraTarget = trashPosition + glm::vec3(0.0f, 1.0f, 0.0f);

        // 0 = normal camera 1 = trash can camera
        const float blend = std::clamp(std::min(trashTimer, trashTime - trashTimer) / 0.5f, 0.0f, 1.0f);
        cameraPosition = glm::mix(cameraPosition, trashCameraPosition, blend);
        cameraTarget = glm::mix(cameraTarget, trashCameraTarget, blend);
    }


    //CAT STUFF
    bool IsNearCat(const glm::vec3& playerPos, float playerYaw) const
    {
        glm::vec3 toCat = catPosition - playerPos;
        toCat.y = 0.0f;
        const float distance = glm::length(toCat);
        if (distance > catReach)
            return false;
        const glm::vec3 forward(std::sin(playerYaw), 0.0f, std::cos(playerYaw));   // where batman faces
        return glm::dot(forward, toCat / distance) >= std::cos(glm::radians(catViewAngle));
    }

    void PressCat()
    {
        if (catPlaying)
            return;               // already looking around
        catPlaying = true;
        catTimer = 0.0f;
        catAnimator.Reset();      // restart animation
    }

    bool IsCatPlaying() const
    {
        return catPlaying;
    }

    // camera slides to the cat's face, stays while she looks around, then slides back
    void CatCamera(glm::vec3& cameraPosition, glm::vec3& cameraTarget) const
    {
        const glm::vec3 front(std::sin(glm::radians(catFacing)), 0.0f, std::cos(glm::radians(catFacing)));
        const glm::vec3 catCameraPosition = catPosition + front * 0.9f + glm::vec3(0.0f, 0.35f, 0.0f);
        const glm::vec3 catCameraTarget = catPosition + glm::vec3(0.0f, 0.22f, 0.0f);

        // 0 = normal camera, 1 = cat camera 
        const float timeLeft = static_cast<float>(catClip.GetDurationSeconds()) - catTimer;
        const float blend = std::clamp(std::min(catTimer, timeLeft) / 0.5f, 0.0f, 1.0f);
        cameraPosition = glm::mix(cameraPosition, catCameraPosition, blend);
        cameraTarget = glm::mix(cameraTarget, catCameraTarget, blend);
    }
};

#endif