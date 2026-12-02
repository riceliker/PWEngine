#include "_audio.hpp"

namespace PWEngine::Audio 
{
	AudioInstance::AudioInstance(LogSystem* log) : self(std::make_unique<Impl>())
    {
        this->log = log;
        this->self->device = alcOpenDevice(nullptr);
    }

    AudioInstance::~AudioInstance()
    {
        alcCloseDevice(this->self->device);
    }

    void AudioInstance::currentContext(AudioContext* context)
    {
        alcMakeContextCurrent(context->self->context);
    }
}
