#pragma once
#include "options.h"
#include "RobloxItem.h"
#include "offsets.h"
#include "memory.h"
#include "rbx.h"
#include <thread>

namespace load
{
    void UpdateOffsets(uintptr_t viuslengine, uintptr_t ModuleBase, RobloxItem dm, RobloxItem workspce, RobloxItem players, RobloxItem localplayer) {
		Options::Offsets::ModuleBase = ModuleBase;
		Options::Offsets::Workspace = workspce;
		Options::Offsets::Players = players;
		Options::Offsets::LocalPlayer = localplayer;
		Options::Offsets::VisualEngine = viuslengine;
		Options::Offsets::DataModel = dm;
	}
	void LoadOffsets() {
        
		offsets::autoupdate();
        while (true) {
            if (memory::attach()) {
				break;
            }
        }
		uintptr_t baseAddress = memory::getModuleBase();
		RobloxItem dm = rbx::getDataModel();
        auto visualEngine = memory::read<uintptr_t>(baseAddress + offsets::VisualEnginePointer);

        while (dm.address == 0 || dm.FindFirstChild("Workspace").address == 0 || dm.FindFirstChild("Players").address == 0) {
            Sleep(50);
            dm = rbx::getDataModel();
            
        }

        RobloxItem Workspace = dm.FindFirstChild("Workspace");
        RobloxItem Players = dm.FindFirstChild("Players");
        RobloxItem LocalPlayer = RobloxItem(memory::read<uintptr_t>(Players.address + offsets::LocalPlayer));

		UpdateOffsets(visualEngine, baseAddress, dm, Workspace, Players, LocalPlayer);

        while (true) {
            RobloxItem newDM = RobloxItem(rbx::getDataModel());
            if (newDM.address != dm.address) {

                uintptr_t newBase = memory::getModuleBase();
                uintptr_t newvisualEngine = memory::read<uintptr_t>(newBase + offsets::VisualEnginePointer);
                RobloxItem newWorkspace = newDM.FindFirstChild("Workspace");
                RobloxItem newPlayers = newDM.FindFirstChild("Players");
                RobloxItem newLocalPlayer = RobloxItem(memory::read<uintptr_t>(newPlayers.address + offsets::LocalPlayer));

                while (RobloxItem(rbx::getDataModel()).Name() != "Ugc") {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                }
                while (newPlayers.address == 0 || newWorkspace.address == 0 || newLocalPlayer.address == 0) {
                    std::this_thread::sleep_for(std::chrono::seconds(1));
                    newBase = memory::getModuleBase();
                    newDM= RobloxItem(rbx::getDataModel());
                    newvisualEngine = memory::read<uintptr_t>(newBase + offsets::VisualEnginePointer);
                    newPlayers = newDM.FindFirstChild("Players");
                    newWorkspace = newDM.FindFirstChild("Workspace");
                    newLocalPlayer = RobloxItem(memory::read<uintptr_t>(newPlayers.address + offsets::LocalPlayer));

                    UpdateOffsets(newvisualEngine, newBase, newDM, newWorkspace, newPlayers, newLocalPlayer);

                }

            }




            std::this_thread::sleep_for(std::chrono::seconds(1));
        }

	}

}