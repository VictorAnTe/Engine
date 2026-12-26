#pragma once

#include "Module.h"
#include "Keyboard.h"

class ModuleD3D12;

class ModuleCamera : public Module
{
    // Public methods
public:
    ModuleCamera(ModuleD3D12* d3d12) : d3d12(d3d12) {}
    ~ModuleCamera() override = default;

    bool init() override;
    void update() override;

    void setFocus(const Vector3& center, float radius);

    void setPosition(const Vector3& newPosition);
    void setOrientation(const Vector3& newFront, const Vector3& newUp);
    void lookAt(float x, float y, float z);

    void setVerticalFOV(float fov);
    void setHorizontalFOV(float fov);
    void setPlaneDistances(float nearDistance, float farDistance);
    void setMoveSpeed(float speed);
    void setRotationSpeed(float speed);
    void setBackgroundColor(const Color& color);

    const Vector3& getPosition() const { return position; }
    float getVerticalFOV() const { return verticalFOV; }
    float getHorizontalFOV() const;
    float getNearPlane() const { return nearPlane; }
    float getFarPlane() const { return farPlane; }
    float getMoveSpeed() const { return moveSpeed; }
    float getRotationSpeed() const { return rotationSpeed; }
    const Color& getBackgroundColor() const { return backgroundColor; }

    const Matrix& getView() const { return view; }
    const Matrix& getProj() const { return proj; }

    // Private methods
private:
    void freeLook(float deltaX, float deltaY);
    void rotate(const Quaternion& rotationDelta);
    void move(const Keyboard::State& keys, float deltaTime);
    void pan(float deltaX, float deltaY);
    void orbit(float deltaX, float deltaY);
    void zoom(float amount);
    void focus();
    void updateMatrices();
    float getAspectRatio() const;

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    Vector3 position = Vector3::Zero;
    Vector3 front = Vector3::Forward;
    Vector3 up = Vector3::Up;
    Vector3 right = Vector3::Right;
    float distance = 0.0f;

    float verticalFOV = 0.0f;
    float nearPlane = 0.0f;
    float farPlane = 0.0f;
    float moveSpeed = 0.0f;
    float rotationSpeed = 0.0f;
    Color backgroundColor;

    Vector3 focusCenter = Vector3::Zero;
    float focusRadius = 1.0f;

    int previousMouseX = 0;
    int previousMouseY = 0;
    int previousWheel = 0;

    Matrix view;
    Matrix proj;
};