#pragma once
#include <cmath>
#include <Windows.h>
#include "structures.h"
#include "memory.h"
#include "offsets.h"
#include "options.h"


inline void MouseSendInput(const Vectors::Vector2& targetPos, const POINT& currentPos, float sensitivity)
{
    if (currentPos.x == targetPos.x && currentPos.y == targetPos.y)
        return;

    static float accumulatedX = 0.0f;
    static float accumulatedY = 0.0f;

    float dx = static_cast<float>(targetPos.x - currentPos.x);
    float dy = static_cast<float>(targetPos.y - currentPos.y);



    auto smoothness = std::clamp<float>(0.8, 0, 0.8);


    float smooth = std::clamp(smoothness, 0.0f, 0.99f);
    float t = 1.0f - smooth;

    float sensitivityScale = 1.0f / (sensitivity + 0.2f);
    float speedScale = 1.01f;

    float moveX = dx * t * sensitivityScale * speedScale;
    float moveY = dy * t * sensitivityScale * speedScale;

    accumulatedX += moveX;
    accumulatedY += moveY;

    int intMoveX = static_cast<int>(accumulatedX);
    int intMoveY = static_cast<int>(accumulatedY);


    if (std::abs(dx) < 1.0f && std::abs(dy) < 1.0f)
    {
        accumulatedX = 0.0f;
        accumulatedY = 0.0f;
        return;
    }

    accumulatedX -= intMoveX;
    accumulatedY -= intMoveY;



    if (intMoveX != 0 || intMoveY != 0)
    {
        INPUT input = {};
        input.type = INPUT_MOUSE;
        input.mi.dx = intMoveX;
        input.mi.dy = intMoveY;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;

        SendInput(1, &input, sizeof(INPUT));
    }
}

inline Vectors::Vector2 WorldToScreen(Vectors::Vector3 world)
{
    
    Matrixes::Matrix4 viewmatrix = memory::read<Matrixes::Matrix4>(Options::Offsets::VisualEngine + offsets::viewmatrix);

    Vectors::Vector4 quaternion;

    quaternion.x = (world.x * viewmatrix.data[0]) + (world.y * viewmatrix.data[1]) + (world.z * viewmatrix.data[2]) + viewmatrix.data[3];
    quaternion.y = (world.x * viewmatrix.data[4]) + (world.y * viewmatrix.data[5]) + (world.z * viewmatrix.data[6]) + viewmatrix.data[7];
    quaternion.z = (world.x * viewmatrix.data[8]) + (world.y * viewmatrix.data[9]) + (world.z * viewmatrix.data[10]) + viewmatrix.data[11];
    quaternion.w = (world.x * viewmatrix.data[12]) + (world.y * viewmatrix.data[13]) + (world.z * viewmatrix.data[14]) + viewmatrix.data[15];

    if (quaternion.w < 0.1f)
        return{ -1, -1 };

    float inv_w = 1.0f / quaternion.w;
    Vectors::Vector3 ndc;
    ndc.x = quaternion.x * inv_w;
    ndc.y = quaternion.y * inv_w;
    ndc.z = quaternion.z * inv_w;

    HWND hwnd = FindWindowA(NULL, "Roblox");

    RECT clientRect;
    GetClientRect(hwnd, &clientRect);
    int width = clientRect.right;
    int height = clientRect.bottom;

    POINT point = { 0, 0 };
    ClientToScreen(hwnd, &point);

    Vectors::Vector2 Dimensions = { (float)width, (float)height };

    return
    {
        ((Dimensions.x / 2.0f) * ndc.x + (Dimensions.x / 2.0f)) + point.x,
        (-(Dimensions.y / 2.0f) * ndc.y + (Dimensions.y / 2.0f)) + point.y
    };
}