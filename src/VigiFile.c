/* VigiFile.c */
#include "../include/VigiFile.h"
#include <dirent.h>
#include <fcntl.h>
#include <stdatomic.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
volatile sig_atomic_t exit_f = 0;

static bool should_watch(const char *path, CLI *cli);
static bool path_matches(const char *path, char list[MAX_LEN][MAX_WORD_LEN]);

void _zero(i8 *p, int k) {
  int z = 0;
  for (; k >= 0; k--, p++)
    *p = z;
}

void freeall(void *x, ...) {
  va_list args;
  va_start(args, x);
  void *z = x;
  while (z) {
    dealloc(z);
    z = va_arg(args, void *);
  }
  va_end(args);
  return;
}

int deinit(int *wfd, WatchList *watches, CLI *cli, FILE *log_file) {
  if (*wfd >= 0)
    close(*wfd);

  if (log_file)
    close_log_file(log_file);

  if (cli)
    free(cli);

  return 1;
}

int init(int *wfd, WatchList *watches, CLI *cli) {
  struct sigaction sa = {0};

  sa.sa_handler = sigint_handler;
  sigemptyset(&sa.sa_mask);
  sa.sa_flags = SA_RESTART;

  if (sigaction(SIGINT, &sa, NULL) == -1) {
    perror("sigaction");
    return -1;
  }

  *wfd = inotify_init1(IN_NONBLOCK);

  if (*wfd < 0) {
    perror("inotify_init1");
    return -1;
  }

  watches->count = 0;

  recurse_add(wfd, watches, cli);

  return 1;
}

//  ./VigiFile -I=x -E=y jhibcuhb hgbisdvhiu
CLI *arg_parse(int argc, char **argv) {
  CLI *ret = (CLI *)alloc(sizeof(CLI));
  if (!ret)
    return 0;

  zero(ret->includes, MAX_LEN * MAX_WORD_LEN);
  zero(ret->excludes, MAX_LEN * MAX_WORD_LEN);
  strncpy(ret->log_path, "vigifile.log", MAX_PATH_LEN);

  int m = 0, n = 0;
  for (int i = 1; i < argc; i++) {
    char *p = 0, *q = 0, *r = 0;
    int flag = 0;
    if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
      printf("%s\n", DBG_STR);
      exit(0);
    }

    p = strstr(argv[i], "-I=");
    if (p && p - argv[i] == 0) {
      flag = 1;
    }
    q = strstr(argv[i], "-E=");
    if (q && q - argv[i] == 0) {
      flag = 2;
    }
    r = strstr(argv[i], "-L=");
    if (r && r - argv[i] == 0) {
      flag = 3;
    }

    if (flag) {
      if (flag == 1) {
        p += 3;
        strncpy(ret->includes[m++], p, MAX_WORD_LEN);
      } else if (flag == 2) {
        q += 3;
        strncpy(ret->excludes[n++], q, MAX_WORD_LEN);
      } else {
        r += 3;
        strncpy(ret->log_path, r, MAX_PATH_LEN);
      }
    }
  }

  return ret;
}

int find(char *needle, char haystack[MAX_LEN][MAX_WORD_LEN]) {
  for (int i = 0; i < MAX_LEN; i++)
    if (strcmp(needle, haystack[i]) == 0)
      return 1;
  return 0;
}

void recurse_add(int *wfd, WatchList *watches, CLI *cli) {
  Queue q;
  queue_init(&q);
  enqueue(&q, strdup("."));
  while (!queue_empty(&q)) {
    char *current = dequeue(&q);
    if (!should_watch(current, cli)) {
      free(current);
      continue;
    }

    int wd = inotify_add_watch(*wfd, current, BITMASK);

    if (wd >= 0 && watches->count < MAX_FDS) {
      watches->wd[watches->count++] = wd;
    }

    DIR *dir = opendir(current);

    if (!dir) {
      free(current);
      continue;
    }

    struct dirent *entry;

    while ((entry = readdir(dir))) {
      if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) {
        continue;
      }

      struct stat st;

      if (fstatat(dirfd(dir), entry->d_name, &st, AT_SYMLINK_NOFOLLOW) == -1) {
        continue;
      }

      if (S_ISDIR(st.st_mode)) {
        char full[MAX_PATH_LEN];

        snprintf(full, sizeof(full), "%s/%s", current, entry->d_name);

        enqueue(&q, strdup(full));
      }
    }

    closedir(dir);
    free(current);
  }

  queue_destroy(&q);
}

static bool excluded(const char *path, CLI *cli) {
  if (!cli)
    return false;

  for (int i = 0; i < MAX_LEN && cli->excludes[i][0]; i++) {
    if (strcmp(path, cli->excludes[i]) == 0)
      return true;
  }

  return false;
}

static bool included(const char *path, CLI *cli) {
  if (!cli)
    return true;

  bool have_include = false;

  for (int i = 0; i < MAX_LEN && cli->includes[i][0]; i++) {
    have_include = true;

    if (strcmp(path, cli->includes[i]) == 0)
      return true;
  }

  return !have_include;
}

