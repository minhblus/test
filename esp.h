#pragma once
#include <vector>
#include <algorithm>
#include "Render/imgui/imgui.h"
#include "Render/imgui/imgui_internal.h"
#include "Render/font/IconsFontAwesome6.h"
#include "structures.h"
#include "W2S.h"
#include "Options.h"

namespace esp {

    inline ImColor ToColor(const float col[4]) {
        return ImColor(
            std::clamp((int)(col[0] * 255.f), 0, 255),
            std::clamp((int)(col[1] * 255.f), 0, 255),
            std::clamp((int)(col[2] * 255.f), 0, 255),
            std::clamp((int)(col[3] * 255.f), 0, 255)
        );
    }

    inline bool IsValid(const RobloxItem& obj) {
        return obj.address != 0;
    }

    inline bool IsOnScreen(const Vectors::Vector2& pos) {
        return pos.x != -1 && pos.y != -1;
    }

    void esp3d(ImDrawList* drawList) {
        // SubspaceTripmine ESP
        for (auto& part : Options::Offsets::Workspace.GetChildren()) {
            if (part.Name() == "SubspaceTripmineHitbox") {
                auto hitbox = part.FindFirstChild("Hitbox");
                if (!IsValid(hitbox)) continue;

                auto pos3D = hitbox.Position();
                auto pos2D = WorldToScreen(pos3D);
                if (!IsOnScreen(pos2D)) continue;

                drawList->AddCircleFilled(ImVec2(pos2D.x, pos2D.y), 8.0f, IM_COL32(0, 255, 0, 180));
            }
        }

        // Player ESP
        for (auto& plr : Options::Offsets::Players.GetChildren()) {
            if (plr.address == 0 || plr.address == Options::Offsets::LocalPlayer.address)
                continue;

            RobloxItem player = memory::read<RobloxItem>(plr.address + offsets::ModelInstance);
            RobloxItem humanoid = player.FindFirstChildOfClass("Humanoid");
            RobloxItem rootPart = player.FindFirstChild("HumanoidRootPart");
            RobloxItem head = player.FindFirstChild("Head");

            if (!IsValid(humanoid) || !IsValid(rootPart) || !IsValid(head))
                continue;

            int rigType = memory::read<int>(humanoid.address + offsets::RigType);

            // Body parts
            RobloxItem torso, rLeg, lLeg, rArm, lArm;
            if (rigType == 0) {
                torso = player.FindFirstChild("Torso");
                rLeg = player.FindFirstChild("Right Leg");
                lLeg = player.FindFirstChild("Left Leg");
                rArm = player.FindFirstChild("Right Arm");
                lArm = player.FindFirstChild("Left Arm");
            }
            else {
                torso = player.FindFirstChild("Upper Torso");
                rLeg = player.FindFirstChild("Right Foot");
                lLeg = player.FindFirstChild("Left Foot");
                rArm = player.FindFirstChild("Right Hand");
                lArm = player.FindFirstChild("Left Hand");
            }

            if (!IsValid(torso) || !IsValid(rLeg) || !IsValid(lLeg) || !IsValid(rArm) || !IsValid(lArm))
                continue;

            // WorldToScreen for parts
            auto head2D = WorldToScreen(head.Position());
            auto torso2D = WorldToScreen(torso.Position());
            auto rLeg2D = WorldToScreen(rLeg.Position());
            auto lLeg2D = WorldToScreen(lLeg.Position());
            auto rArm2D = WorldToScreen(rArm.Position());
            auto lArm2D = WorldToScreen(lArm.Position());

            if (!IsOnScreen(head2D) || !IsOnScreen(torso2D))
                continue;

            // Draw head ESP
            if (Options::ESP::EspHead) {
                drawList->AddCircleFilled(ImVec2(head2D.x, head2D.y), 8.0f, IM_COL32(255, 0, 0, 180));
            }

            // Tracer
            if (Options::ESP::EspTrace) {
                RobloxItem localChar = memory::read<RobloxItem>(Options::Offsets::LocalPlayer.address + offsets::ModelInstance);
                RobloxItem localTorso = localChar.FindFirstChild("HumanoidRootPart");
                if (IsValid(localTorso)) {
                    auto localPos2D = WorldToScreen(localTorso.Position());
                    if (IsOnScreen(localPos2D)) {
                        float thickness = Options::ESP::TracerThickness;
                        drawList->AddLine(ImVec2(localPos2D.x, localPos2D.y), ImVec2(head2D.x, head2D.y), IM_COL32(0, 0, 0, 255), thickness + 1.5f);
                        drawList->AddLine(ImVec2(localPos2D.x, localPos2D.y), ImVec2(head2D.x, head2D.y), ToColor(Options::ESP::TracerColor), thickness);
                    }
                }
            }

            // Name ESP
            if (Options::ESP::EspName) {
                ImFont* font = ImGui::GetFont();
                RobloxItem camera = Options::Offsets::Workspace.FindFirstChildOfClass("Camera");
                if (IsValid(camera)) {
                    float camDist = (camera.Position() - head.Position()).Magnitude();
                    float scale = std::clamp(1.0f / camDist * 20.0f, 0.8f, 2.0f);

                    std::string nameStr = player.Name();
                    float fontSize = std::clamp(20.f * scale, 12.f, 20.f);
                    ImVec2 textSize = font->CalcTextSizeA(fontSize, FLT_MAX, 0.f, nameStr.c_str());

                    auto namePos3D = head.Position() + Vectors::Vector3{ 0.f, 2.2f, 0.f };
                    auto namePos2D = WorldToScreen(namePos3D);
                    if (IsOnScreen(namePos2D)) {
                        ImVec2 pos(namePos2D.x - textSize.x / 2.f, namePos2D.y);
                        drawList->AddText(font, fontSize, pos, IM_COL32(255, 255, 255, 255), nameStr.c_str());
                    }
                }
            }
        }
    }
}
