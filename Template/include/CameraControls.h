#ifndef CAMERA_CONTROLS_H
#define CAMERA_CONTROLS_H

#include <GLFW/glfw3.h>

// Available camera views
enum CameraView
{
    TOP_VIEW,
    FRONT_VIEW,
    SIDE_VIEW,
    FIRST_PERSON_VIEW,
    THIRD_PERSON_VIEW
};

class CameraControls
{
private:
    // The currently selected view
    CameraView currentView = THIRD_PERSON_VIEW;

    // Used to detect a new key press instead of holding the key
    bool topKeyWasDown = false;
    bool frontKeyWasDown = false;
    bool sideKeyWasDown = false;
    bool perspectiveKeyWasDown = false;

    void TogglePerspective();

public:
    void Draw();
    void ProcessInput(GLFWwindow* window);

    CameraView GetCurrentView() const;
};

#endif