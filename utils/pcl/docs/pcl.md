# ProcessCL

- ProcessCL is PCL's implementation of `ProcessCL`, providing process creation, management, termination, registry access, and resource usage tracking.

## Header file

- `pcl/pcl.h`

## Structures & Enums

- Structures and Enums defined in this header file.

```c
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
    char             *ptycons; // Path to PTY Console

    int              type;
    pid_t            pid;
    uint16_t         returnval;
    bool             inherit_environ;
    bool             ncons; // New console?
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
```

### `process_type_t`

- Defines the available process management policies.

| Value | Description |
|---|---|
| `PROC_ONESHOT` | Runs the process once. |
| `PROC_RESTART` | Indicates that the process should be restarted when it terminates. |
| `PROC_CRITICAL` | Marks the process as critical. |

### `process_t`

- Represents a managed process and stores its configuration, execution information, and state.

| Member | Type | Description |
|---|---|---|
| `args` | `char **` | NULL-terminated array of process arguments. |
| `environ` | `char **` | Environment variables supplied to the process. |
| `path` | `char *` | Path to the executable. |
| `name` | `char *` | Process name. |
| `ptycons` | `char *` | Path to the PTY console. |
| `type` | `int` | Process management policy. |
| `pid` | `pid_t` | Process ID. |
| `returnval` | `uint16_t` | Process return value or exit status. |
| `inherit_environ` | `bool` | Whether to inherit the parent's environment. |
| `ncons` | `bool` | Whether to create a new console. |

### `usage_t`

- Represents resource usage information associated with a process.

| Member | Type | Description |
|---|---|---|
| `ramgb` | `uint64_t` | RAM usage in gigabytes. |
| `stdout` | `uint32_t` | Standard output usage information. |
| `stderr` | `uint32_t` | Standard error usage information. |
| `stdin` | `uint32_t` | Standard input usage information. |
| `cpu` | `uint8_t` | CPU usage percentage. |
| `rampercent` | `uint8_t` | RAM usage percentage. |
| `disk` | `uint8_t` | Disk usage information. |
| `network` | `uint8_t` | Network usage information. |

## Global Variables

### `List_t *plist;`

- What: Global process registry containing registered process entries.
- Type: Pointer to a `List_t`.
- Usage: Provides access to the PCL process registry.

### `pthread_mutex_t pcl_registry_mutex;`

- What: Mutex protecting access to the process registry.
- Usage: Synchronize concurrent registry operations.

## API Functions

### `void pcl_init(void);`

- Returns: Nothing.
- What: Initializes PCL.
- Usage: Entry point for initializing the process management subsystem.

### `void _init_registry(void);`

- Returns: Nothing.
- What: Initializes the internal process registry.
- Usage: Prepares the registry used to track managed processes.

### `process_t *create_process(char *name, char *path, char **environ, char **args, int type, bool inherit_environ, bool new_console);`

- Returns: A pointer to the newly created `process_t`.
- What: Creates and configures a process entry.
- Parameters:
  - `name`: Name assigned to the process.
  - `path`: Executable path.
  - `environ`: Environment variables.
  - `args`: Process arguments.
  - `type`: Process management policy.
  - `inherit_environ`: Whether to inherit the parent environment.
  - `new_console`: Whether to create a new console.
- Error: NULL on failure.

### `pid_t new_process(process_t *process);`

- Returns: The PID of the newly created process.
- What: Starts a process using an existing `process_t` configuration.
- Parameters:
  - `process`: Process configuration.
- Error: Consult the implementation for the failure return value.

### `uint16_t kill_process(process_t *process);`

- Returns: A status code.
- What: Terminates a process using its process structure.
- Parameters:
  - `process`: Process to terminate.
- Error: Consult the implementation for the status codes.

### `uint16_t kill_process_by_name(char *name);`

- Returns: A status code.
- What: Terminates a process identified by its name.
- Parameters:
  - `name`: Name of the process to terminate.
- Error: Consult the implementation for the status codes.

### `uint16_t kill_process_by_pid(pid_t pid);`

- Returns: A status code.
- What: Terminates a process identified by its PID.
- Parameters:
  - `pid`: Process ID of the target process.
- Error: Consult the implementation for the status codes.

### `uint32_t get_process_restart_count(process_t *process);`

- Returns: The number of times the process has been restarted.
- What: Retrieves the restart count of a process.
- Parameters:
  - `process`: Target process.
- Error: Consult the implementation for the failure return value.

### `uint64_t num_of_processes(void);`

- Returns: The number of processes in the registry.
- What: Retrieves the current number of registered processes.
- Error: No error.

### `void forget_process(process_t *process);`

- Returns: Nothing.
- What: Removes a process from PCL's registry without explicitly terminating it.
- Parameters:
  - `process`: Process entry to forget.
- Error: Consult the implementation for handling invalid entries.

### `process_t *get_process(char *name);`

- Returns: A pointer to the matching `process_t`.
- What: Retrieves a process by its name.
- Parameters:
  - `name`: Process name.
- Error: NULL if the process cannot be found.

### `process_t *get_process_by_pid(pid_t pid);`

- Returns: A pointer to the matching `process_t`.
- What: Retrieves a process by its PID.
- Parameters:
  - `pid`: Process ID.
- Error: NULL if the process cannot be found.

### `usage_t *get_process_usage(process_t *process);`

- Returns: A pointer to the process's `usage_t` structure.
- What: Retrieves resource usage information for a process.
- Parameters:
  - `process`: Target process.
- Error: Consult the implementation for the failure return value.

## Dependencies

- `pthread.h` — Thread synchronization.
- `stdbool.h` — Boolean types.
- `stdint.h` — Fixed-width integer types.
- `sys/types.h` — System data types, including `pid_t`.
- `unistd.h` — POSIX system interfaces.
- `pcl/list.h` — PCL's linked-list implementation.

## Notes

- PCL uses `List_t` to maintain its process registry.
- `pcl_registry_mutex` is provided for synchronizing concurrent registry access.
- Process creation and process registration are separate API operations.
- The exact return codes, memory ownership rules, restart behavior, and resource measurement units should be documented alongside their implementations once finalized.