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
    const Color DEFAULT_BACKGROUND_COLOR = Color(0.2f, 0.2f, 0.2f, 1.0f);

    const float MIN_FOV = DirectX::XMConvertToRadians(1.0f);
    const float MAX_FOV = DirectX::XMConvertToRadians(179.0f);
    const float MIN_NEAR_PLANE = 0.01f;
    const float MIN_PLANE_GAP = 0.01f;

    const float WHEEL_ZOOM_SPEED = 1.0f;
    const float DRAG_ZOOM_SPEED = 0.01f;
    const float MIN_DISTANCE = 0.1f;
    const float MAX_PITCH = DirectX::XM_PIDIV2 - 0.01f;
    const float MIN_LENGTH = 1e-6f;
}

bool ModuleCamera::init()
{
    setPosition(Vector3(0.0f, 10.0f, 10.0f));
    lookAt(0.0f, 0.0f, 0.0f);

    verticalFOV = DEFAULT_VERTICAL_FOV;
    nearPlane = DEFAULT_NEAR_PLANE;
    farPlane = DEFAULT_FAR_PLANE;
    moveSpeed = DEFAULT_MOVE_SPEED;
    rotationSpeed = DEFAULT_ROTATION_SPEED;
    backgroundColor = DEFAULT_BACKGROUND_COLOR;

    const Mouse::State mouse = Mouse::Get().GetState();
    previousMouseX = mouse.x;
    previousMouseY = mouse.y;
    previousWheel = mouse.scrollWheelValue;

    updateMatrices();

    return true;
}

void ModuleCamera::update()
{
    const Mouse::State mouse = Mouse::Get().GetState();
    const Keyboard::State keys = Keyboard::Get().GetState();

    const float deltaX = float(mouse.x - previousMouseX);
    const float deltaY = float(mouse.y - previousMouseY);
    const int wheelDelta = mouse.scrollWheelValue - previousWheel;

    previousMouseX = mouse.x;
    previousMouseY = mouse.y;
    previousWheel = mouse.scrollWheelValue;

    const bool imGuiMouse = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureMouse;
    const bool imGuiKeyboard = ImGui::GetCurrentContext() && ImGui::GetIO().WantCaptureKeyboard;
    const bool alt = keys.LeftAlt || keys.RightAlt;

    const float deltaTime = float(app->getElapsedMilis()) * 0.001f;

    if (!imGuiMouse)
    {
        if (mouse.rightButton && alt)
        {
            const float zoomAmount = (deltaX - deltaY) * distance * DRAG_ZOOM_SPEED;
            zoom(zoomAmount);
        }
        else if (mouse.rightButton)
        {
            freeLook(deltaX, deltaY);

            if (!imGuiKeyboard)
            {
                move(keys, deltaTime);
            }
        }
        else if (mouse.leftButton && alt)
        {
            orbit(deltaX, deltaY);
        }
        else if (mouse.middleButton)
        {
            pan(deltaX, deltaY);
        }

        if (wheelDelta != 0)
        {
            const float zoomAmount = float(wheelDelta) / float(WHEEL_DELTA) * WHEEL_ZOOM_SPEED;
            zoom(zoomAmount);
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

void ModuleCamera::setPosition(const Vector3& newPosition)
{
    position = newPosition;
}

void ModuleCamera::setOrientation(const Vector3& newFront, const Vector3& newUp)
{
    const Vector3 newRight = newFront.Cross(newUp);
    if (newRight.LengthSquared() < MIN_LENGTH)
    {
        return;
    }

    front = newFront;
    front.Normalize();
    right = newRight;
    right.Normalize();
    up = right.Cross(front);
}

void ModuleCamera::lookAt(float x, float y, float z)
{
    const Vector3 direction = Vector3(x, y, z) - position;
    const float length = direction.Length();
    if (length < MIN_LENGTH)
    {
        return;
    }

    setOrientation(direction, Vector3::Up);
    distance = length;
}

void ModuleCamera::setVerticalFOV(float fov)
{
    verticalFOV = std::clamp(fov, MIN_FOV, MAX_FOV);
}

void ModuleCamera::setHorizontalFOV(float fov)
{
    const float horizontal = std::clamp(fov, MIN_FOV, MAX_FOV);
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

void ModuleCamera::setBackgroundColor(const Color& color)
{
    backgroundColor = color;
}

float ModuleCamera::getHorizontalFOV() const
{
    return 2.0f * std::atan(std::tan(verticalFOV * 0.5f) * getAspectRatio());
}

void ModuleCamera::freeLook(float deltaX, float deltaY)
{
    const float currentPitch = std::asin(std::clamp(front.y, -1.0f, 1.0f));
    const float newPitch = std::clamp(currentPitch - deltaY * rotationSpeed, -MAX_PITCH, MAX_PITCH);

    rotate(Quaternion::CreateFromAxisAngle(right, newPitch - currentPitch));
    rotate(Quaternion::CreateFromAxisAngle(Vector3::Up, -deltaX * rotationSpeed));
}

void ModuleCamera::rotate(const Quaternion& rotationDelta)
{
    Vector3 oldFront;
    front.Normalize(oldFront);
    front = Vector3::Transform(oldFront, rotationDelta);

    Vector3 oldUp;
    up.Normalize(oldUp);
    up = Vector3::Transform(oldUp, rotationDelta);

    right = front.Cross(up);
    right.Normalize();
    up = right.Cross(front);
}

void ModuleCamera::move(const Keyboard::State& keys, float deltaTime)
{
    Vector3 direction = Vector3::Zero;

    if (keys.W)
    {
        direction += front;
    }
    if (keys.S)
    {
        direction -= front;
    }
    if (keys.D)
    {
        direction += right;
    }
    if (keys.A)
    {
        direction -= right;
    }
    if (keys.E)
    {
        direction += Vector3::Up;
    }
    if (keys.Q)
    {
        direction -= Vector3::Up;
    }

    float speed = moveSpeed;
    if (keys.LeftShift || keys.RightShift)
    {
        speed *= 2.0f;
    }

    position += direction * speed * deltaTime;
}

void ModuleCamera::pan(float deltaX, float deltaY)
{
    unsigned width, height;
    d3d12->getWindowSize(width, height);

    const float unitsPerPixel = 2.0f * distance * std::tan(verticalFOV * 0.5f) / float(height);

    position += (up * deltaY - right * deltaX) * unitsPerPixel;
}

void ModuleCamera::orbit(float deltaX, float deltaY)
{
    const Vector3 target = position + front * distance;

    freeLook(deltaX, deltaY);

    position = target - front * distance;
}

void ModuleCamera::zoom(float amount)
{
    const Vector3 target = position + front * distance;

    distance = std::max(distance - amount, MIN_DISTANCE);

    position = target - front * distance;
}

void ModuleCamera::focus()
{
    distance = focusRadius / std::sin(verticalFOV * 0.5f);
    position = focusCenter - front * distance;
}

void ModuleCamera::updateMatrices()
{
    view = Matrix::CreateWorld(position, front, up).Invert();
    proj = Matrix::CreatePerspectiveFieldOfView(verticalFOV, getAspectRatio(), nearPlane, farPlane);
}

float ModuleCamera::getAspectRatio() const
{
    unsigned width, height;
    d3d12->getWindowSize(width, height);
    return float(width) / float(height);
}