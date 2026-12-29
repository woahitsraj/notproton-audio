#include <AudioToolbox/AudioToolbox.h>
#include <CoreAudio/CoreAudio.h>
#include <dispatch/dispatch.h>
#include <dlfcn.h>
#include <mach-o/dyld.h>
#include <mach-o/loader.h>
#include <mach-o/nlist.h>
#include <mach/mach.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static const AudioObjectPropertyAddress output = {
    kAudioHardwarePropertyDefaultOutputDevice, kAudioObjectPropertyScopeGlobal, 0
};
static pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
static CFMutableSetRef playback;

static void route(const void *value, void *context)
{
    AudioUnit unit = (AudioUnit)value;
    AudioDeviceID current = 0, target = *(AudioDeviceID *)context;
    UInt32 size = sizeof(current);
    if (AudioUnitGetProperty(unit, kAudioOutputUnitProperty_CurrentDevice, 0, 0, &current, &size) != noErr ||
        current == target) return;
    OSStatus status = AudioUnitSetProperty(unit, kAudioOutputUnitProperty_CurrentDevice, 0, 0, &target, sizeof(target));
    fprintf(stderr, "[NotProtonAudio] Output change %u -> %u, status %d\n", current, target, status);
}

static void followDefault(void)
{
    pthread_mutex_lock(&lock);
    AudioDeviceID target = 0;
    UInt32 size = sizeof(target);
    if (AudioObjectGetPropertyData(kAudioObjectSystemObject, &output, 0, NULL, &size, &target) == noErr && target)
        CFSetApplyFunction(playback, route, &target);
    pthread_mutex_unlock(&lock);
}

static bool isPlayback(AudioUnit unit)
{
    UInt32 enabled = 0, size = sizeof(enabled);
    if (AudioUnitGetProperty(unit, kAudioOutputUnitProperty_EnableIO, kAudioUnitScope_Input, 1,
                             &enabled, &size) != noErr || enabled) return false;
    return AudioUnitGetProperty(unit, kAudioOutputUnitProperty_EnableIO, kAudioUnitScope_Output, 0,
                                &enabled, &size) == noErr && enabled;
}

static OSStatus startPlayback(AudioUnit unit)
{
    if (!isPlayback(unit)) return AudioOutputUnitStart(unit);
    static dispatch_once_t once;
    dispatch_once(&once, ^{
        pthread_mutex_lock(&lock);
        playback = CFSetCreateMutable(NULL, 0, NULL);
        pthread_mutex_unlock(&lock);
        OSStatus status = AudioObjectAddPropertyListenerBlock(kAudioObjectSystemObject, &output,
            dispatch_get_global_queue(QOS_CLASS_USER_INITIATED, 0), ^(UInt32 count, const AudioObjectPropertyAddress *changes) {
                (void)count;
                (void)changes;
                followDefault();
            });
        fprintf(stderr, "[NotProtonAudio] Watching macOS output, status %d\n", status);
    });
    pthread_mutex_lock(&lock);
    CFSetAddValue(playback, unit);
    pthread_mutex_unlock(&lock);
    followDefault();
    OSStatus status = AudioOutputUnitStart(unit);
    if (status != noErr) {
        pthread_mutex_lock(&lock);
        CFSetRemoveValue(playback, unit);
        pthread_mutex_unlock(&lock);
    }
    return status;
}

static OSStatus disposePlayback(AudioComponentInstance unit)
{
    pthread_mutex_lock(&lock);
    if (playback) CFSetRemoveValue(playback, unit);
    pthread_mutex_unlock(&lock);
    return AudioComponentInstanceDispose(unit);
}

// NotProton's arm64 runner loads plugins with dlopen, where dyld ignores __interpose.
// So patch winecoreaudio.so's imported function pointers directly; this also works when inserted.
static void rebind(const struct mach_header *header, intptr_t slide)
{
    Dl_info info;
    if (!dladdr(header, &info) || !info.dli_fname) return;
    const char *file = strrchr(info.dli_fname, '/');
    if (!file || strcmp(file + 1, "winecoreaudio.so")) return;

    const struct segment_command_64 *linkedit = NULL;
    const struct symtab_command *symtab = NULL;
    const struct dysymtab_command *dysymtab = NULL;
    const struct load_command *first = (const void *)((const struct mach_header_64 *)header + 1), *command = first;
    for (uint32_t i = 0; i < header->ncmds; i++, command = (const void *)((const char *)command + command->cmdsize)) {
        if (command->cmd == LC_SYMTAB) symtab = (const void *)command;
        else if (command->cmd == LC_DYSYMTAB) dysymtab = (const void *)command;
        else if (command->cmd == LC_SEGMENT_64 &&
                 !strcmp(((const struct segment_command_64 *)command)->segname, SEG_LINKEDIT))
            linkedit = (const void *)command;
    }
    if (!linkedit || !symtab || !dysymtab) return;
    const char *base = (const char *)(slide + linkedit->vmaddr - linkedit->fileoff);
    const struct nlist_64 *symbols = (const void *)(base + symtab->symoff);
    const uint32_t *indirect = (const void *)(base + dysymtab->indirectsymoff);
    const char *strings = base + symtab->stroff;

    int hooked = 0;
    command = first;
    for (uint32_t i = 0; i < header->ncmds; i++, command = (const void *)((const char *)command + command->cmdsize)) {
        if (command->cmd != LC_SEGMENT_64) continue;
        const struct segment_command_64 *segment = (const void *)command;
        const struct section_64 *section = (const void *)(segment + 1);
        for (uint32_t j = 0; j < segment->nsects; j++, section++) {
            uint32_t type = section->flags & SECTION_TYPE;
            if (type != S_LAZY_SYMBOL_POINTERS && type != S_NON_LAZY_SYMBOL_POINTERS) continue;
            void **slots = (void **)(section->addr + slide);
            for (uint64_t k = 0; k < section->size / sizeof(*slots); k++) {
                uint32_t index = indirect[section->reserved1 + k];
                if (index & (INDIRECT_SYMBOL_LOCAL | INDIRECT_SYMBOL_ABS)) continue;
                const char *name = strings + symbols[index].n_un.n_strx;
                void *replacement =
                    !strcmp(name, "_AudioOutputUnitStart") ? (void *)startPlayback :
                    !strcmp(name, "_AudioComponentInstanceDispose") ? (void *)disposePlayback : NULL;
                if (!replacement) continue;
                // __DATA_CONST is read-only by the time this runs.
                vm_address_t page = (vm_address_t)&slots[k] & ~((vm_address_t)getpagesize() - 1);
                kern_return_t result = vm_protect(mach_task_self(), page, getpagesize(), false,
                                                  VM_PROT_READ | VM_PROT_WRITE | VM_PROT_COPY);
                if (result != KERN_SUCCESS) {
                    fprintf(stderr, "[NotProtonAudio] Cannot patch %s, error %d\n", name + 1, result);
                    continue;
                }
                slots[k] = replacement;
                hooked++;
            }
        }
    }
    fprintf(stderr, "[NotProtonAudio] Hooked %d calls in winecoreaudio.so\n", hooked);
}

__attribute__((constructor)) static void install(void)
{
    // Also reports images that are already loaded.
    _dyld_register_func_for_add_image(rebind);
}
