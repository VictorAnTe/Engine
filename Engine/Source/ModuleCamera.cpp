#include "Globals.h"
#include "ModuleCamera.h"
#include "ModuleD3D12.h"
#include "Application.h"

#include "Keyboard.h"
#include "Mouse.h"

#include <algorithm>
#include <cmath>

namespace
{
    const float FOV = DirectX::XM_PIDIV4;
    const float NEAR_PLANE = 0.1f;
    const float FAR_PLANE = 1000.0f;
    const float MOVE_SPEED = 5.0f;
    const float ROTATION_SPEED = 0.005f;
    const float ZOOM_SPEED = 1.0f;
    const float MIN_DISTANCE = 0.1f;
    const float MAX_PITCH = DirectX::XM_PIDIV2 - 0.01f;
}

bool ModuleCamera::init()
{
    target = Vector3::Zero;
    distance = Vector3(0.0f, 10.0f, 10.0f).Length();
    yaw = 0.0f;
    pitch = -DirectX::XM_PIDIV4;

    Mouse::State mouse = Mouse::Get().GetState();
    previousMouseX = mouse.x;
    previousMouseY = mouse.y;
    previousWheel = mouse.scrollWheelValue;

    updateMatrices();

    return true;
}

void ModuleCamera::update()
{
    Mouse::State mouse = Mouse::Get().GetState();
    Keyboard::State keys = Keyboard::Get().GetState();

    float deltaX = float(mouse.x - previousMouseX);
    float deltaY = float(mouse.y - previousMouseY);
    int wheelDelta = mouse.scrollWheelValue - previousWheel;

    previousMouseX = mouse.x;
    previousMouseY = mouse.y;
    previousWheel = mouse.scrollWheelValue;

    bool imGuiMouse = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse;
    bool imGuiKeyboard = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureKeyboard;

    float deltaTime = float(app->getElapsedMilis()) * 0.001f;

    if (!imGuiMouse)
    {
        if (mouse.rightButton)
        {
            freeLook(deltaX, deltaY);

            if (!imGuiKeyboard)
            {
                move(keys, deltaTime);
            }
        }
        else if (mouse.leftButton && (keys.LeftAlt || keys.RightAlt))
        {
            orbit(deltaX, deltaY);
        }

        if (wheelDelta != 0)
        {
            zoom(wheelDelta);
        }
    }

    if (!imGuiKeyboard && keys.F)
    {
        focus();
    }

    updateMatrices();
}

void ModuleCamera::setFocus(const Vector3& center, float radius)
{
    focusCenter = center;
    focusRadius = radius;
}

void ModuleCamera::freeLook(float deltaX, float deltaY)
{
    Vector3 position = target - Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f).Forward() * distance;

    yaw -= deltaX * ROTATION_SPEED;
    pitch = std::clamp(pitch - deltaY * ROTATION_SPEED, -MAX_PITCH, MAX_PITCH);

    target = position + Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f).Forward() * distance;
}

void ModuleCamera::move(const Keyboard::State& keys, float deltaTime)
{
    Matrix rotation = Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f);

    Vector3 direction = Vector3::Zero;

    if (keys.W)
    {
        direction += rotation.Forward();
    }
    if (keys.S)
    {
        direction -= rotation.Forward();
    }
    if (keys.D)
    {
        direction += rotation.Right();
    }
    if (keys.A)
    {
        direction -= rotation.Right();
    }

    float speed = MOVE_SPEED;
    if (keys.LeftShift || keys.RightShift)
    {
        speed *= 2.0f;
    }

    target += direction * speed * deltaTime;
}

void ModuleCamera::orbit(float deltaX, float deltaY)
{
    yaw -= deltaX * ROTATION_SPEED;
    pitch = std::clamp(pitch - deltaY * ROTATION_SPEED, -MAX_PITCH, MAX_PITCH);
}

void ModuleCamera::zoom(int wheelDelta)
{
    distance = std::max(distance - float(wheelDelta) / float(WHEEL_DELTA) * ZOOM_SPEED, MIN_DISTANCE);
}

void ModuleCamera::focus()
{
    target = focusCenter;
    distance = focusRadius / std::sin(FOV * 0.5f);
}

void ModuleCamera::updateMatrices()
{
    Vector3 position = target - Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f).Forward() * distance;
    view = Matrix::CreateLookAt(position, target, Vector3::Up);

    unsigned width, height;
    d3d12->getWindowSize(width, height);
    float aspect = float(width) / float(height);
    proj = Matrix::CreatePerspectiveFieldOfView(FOV, aspect, NEAR_PLANE, FAR_PLANE);
}