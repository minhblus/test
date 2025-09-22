#pragma once
#include <Windows.h>
#include <string>
#include <vector>
#include "memory.h"
#include "offsets.h"
#include "structures.h"

class RobloxItem {
public:
    uintptr_t address;

    RobloxItem(uintptr_t addr = 0) : address(addr) {}



    std::string Name() const {
        uintptr_t nameStruct = memory::read<uintptr_t>(address + offsets::Name);
        return memory::readString(nameStruct);
    }

    std::string Class() const {
        uintptr_t classDesc = memory::read<uintptr_t>(address + offsets::ClassDescriptor);
        uintptr_t classNameStruct = memory::read<uintptr_t>(classDesc + offsets::ClassDescriptorToClassName);
        return memory::readString(classNameStruct);
    }

    RobloxItem parent() {
        return RobloxItem(memory::read<uintptr_t>(address + offsets::Parent));
    }

    std::vector<RobloxItem> GetChildren() const {
        std::vector<RobloxItem> children;
        uintptr_t start = memory::read<uintptr_t>(address + offsets::Children);
        uintptr_t end = memory::read<uintptr_t>(start + offsets::ChildrenEnd);

        for (uintptr_t ptr = memory::read<uintptr_t>(start); ptr != end; ptr += 0x10) {
            uintptr_t childAddr = memory::read<uintptr_t>(ptr);
            if (childAddr == 0) continue;
            children.emplace_back(childAddr);
        }
        return children;
    }
    inline Vectors::Vector3 Position() const
    {
        uintptr_t primitiveAddr = memory::read<uintptr_t>(address + offsets::Primitive);
        return memory::read<Vectors::Vector3>(primitiveAddr + offsets::Position);
    }

    inline float Transparency() const
    {
        return memory::read<float>(address + offsets::Transparency);
    }

    inline Vectors::Vector3 Size() const
    {
        uintptr_t primitiveAddr = memory::read<uintptr_t>(address + offsets::Primitive);
        return memory::read<Vectors::Vector3>(primitiveAddr + offsets::PartSize);
    }

    inline sCFrame CFrame() const
    {
        if (Class() == "Camera")
        {
            auto rotation = memory::read<Matrixes::Matrix3x3>(address + offsets::CameraRotation);
            auto position = memory::read<Vectors::Vector3>(address + offsets::CameraPos);

            sCFrame newCFrame
            {
                rotation.r00, rotation.r01, rotation.r02,
                rotation.r10, rotation.r11, rotation.r12,
                rotation.r20, rotation.r21, rotation.r22,
                position.x, position.y, position.z
            };
            return newCFrame;
        }
        else
        {
            uintptr_t primitiveAddr = memory::read<uintptr_t>(address + offsets::Primitive);
            auto rotation = memory::read<Matrixes::Matrix3x3>(primitiveAddr + offsets::Rotation);
            auto position = memory::read<Vectors::Vector3>(primitiveAddr + offsets::Position);

            sCFrame newCFrame
            {
                rotation.r00, rotation.r01, rotation.r02,
                rotation.r10, rotation.r11, rotation.r12,
                rotation.r20, rotation.r21, rotation.r22,
                position.x, position.y, position.z
            };
            return newCFrame;
        }
    }


    std::vector<RobloxItem> GetDescendants()  const {
        std::vector<RobloxItem> result;
        for (auto& child : GetChildren()) {
            result.push_back(child);
            auto sub = child.GetDescendants();
            result.insert(result.end(), sub.begin(), sub.end());
        }
        return result;
    }

    RobloxItem FindFirstChildOfClass(const std::string& classname) const {
        for (auto& child : GetChildren()) {
            std::string name = child.Name();
            if (name == classname || name.find(classname) != std::string::npos)
                return child;
        }
        return RobloxItem(0);
    }

    float Health() const
    {
		RobloxItem humanoid = FindFirstChildOfClass("Humanoid");
        return memory::read<float>(humanoid.address + offsets::Health);
	}


    RobloxItem FindFirstChild(const std::string& target) const {
        for (auto& child : GetChildren()) {
            std::string name = child.Name();
            if (name == target || name.find(target) != std::string::npos)
                return child;
        }
        return RobloxItem(0);
    }

};
