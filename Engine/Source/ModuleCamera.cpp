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
    const float DEFAULT_VERTICAL_FOV = DirectX::XM_PIDIV4;
    const float DEFAULT_NEAR_PLANE = 0.1f;
    const float DEFAULT_FAR_PLANE = 1000.0f;
    const float DEFAULT_MOVE_SPEED = 5.0f;
    const float DEFAULT_ROTATION_SPEED = 0.005f;

    const float MIN_FOV = DirectX::XMConvertToRadians(1.0f);
    const float MAX_FOV = DirectX::XMConvertToRadians(179.0f);
    const float MIN_NEAR_PLANE = 0.01f;
    const float MIN_PLANE_GAP = 0.01f;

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

    verticalFOV = DEFAULT_VERTICAL_FOV;
    nearPlane = DEFAULT_NEAR_PLANE;
    farPlane = DEFAULT_FAR_PLANE;
    moveSpeed = DEFAULT_MOVE_SPEED;
    rotationSpeed = DEFAULT_ROTATION_SPEED;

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

void ModuleCamera::setVerticalFOV(float fov)
{
    verticalFOV = std::clamp(fov, MIN_FOV, MAX_FOV);
}

void ModuleCamera::setHorizontalFOV(float fov)
{
    float horizontal = std::clamp(fov, MIN_FOV, MAX_FOV);
    setVerticalFOV(2.0f * std::atan(std::tan(horizontal * 0.5f) / getAspectRatio()));
}

void ModuleCamera::setPlaneDistances(float nearDistance, float farDistance)
{
    nearPlane = std::max(nearDistance, MIN_NEAR_PLANE);
    farPlane = std::max(farDistance, nearPlane + MIN_PLANE_GAP);
}

void ModuleCamera::setMoveSpeed(float speed)
{
    moveSpeed = std::max(speed, 0.0f);
}

void ModuleCamera::setRotationSpeed(float speed)
{
    rotationSpeed = std::max(speed, 0.0f);
}

float ModuleCamera::getHorizontalFOV() const
{
    return 2.0f * std::atan(std::tan(verticalFOV * 0.5f) * getAspectRatio());
}

void ModuleCamera::freeLook(float deltaX, float deltaY)
{
    Vector3 position = target - Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f).Forward() * distance;

    yaw -= deltaX * rotationSpeed;
    pitch = std::clamp(pitch - deltaY * rotationSpeed, -MAX_PITCH, MAX_PITCH);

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

    float speed = moveSpeed;
    if (keys.LeftShift || keys.RightShift)
    {
        speed *= 2.0f;
    }

    target += direction * speed * deltaTime;
}

void ModuleCamera::orbit(float deltaX, float deltaY)
{
    yaw -= deltaX * rotationSpeed;
    pitch = std::clamp(pitch - deltaY * rotationSpeed, -MAX_PITCH, MAX_PITCH);
}

void ModuleCamera::zoom(int wheelDelta)
{
    distance = std::max(distance - float(wheelDelta) / float(WHEEL_DELTA) * ZOOM_SPEED, MIN_DISTANCE);
}

void ModuleCamera::focus()
{
    target = focusCenter;
    distance = focusRadius / std::sin(verticalFOV * 0.5f);
}

void ModuleCamera::updateMatrices()
{
    Vector3 position = target - Matrix::CreateFromYawPitchRoll(yaw, pitch, 0.0f).Forward() * distance;
    view = Matrix::CreateLookAt(position, target, Vector3::Up);
    proj = Matrix::CreatePerspectiveFieldOfView(verticalFOV, getAspectRatio(), nearPlane, farPlane);
}

float ModuleCamera::getAspectRatio() const
{
    unsigned width, height;
    d3d12->getWindowSize(width, height);
    return float(width) / float(height);
}