static bool path_matches(const char *path, char list[MAX_LEN][MAX_WORD_LEN]) {
  for (int i = 0; i < MAX_LEN && list[i][0]; i++) {
    size_t len = strlen(list[i]);
    if (strncmp(path, list[i], len) == 0)
      return true;
  }
  return false;
}

static bool should_watch(const char *path, CLI *cli) {
  if (!cli)
    return true;
  if (path_matches(path, cli->excludes))
    return false;
  // Exclude the log file itself to prevent infinite loops
  if (cli->log_path[0] && strstr(path, cli->log_path))
    return false;
  bool have_include = cli->includes[0][0];
  if (!have_include)
    return true;
  return path_matches(path, cli->includes);
}

void sigint_handler(int signo) {
  (void)signo;
  exit_f = 1;
}

FILE *open_log_file(const char *path) {
  FILE *log_file = fopen(path, "a");
  if (!log_file) {
    perror("Failed to open log file");
    return NULL;
  }
  return log_file;
}

void close_log_file(FILE *log_file) {
  if (log_file)
    fclose(log_file);
}

void parse_event(struct inotify_event *event, FILE *log_file) {

  if (!event)
    return;

  time_t now = time(NULL);
  char timestamp[64];
  strftime(timestamp, sizeof(timestamp), "%Y-%m-%d %H:%M:%S", localtime(&now));

  fprintf(log_file, "[%s] [MASK=0x%x COOKIE=%u] ", timestamp, event->mask, event->cookie);
  printf("[%s] [MASK=0x%x COOKIE=%u] ", timestamp, event->mask, event->cookie);

  if (event->len > 0) {
    fprintf(log_file, "%s=%s ", event->mask & IN_ISDIR ? "Dir" : "File", event->name);
    printf("%s=%s ", event->mask & IN_ISDIR ? "Dir" : "File", event->name);
  }
  fprintf(log_file, "\n");
  printf("\n");

  if (event->mask & IN_ACCESS) {
    fprintf(log_file, "  IN_ACCESS: file accessed\n");
    printf("  IN_ACCESS: file accessed\n");
  }

  if (event->mask & IN_ATTRIB) {
    fprintf(log_file, "  IN_ATTRIB: metadata changed\n");
    printf("  IN_ATTRIB: metadata changed\n");
  }

  if (event->mask & IN_CLOSE_WRITE) {
    fprintf(log_file, "  IN_CLOSE_WRITE: writable file closed\n");
    printf("  IN_CLOSE_WRITE: writable file closed\n");
  }

  if (event->mask & IN_CLOSE_NOWRITE) {
    fprintf(log_file, "  IN_CLOSE_NOWRITE: non-writable file closed\n");
    printf("  IN_CLOSE_NOWRITE: non-writable file closed\n");
  }

  if (event->mask & IN_OPEN) {
    fprintf(log_file, "  IN_OPEN: file opened\n");
    printf("  IN_OPEN: file opened\n");
  }

  if (event->mask & IN_CREATE) {
    fprintf(log_file, "  IN_CREATE: file/directory created\n");
    printf("  IN_CREATE: file/directory created\n");
  }

  if (event->mask & IN_DELETE) {
    fprintf(log_file, "  IN_DELETE: file/directory deleted\n");
    printf("  IN_DELETE: file/directory deleted\n");
  }

  if (event->mask & IN_DELETE_SELF) {
    fprintf(log_file, "  IN_DELETE_SELF: watched object deleted\n");
    printf("  IN_DELETE_SELF: watched object deleted\n");
  }

  if (event->mask & IN_MODIFY) {
    fprintf(log_file, "  IN_MODIFY: file modified\n");
    printf("  IN_MODIFY: file modified\n");
  }

  if (event->mask & IN_MOVE_SELF) {
    fprintf(log_file, "  IN_MOVE_SELF: watched object moved\n");
    printf("  IN_MOVE_SELF: watched object moved\n");
  }

  if (event->mask & IN_MOVED_FROM) {
    fprintf(log_file, "  IN_MOVED_FROM: moved out (cookie=%u)\n", event->cookie);
    printf("IN_MOVED_FROM: moved out (cookie=%u)\n", event->cookie);
  }

  if (event->mask & IN_MOVED_TO) {
    fprintf(log_file, "  IN_MOVED_TO: moved in (cookie=%u)\n", event->cookie);
    printf("IN_MOVED_TO: moved in (cookie=%u)\n", event->cookie);
  }

  if (event->mask & IN_IGNORED) {
    fprintf(log_file, "  IN_IGNORED: watch removed\n");
    printf("  IN_IGNORED: watch removed\n");
  }

  if (event->mask & IN_Q_OVERFLOW) {
    fprintf(log_file, "  IN_Q_OVERFLOW: event queue overflow\n");
    printf("  IN_Q_OVERFLOW: event queue overflow\n");
  }

  if (event->mask & IN_UNMOUNT) {
    fprintf(log_file, "  IN_UNMOUNT: filesystem unmounted\n");
    printf("  IN_UNMOUNT: filesystem unmounted\n");
  }
  
  fflush(log_file);
}
