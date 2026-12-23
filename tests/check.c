// Loads the plugin, then the driver, with dlopen: the order and method of NotProton's arm64 loader.
#include <dlfcn.h>
#include <stdio.h>

int main(int argc, char **argv)
{
    if (argc != 3 || !dlopen(argv[1], RTLD_NOW)) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    void *driver = dlopen(argv[2], RTLD_NOW);
    int (*play)(void) = driver ? (int (*)(void))dlsym(driver, "play") : NULL;
    if (!play) { fprintf(stderr, "%s\n", dlerror()); return 1; }
    return play();
}
