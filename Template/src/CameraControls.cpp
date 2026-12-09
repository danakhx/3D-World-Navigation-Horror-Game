#include "CameraControls.h"
#include "imgui.h"

// Switch between first-person and third-person
void CameraControls::TogglePerspective()
{
    if (currentView == THIRD_PERSON_VIEW)
        currentView = FIRST_PERSON_VIEW;
    else
        currentView = THIRD_PERSON_VIEW;
}

// Draw the four camera buttons
void CameraControls::Draw()
{
    ImGui::SetNextWindowPos(ImVec2(15, 15), ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(165, 220), ImGuiCond_Always);

    ImGui::Begin(
        "Camera",
        nullptr,
        ImGuiWindowFlags_NoResize |
        ImGuiWindowFlags_NoCollapse |
        ImGuiWindowFlags_NoScrollbar
    );

    ImGui::Text("Select View");
    ImGui::Spacing();

    // TOP button
    if (ImGui::Button("TOP", ImVec2(-1, 29)))
        currentView = TOP_VIEW;

    // FRONT button
    if (ImGui::Button("FRONT", ImVec2(-1, 29)))
        currentView = FRONT_VIEW;

    // SIDE button
    if (ImGui::Button("SIDE", ImVec2(-1, 29)))
        currentView = SIDE_VIEW;

    // PERSPECTIVE button
    if (ImGui::Button("PERSPECTIVE", ImVec2(-1, 29)))
        TogglePerspective();

    ImGui::Separator();

    switch (currentView)
    {
        case TOP_VIEW:
            ImGui::Text("Active: Top");
            break;

        case FRONT_VIEW:
            ImGui::Text("Active: Front");
            break;

        case SIDE_VIEW:
            ImGui::Text("Active: Side");
            break;

        case FIRST_PERSON_VIEW:
            ImGui::Text("Active: First Person");
            break;

        case THIRD_PERSON_VIEW:
            ImGui::Text("Active: Third Person");
            break;
    }

    ImGui::End();
}

// Read keyboard shortcuts
void CameraControls::ProcessInput(GLFWwindow* window)
{
    bool topDown = glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS;
    bool frontDown = glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS;
    bool sideDown = glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS;
    bool perspectiveDown = glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS;

    if (topDown && !topKeyWasDown)
        currentView = TOP_VIEW;

    if (frontDown && !frontKeyWasDown)
        currentView = FRONT_VIEW;

    if (sideDown && !sideKeyWasDown)
        currentView = SIDE_VIEW;

    if (perspectiveDown && !perspectiveKeyWasDown)
        TogglePerspective();

    topKeyWasDown = topDown;
    frontKeyWasDown = frontDown;
    sideKeyWasDown = sideDown;
    perspectiveKeyWasDown = perspectiveDown;
}

// Return the currently selected camera view
CameraView CameraControls::GetCurrentView() const
{
    return currentView;
}