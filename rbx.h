#pragma once
#include "memory.h"
#include "offsets.h"
#include "RobloxItem.h"

namespace rbx {
    inline uintptr_t getDataModel() {
        // đọc FakeDataModelPointer
        uintptr_t fakeDM = memory::read<uintptr_t>(
            memory::getModuleBase(L"RobloxPlayerBeta.exe") + offsets::FakeDataModelPointer
        );
        if (!fakeDM) return 0;

        // resolve ra DataModel
        return memory::read<uintptr_t>(fakeDM + offsets::FakeDataModelToDataModel);
    }

    inline RobloxItem getDMRobloxItem() {
        return RobloxItem(getDataModel());
    }

    inline RobloxItem getWorkspace() {
        return getDMRobloxItem().FindFirstChild("Workspace");
    }

    inline RobloxItem getPlayers() {
        return getDMRobloxItem().FindFirstChild("Players");
    }

    inline RobloxItem getLocalPlayer() {
        auto plrs = getPlayers();
        uintptr_t localAddr = memory::read<uintptr_t>(plrs.address + offsets::LocalPlayer);
        return RobloxItem(localAddr);
    }

    inline RobloxItem getCharacter() {
        auto localPlayer = getLocalPlayer();
        auto wrkspce = getWorkspace();
        return wrkspce.FindFirstChild(localPlayer.Name());
    }

    inline RobloxItem getHumanoid() {
        return getCharacter().FindFirstChild("Humanoid");
    }
}
