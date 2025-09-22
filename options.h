#pragma once
#include <cstdint> 
#include "RobloxItem.h"

namespace Options
{
	namespace Offsets
	{
		inline uintptr_t ModuleBase;
		inline uintptr_t VisualEngine;
		inline RobloxItem Camera;
		inline RobloxItem DataModel;
		inline RobloxItem Workspace;
		inline RobloxItem Players;
		inline RobloxItem LocalPlayer;


	}
	namespace Misc
	{
		inline bool Bypass;
		inline bool SpeedEnabled;
		inline float Walkspeed = 16.f;
		inline float JumpPower = 50.f;
		inline float FOV = 70.f;
	}
	namespace ESP {
		inline bool EspTrace;
		inline bool EspName;
		inline bool EspHead;
		inline float ESP3DColor[3];
		inline float Color[3];
		inline float BoxColor[3];
		inline float CornerColor[3];
		inline float BoxFillColor[4] = { 1.0f, 1.0f, 1.0f, 0.2f };
		inline float SkeletonColor[3];
		inline float DistanceColor[3];
		inline float TracerColor[3];
		inline float TracerThickness = 1.0f;
		inline bool RemoveBorders = false;
		inline float HeadCircleColor[3];
		inline float HeadCircleMaxScale = 2.5f;
	}
	namespace Aimbot
	{
		inline int AimbotKey = VK_RBUTTON;
		inline int AimingType;

		inline int ToggleType;

		inline bool Aimbot=true;
		inline bool TeamCheck;
		inline float FOV;
		inline float Smoothness;
		inline bool ShowFOV = true;
		inline float Range = 200.f;
		inline float CheckDelay = 1.f;
		inline bool Toggled;
	}
}