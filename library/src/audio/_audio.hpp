#pragma once

#include "AL/alc.h"

#include "pwengine/audio.hpp"

namespace PWEngine::Audio 
{
    struct AudioInstance::Impl
    {
        ALCdevice* device;
    };

    struct AudioContext::Impl
    {
        ALCcontext* context;
    };
}