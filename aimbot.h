#pragma once

#include <fstream>
POINT g_targetPos = { 0, 0 };
float distance(const Vectors::Vector3& a, const Vectors::Vector3& b) {
    float dx = b.x - a.x;
    float dy = b.y - a.y;
    float dz = b.z - a.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

POINT getclosestplayer(POINT mousep, Vectors::Vector3 playerpos) {
    float closestDistance = Options::Aimbot::Range;
    float x = 0;
    float y = 0;
    RobloxItem charf;
    for (auto& child : Options::Offsets::Players.GetChildren()) {

        if (child.address == Options::Offsets::LocalPlayer.address) continue;
        RobloxItem character = RobloxItem(memory::read<uintptr_t>(child.address + offsets::ModelInstance));


        if (character.address == 0) continue;

        RobloxItem hum = character.FindFirstChild("Humanoid");


        if (hum.address == 0) continue;
        RobloxItem Hum2 = character.FindFirstChild("Humanoid");
        std::cout << Hum2.address << "\n";
        float health2 = memory::read<float>(Hum2.address + offsets::Health);
        if (health2 <= 0) continue;

        RobloxItem hmpr = character.FindFirstChild("Head");


        Vectors::Vector3 headpos = hmpr.Position();

        auto targetPos = WorldToScreen(hmpr.Position());

        float dist2D = std::sqrt(std::pow(targetPos.x - mousep.x, 2) + std::pow(targetPos.y - mousep.y, 2));

        if (dist2D <= closestDistance && distance(playerpos, headpos) <= 1000) {
            closestDistance = dist2D;
            x = targetPos.x;
            charf = character;
            y = targetPos.y;
        }

		RobloxItem Hum = charf.FindFirstChild("Humanoid");
        float health = memory::read<float>(Hum.address + offsets::Health);
		std::cout << "Health : " << health << std::endl;
        

    }

    return POINT{ (LONG)x, (LONG)y };
}
void MoveMouseTo(POINT target) {
    POINT start;
    GetCursorPos(&start);

    int steps = 2;  // càng nhiều càng mượt
    for (int i = 1; i <= steps; i++) {
        float t = i / static_cast<float>(steps);
        // linear or easing
        POINT pos;
        pos.x = start.x + static_cast<LONG>((target.x - start.x) * t);
        pos.y = start.y + static_cast<LONG>((target.y - start.y) * t);

        INPUT input = { 0 };
        input.type = INPUT_MOUSE;
        input.mi.dx = pos.x - start.x;
        input.mi.dy = pos.y - start.y;
        input.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &input, sizeof(INPUT));

        start = pos; // update start cho bước tiếp
        Sleep(1);    // sleep nhỏ để mượt
    }
}

POINT Lerp(POINT start, POINT end, double t)
{
    POINT result;
    result.x = static_cast<LONG>(start.x + (end.x - start.x) * t);
    result.y = static_cast<LONG>(start.y + (end.y - start.y) * t);
    return result;
}
inline int clamp(int value, int minVal, int maxVal) {
    if (value < minVal) return minVal;
    if (value > maxVal) return maxVal;
    return value;
}
namespace aimbot {
    void HackSpeed() {
        while (true) {
            if (!Options::Misc::SpeedEnabled) {
                Sleep(100);
                continue;
            }
			RobloxItem chara = RobloxItem(memory::read<uintptr_t>(Options::Offsets::LocalPlayer.address + offsets::ModelInstance));
			RobloxItem hum = chara.FindFirstChild("Humanoid");
			memory::write<float>(hum.address+offsets::WalkSpeed, Options::Misc::Walkspeed);
            memory::write<float>(hum.address + offsets::WalkSpeedCheck, Options::Misc::Walkspeed);
            Sleep(50);
        }
	}
    void StartAim() {
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        POINT p;
        POINT screenCenter = { screenW / 2, screenH / 2 };
        while (true)

        {
            if (!Options::Aimbot::Aimbot) {
                Sleep(100);
                continue;
			}
			

            // VK_LBUTTON = 0x01 (chuột trái)
            if (GetAsyncKeyState(VK_RBUTTON) & 0x8000)
            {

                RobloxItem charalocal = RobloxItem(memory::read<uintptr_t>(Options::Offsets::LocalPlayer.address + offsets::ModelInstance));
                RobloxItem hmplocal = charalocal.FindFirstChild("Head");

                GetCursorPos(&p);

                 g_targetPos = getclosestplayer(p, hmplocal.Position());
                 POINT targetPos = g_targetPos;
                if (targetPos.x == 0 && targetPos.y == 0) continue;
                auto sensitivity = 1.0f;



                int dx = static_cast<int>(targetPos.x) - p.x;
                int dy = static_cast<int>(targetPos.y) - p.y;

                POINT start = { 0, 0 };               // start = (0,0)
                POINT end = { dx, dy };     // end = (targetX, targetY)
                POINT newPosition = { 0, 0 };         // newPosition = (0,0)


                double aspectRatioCorrection = 1920.0 / 1080.0;

                newPosition = Lerp(start, end, 0.5f); // t = 0.5 để di chuyển nửa đường


                newPosition.y = newPosition.y / aspectRatioCorrection;
                float distance2D = sqrt(dx * dx + dy * dy);

                // Smooth scale: xa -> nhanh, gần -> chậm
                float smooth = 1.0f;


                int moveX = static_cast<int>(dx * smooth * sensitivity);
                int moveY = static_cast<int>(dy * smooth * sensitivity);

                MoveMouseTo(targetPos);


                SetCursorPos(targetPos.x, targetPos.y);
                //mouse_event(MOUSEEVENTF_MOVE, newPosition.x, newPosition.y, 0, 0);
                

            }

            Sleep(1); // giảm CPU usage
        }
    }
}