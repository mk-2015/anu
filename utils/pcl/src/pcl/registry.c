#include <errno.h>
#include <pcl/list.h>
#include <pcl/pcl.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

extern char **environ;

List_t *plist = NULL;
pthread_mutex_t pcl_registry_mutex = PTHREAD_MUTEX_INITIALIZER;

static void lock_registry(void) {
  pthread_mutex_lock(&pcl_registry_mutex);
}

static void unlock_registry(void) {
  pthread_mutex_unlock(&pcl_registry_mutex);
}

static Node_t *find_node_by_process_locked(const process_t *process) {
  if (!plist || !process) {
    return NULL;
  }

  for (Node_t *cur = plist->head; cur != NULL; cur = cur->next) {
    if ((process_t *)cur->data == process) {
      return cur;
    }
  }

  return NULL;
}

static Node_t *find_node_by_pid_locked(pid_t pid) {
  if (!plist || pid <= 0) {
    return NULL;
  }

  for (Node_t *cur = plist->head; cur != NULL; cur = cur->next) {
    process_t *p = (process_t *)cur->data;
    if (p && p->pid == pid) {
      return cur;
    }
  }

  return NULL;
}

static Node_t *find_node_by_name_locked(const char *name) {
  if (!plist || !name) {
    return NULL;
  }

  for (Node_t *cur = plist->head; cur != NULL; cur = cur->next) {
    process_t *p = (process_t *)cur->data;
    if (p && p->name && strcmp(p->name, name) == 0) {
      return cur;
    }
  }

  return NULL;
}

static void unlink_and_free_node_locked(Node_t *node, bool free_process_struct) {
  if (!plist || !node) {
    return;
  }

  if (node->prev) {
    node->prev->next = node->next;
  } else {
    plist->head = node->next;
  }

  if (node->next) {
    node->next->prev = node->prev;
  } else {
    plist->tail = node->prev;
  }

  if (plist->size > 0) {
    plist->size -= 1;
  }

  process_t *proc = (process_t *)node->data;
  free(node);

  if (free_process_struct) {
    free(proc);
  }
}

static uint64_t read_total_ram_kb(void) {
  FILE *fp = fopen("/proc/meminfo", "r");
  if (!fp) {
    return 0;
  }

  char line[256];
  uint64_t mem_total_kb = 0;
  while (fgets(line, sizeof(line), fp)) {
    if (sscanf(line, "MemTotal: %llu kB", (unsigned long long *)&mem_total_kb) == 1) {
      break;
    }
  }

  fclose(fp);
  return mem_total_kb;
}

static void populate_linux_usage(pid_t pid, usage_t *usage) {
  if (pid <= 0 || !usage) {
    return;
  }

  char path[128];
  snprintf(path, sizeof(path), "/proc/%d/status", (int)pid);
  FILE *fp = fopen(path, "r");
  if (!fp) {
    return;
  }

  uint64_t rss_kb = 0;
  char line[256];
  while (fgets(line, sizeof(line), fp)) {
    if (strncmp(line, "VmRSS:", 6) == 0) {
      unsigned long val_kb = 0;
      if (sscanf(line + 6, "%lu", &val_kb) == 1) {
        rss_kb = (uint64_t)val_kb;
      }
      break;
    }
  }
  fclose(fp);

  usage->ramgb = rss_kb / (1024ULL * 1024ULL);

  uint64_t total_ram_kb = read_total_ram_kb();
  if (total_ram_kb > 0 && rss_kb > 0) {
    double pct = ((double)rss_kb / (double)total_ram_kb) * 100.0;
    if (pct > 100.0) {
      pct = 100.0;
    }
    usage->rampercent = (uint8_t)pct;
  }

  snprintf(path, sizeof(path), "/proc/%d/stat", (int)pid);
  fp = fopen(path, "r");
  if (fp) {
    unsigned long utime = 0;
    unsigned long stime = 0;
    /* Fields 14 (utime) and 15 (stime) in /proc/<pid>/stat after ") " */
    char buf[1024];
    if (fgets(buf, sizeof(buf), fp)) {
      char *rparen = strrchr(buf, ')');
      if (rparen) {
        unsigned long tmp;
        int matched = sscanf(rparen + 2,
            "%*c %*d %*d %*d %*d %*d %*u %*lu %*lu %*lu %*lu %lu %lu",
            &utime, &stime);
        (void)tmp;
        if (matched == 2) {
          long clk_tck = sysconf(_SC_CLK_TCK);
          if (clk_tck > 0) {
            uint64_t total_ticks = (uint64_t)utime + (uint64_t)stime;
            uint64_t cpu_pct = (total_ticks * 100ULL) / (uint64_t)clk_tck;
            usage->cpu = (cpu_pct > 100ULL) ? 100U : (uint8_t)cpu_pct;
          }
        }
      }
    }
    fclose(fp);
  }

  snprintf(path, sizeof(path), "/proc/%d/io", (int)pid);
  fp = fopen(path, "r");
  if (fp) {
    unsigned long long rchar = 0;
    unsigned long long wchar_t_bytes = 0;
    while (fgets(line, sizeof(line), fp)) {
      if (strncmp(line, "rchar:", 6) == 0) {
        sscanf(line + 6, "%llu", &rchar);
      } else if (strncmp(line, "wchar:", 6) == 0) {
        sscanf(line + 6, "%llu", &wchar_t_bytes);
      }
    }
    fclose(fp);
    usage->stdin = (uint32_t)(rchar & 0xFFFFFFFFULL);
    usage->stdout = (uint32_t)(wchar_t_bytes & 0xFFFFFFFFULL);
  }
}

