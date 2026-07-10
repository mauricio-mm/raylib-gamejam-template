#include "camera_controller.h"

#include "raymath.h"

CameraController CreateCameraController(Camera3D camera)
{
    CameraController controller = {};
    controller.distance = Vector3Distance(camera.position, camera.target);
    controller.minDistance = 5.5f;
    controller.maxDistance = 20.0f;
    controller.zoomSpeed = 0.9f;
    controller.panSpeed = 4.2f;

    return controller;
}

void UpdateCameraController(CameraController *controller, Camera3D *camera)
{
    const float mouseWheel = GetMouseWheelMove();

    if (mouseWheel != 0.0f)
    {
        controller->distance = Clamp(
            controller->distance - mouseWheel * controller->zoomSpeed,
            controller->minDistance,
            controller->maxDistance);

        const Vector3 cameraDirection = Vector3Normalize(Vector3Subtract(camera->position, camera->target));
        camera->position = Vector3Add(camera->target, Vector3Scale(cameraDirection, controller->distance));
    }

    Vector3 cameraForward = Vector3Subtract(camera->target, camera->position);
    cameraForward.y = 0.0f;
    cameraForward = Vector3Normalize(cameraForward);

    Vector3 cameraRight = Vector3CrossProduct(cameraForward, camera->up);
    cameraRight.y = 0.0f;
    cameraRight = Vector3Normalize(cameraRight);

    Vector3 panDelta = { 0.0f, 0.0f, 0.0f };
    const float panStep = controller->panSpeed * GetFrameTime();

    if (IsKeyDown(KEY_W))
    {
        panDelta = Vector3Add(panDelta, Vector3Scale(cameraForward, panStep));
    }

    if (IsKeyDown(KEY_S))
    {
        panDelta = Vector3Subtract(panDelta, Vector3Scale(cameraForward, panStep));
    }

    if (IsKeyDown(KEY_D))
    {
        panDelta = Vector3Add(panDelta, Vector3Scale(cameraRight, panStep));
    }

    if (IsKeyDown(KEY_A))
    {
        panDelta = Vector3Subtract(panDelta, Vector3Scale(cameraRight, panStep));
    }

    camera->position = Vector3Add(camera->position, panDelta);
    camera->target = Vector3Add(camera->target, panDelta);
}
