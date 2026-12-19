#include <stdio.h>
#include <pthread.h>
#include <pcl/pcl.h>
#include <unistd.h>

extern void _reaper_thread(void);
extern void _init_registry(void);

static void *reaper_thread_entry(void *unused)
{
    (void)unused;
    _reaper_thread();
    return NULL;
}

void pcl_init(void)
{
    pthread_t reaper;

    if (pthread_create(&reaper, NULL, reaper_thread_entry, NULL) != 0) {
        #ifdef __DEBUG__
        printf("Failed to create reaper thread\n");
        #endif
        #ifdef HARM
        _exit(1);
        #endif
        return;
    }

    pthread_detach(reaper);
    _init_registry();
}