void _init_registry(void) {
  lock_registry();

  if (!plist) {
    plist = new_list();
    if (!plist) {
#ifdef __DEBUG__
      fprintf(stderr, "Failed to create process list!\n");
#endif
      unlock_registry();
#ifdef HARM
      _exit(1);
#endif
      return;
    }
  }

  unlock_registry();
}

process_t *create_process(char *name, char *path, char **proc_environ,
    char **args, int type, bool inherit_environ, bool new_console) {
  if (!name || !path || !args) {
    return NULL;
  }

  process_t *process = calloc(1, sizeof(*process));
  if (!process) {
    return NULL;
  }

  process->name = name;
  process->path = path;
  process->environ = proc_environ;
  process->args = args;
  process->type = type;
  process->inherit_environ = inherit_environ;
  process->ncons = new_console;
  process->pid = 0;
  process->ptycons = NULL;
  process->returnval = 0;

  return process;
}

pid_t new_process(process_t *process) {
  if (!process || !process->path || !process->args) {
    return -1;
  }

  _init_registry();

  pid_t pid = fork();
  if (pid < 0) {
    return -1;
  }

  if (pid == 0) {
    if (process->ncons) {
      setsid();
    }

    char **envp = process->environ;
    if (!envp && process->inherit_environ) {
      envp = environ;
    }

    if (envp) {
      execve(process->path, process->args, envp);
    } else {
      execv(process->path, process->args);
    }

    _exit(127);
  }

  lock_registry();

  if (!plist) {
    plist = new_list();
  }

  process->pid = pid;
  process->returnval = 0;

  if (!find_node_by_process_locked(process)) {
    if (!plist || append_list(plist, process) != 0) {
      unlock_registry();
      return pid;
    }
  }

  unlock_registry();
  return pid;
}

static uint16_t wait_for_reap_locked(process_t *process) {
  if (!process) {
    return 0;
  }

  pid_t target_pid = process->pid;
  if (target_pid <= 0) {
    return process->returnval;
  }

  unlock_registry();

  int status = 0;
  pid_t w;
  do {
    w = waitpid(target_pid, &status, 0);
  } while (w == -1 && errno == EINTR);

  lock_registry();

  Node_t *node = find_node_by_process_locked(process);
  if (node && process->pid == target_pid) {
    if (w > 0) {
      if (WIFEXITED(status)) {
        process->returnval = (uint16_t)WEXITSTATUS(status);
      } else if (WIFSIGNALED(status)) {
        process->returnval = (uint16_t)(128 + WTERMSIG(status));
      }
    }
    process->pid = 0;
  }

  return process->returnval;
}

uint16_t kill_process(process_t *process) {
  if (!process) {
    return 0;
  }

  lock_registry();

  Node_t *node = find_node_by_process_locked(process);
  if (!node || process->pid <= 0) {
    uint16_t rv = process ? process->returnval : 0;
    unlock_registry();
    return rv;
  }

  pid_t target_pid = process->pid;
  if (kill(target_pid, SIGTERM) != 0) {
    unlock_registry();
    return process->returnval;
  }

  return wait_for_reap_locked(process);
}

uint16_t kill_process_by_name(char *name) {
  if (!name) {
    return 0;
  }

  lock_registry();
  Node_t *node = find_node_by_name_locked(name);
  if (!node) {
    unlock_registry();
    return 0;
  }

  process_t *process = (process_t *)node->data;
  unlock_registry();

  return kill_process(process);
}

uint16_t kill_process_by_pid(pid_t pid) {
  if (pid <= 0) {
    return 0;
  }

  lock_registry();
  Node_t *node = find_node_by_pid_locked(pid);
  if (!node) {
    unlock_registry();
    return 0;
  }

  process_t *process = (process_t *)node->data;
  unlock_registry();

  return kill_process(process);
}

uint32_t get_process_restart_count(process_t *process) {
  (void)process;
  return 0;
}

uint64_t num_of_processes(void) {
  lock_registry();
  uint64_t count = plist ? (uint64_t)list_length(plist) : 0;
  unlock_registry();
  return count;
}

void forget_process(process_t *process) {
  if (!process) {
    return;
  }

  lock_registry();
  Node_t *node = find_node_by_process_locked(process);
  if (node) {
    unlink_and_free_node_locked(node, false);
  }
  unlock_registry();
}

process_t *get_process(char *name) {
  if (!name) {
    return NULL;
  }

  lock_registry();
  Node_t *node = find_node_by_name_locked(name);
  process_t *found = node ? (process_t *)node->data : NULL;
  unlock_registry();

  return found;
}

process_t *get_process_by_pid(pid_t pid) {
  if (pid <= 0) {
    return NULL;
  }

  lock_registry();
  Node_t *node = find_node_by_pid_locked(pid);
  process_t *found = node ? (process_t *)node->data : NULL;
  unlock_registry();

  return found;
}

usage_t *get_process_usage(process_t *process) {
  if (!process) {
    return NULL;
  }

  lock_registry();
  Node_t *node = find_node_by_process_locked(process);
  if (!node) {
    unlock_registry();
    return NULL;
  }

  pid_t pid = process->pid;
  unlock_registry();

  usage_t *usage = calloc(1, sizeof(*usage));
  if (!usage) {
    return NULL;
  }

  if (pid > 0) {
    populate_linux_usage(pid, usage);
  }

  return usage;
}