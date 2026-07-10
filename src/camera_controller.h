#ifndef CAMERA_CONTROLLER_H
#define CAMERA_CONTROLLER_H

#include "raylib.h"

struct CameraController
{
    float distance;
    float minDistance;
    float maxDistance;
    float zoomSpeed;
    float panSpeed;
};

CameraController CreateCameraController(Camera3D camera);
void UpdateCameraController(CameraController *controller, Camera3D *camera);

#endif
