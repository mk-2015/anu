#include <errno.h>
#include <pcl/list.h>
#include <pcl/pcl.h>
#include <pthread.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

static void process_exited_child(pid_t pid, int status) {
  uint16_t code = 0;
  if (WIFEXITED(status)) {
    code = (uint16_t)WEXITSTATUS(status);
  } else if (WIFSIGNALED(status)) {
    code = (uint16_t)(128 + WTERMSIG(status));
  }

  pthread_mutex_lock(&pcl_registry_mutex);

  if (!plist) {
    pthread_mutex_unlock(&pcl_registry_mutex);
    return;
  }

  Node_t *node = NULL;
  for (Node_t *cur = plist->head; cur != NULL; cur = cur->next) {
    process_t *p = (process_t *)cur->data;
    if (p && p->pid == pid) {
      node = cur;
      break;
    }
  }

  if (!node) {
    pthread_mutex_unlock(&pcl_registry_mutex);
    return;
  }

  process_t *proc = (process_t *)node->data;
  proc->returnval = code;
  proc->pid = 0;

  if (proc->type == PROC_RESTART) {
    pthread_mutex_unlock(&pcl_registry_mutex);
    new_process(proc);
    return;
  }

  if (proc->type == PROC_CRITICAL) {
    printf("Critical process died (%s)\n", proc->name ? proc->name : "unknown");
    fflush(stdout);
    _exit(1);
  }

  if (proc->type == PROC_ONESHOT) {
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
    free(node);
  }

  pthread_mutex_unlock(&pcl_registry_mutex);
}

void _reaper_thread(void) {
  for (;;) {
    int status = 0;
    pid_t pid = waitpid(-1, &status, 0);

    if (pid > 0) {
      process_exited_child(pid, status);

      pid_t child;
      while ((child = waitpid(-1, &status, WNOHANG)) > 0) {
        process_exited_child(child, status);
      }
    } else if (pid == -1) {
      if (errno == EINTR) {
        continue;
      }
      if (errno == ECHILD) {
        sleep(1);
      }
    }
  }
}