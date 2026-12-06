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

    const Matrix& getView() const { return view; }
    const Matrix& getProj() const { return proj; }

    // Private methods
private:
    void freeLook(float deltaX, float deltaY);
    void move(const Keyboard::State& keys, float deltaTime);
    void orbit(float deltaX, float deltaY);
    void zoom(int wheelDelta);
    void focus();
    void updateMatrices();

    // Private variables
private:
    ModuleD3D12* d3d12 = nullptr;

    Vector3 target = Vector3::Zero;
    float distance = 0.0f;
    float yaw = 0.0f;
    float pitch = 0.0f;

    Vector3 focusCenter = Vector3::Zero;
    float focusRadius = 1.0f;

    int previousMouseX = 0;
    int previousMouseY = 0;
    int previousWheel = 0;

    Matrix view;
    Matrix proj;
};