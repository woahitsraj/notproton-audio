// Stands in for Wine's driver: makes the same two calls the plugin hooks.
#include <AudioToolbox/AudioToolbox.h>
#include <stdio.h>

int play(void)
{
    AudioComponentDescription desc = { kAudioUnitType_Output, kAudioUnitSubType_HALOutput,
                                       kAudioUnitManufacturer_Apple, 0, 0 };
    AudioUnit unit;
    if (AudioComponentInstanceNew(AudioComponentFindNext(NULL, &desc), &unit) || AudioUnitInitialize(unit)) return 1;
    OSStatus status = AudioOutputUnitStart(unit);
    fprintf(stderr, "start status %d\n", (int)status);
    AudioOutputUnitStop(unit);
    return AudioComponentInstanceDispose(unit) || status;
}
