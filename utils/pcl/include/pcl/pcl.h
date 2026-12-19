#pragma once

#include <pthread.h>
#include <stdbool.h>
#include <stdint.h>
#include <sys/types.h>
#include <unistd.h>
#include <pcl/list.h>

typedef enum {
    PROC_ONESHOT = 0,
    PROC_RESTART,
    PROC_CRITICAL
} process_type_t;

typedef struct {
    char             **args;
    char             **environ;
    char             *path;
    char             *name;
    char             *ptycons; // path to PTY Console

    int              type;
    pid_t            pid;
    uint16_t         returnval;
    bool             inherit_environ;
    bool             ncons; // new console?
} process_t;

typedef struct {
    uint64_t        ramgb;
    uint32_t        stdout;
    uint32_t        stderr;
    uint32_t        stdin;
    uint8_t         cpu;
    uint8_t         rampercent;
    uint8_t         disk;
    uint8_t         network;
} usage_t;

extern List_t *plist;
extern pthread_mutex_t pcl_registry_mutex;

void pcl_init(void);
void _init_registry(void);
process_t *create_process(char *name, char *path, char **environ,
    char **args, int type, bool inherit_environ, bool new_console);
pid_t new_process(process_t *process);
uint16_t kill_process(process_t *process);
uint16_t kill_process_by_name(char *name);
uint16_t kill_process_by_pid(pid_t pid);
uint32_t get_process_restart_count(process_t *process);
uint64_t num_of_processes(void);
void forget_process(process_t *process);
process_t *get_process(char *name);
process_t *get_process_by_pid(pid_t pid);
usage_t *get_process_usage(process_t *process);