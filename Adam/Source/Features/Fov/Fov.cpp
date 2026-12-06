#include "Fov.h"
#include "../../Memory/Memory.h"

namespace fovChanger {

    void fovChanger() {

        if (!fovChanger::Config.enabled)               
            return;

        if (!Globals::Modules::clientBase)            
            return;

        if (!Globals::LocalPlayerPawn::localPlayer)   
            return;

        if (Globals::LocalPlayerPawn::lifeState != 0) 
            return;

        if (!Globals::CameraServices::cameraServices) 
            return;

        if (Globals::LocalPlayerPawn::isScoped == 1)
            return;

        const uintptr_t fovAddr = Globals::CameraServices::cameraServices + Globals::LocalPlayerPawn::FOV;

        int currentFov = memory::read<int>(fovAddr);
        if (currentFov != fovChanger::Config.desiredFov)
            memory::write<int>(fovAddr, fovChanger::Config.desiredFov);
    }
}