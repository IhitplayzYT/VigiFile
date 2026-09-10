#pragma once
/* VigiFile.h */
/*Includes*/

#define _GNU_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/inotify.h>
#include <sys/stat.h>
#include <unistd.h>
#include <stdbool.h>
/*Includes*/

/* Typedefinations */
typedef unsigned char i8;
typedef unsigned short i16;
typedef unsigned int i32;
typedef unsigned long i64;
typedef signed char s8;
typedef signed short s16;
typedef signed int s32;
typedef signed long s64;
typedef float f32;
typedef double f64;
typedef char byte;
/* Typedefinations */

/* MACROS */
#define alloc(x) malloc((i64)x)
#define dealloc(x)                                                             \
  do {                                                                         \
    free(x);                                                                   \
    x = NULL;                                                                  \
  } while (0)
#define true 1
#define True 1
#define false 0
#define False 0
#define public __attribute__((visibility("default")))
#define private static
#define internal __attribute__((visibility = "hidden"))
#define packed __attribute__((packed))
#define FREE(...) freeall(__VA_ARGS__, NULL)
#define MAX_LEN 100
#define MAX_WORD_LEN 32
#define MAX_PATH_LEN 1028
#define MAX_FDS 4096

#define INITIAL_CAPACITY 128
/* MACROS */

typedef struct s_CLI {
  char excludes[MAX_LEN][MAX_WORD_LEN];
  char includes[MAX_LEN][MAX_WORD_LEN];
  char log_path[MAX_PATH_LEN];
} CLI;

typedef struct s_Queue {
  char **data;
  size_t front;
  size_t back;
  size_t capacity;
} Queue;

typedef struct {
    int wd[MAX_FDS];
    int count;
} WatchList;
typedef enum e_ECODES { ESUCC, EARGS, EINIT, EMEM, EDEINIT } ECODE;

#define DBG_STR "Usage: VigiFile [-I=include_pattern] [-E=exclude_pattern] [-L=log_file_path]\n\nOptions:\n  -I=pattern    Include only paths matching pattern\n  -E=pattern    Exclude paths matching pattern\n  -L=path       Log file path (default: vigifile.log)\n  -h, --help    Show this help message\n\nExamples:\n  VigiFile                    Watch current directory\n  VigiFile -I=src            Watch only src directory\n  VigiFile -E=.git           Exclude .git directory\n  VigiFile -L=changes.log     Log to changes.log"

/* Definations */
#define ERR_STR "Error %d : %s"
#define zero(x, y) _zero((i8 *)x, y)
#define BITMASK                                                                \
  IN_ACCESS | IN_ATTRIB | IN_CLOSE_WRITE | IN_CREATE | IN_DELETE |             \
      IN_DELETE_SELF | IN_MODIFY | IN_CLOSE_NOWRITE | IN_OPEN | IN_CREATE |    \
      IN_MOVE_SELF | IN_MOVED_FROM | IN_MOVED_TO | IN_IGNORED |                \
      IN_Q_OVERFLOW | IN_UNMOUNT | IN_ISDIR
/* Definations */

/* Function Signatures */
int main(int, char **);
int init(int *wfd, WatchList *watches, CLI *cli);
int deinit(int *wfd, WatchList *watches, CLI *cli, FILE *log_file);
void recurse_add(int *wfd, WatchList *watches, CLI *cli);
CLI *arg_parse(int argc, char **argv);
void _zero(i8 *, int);
/* Function Signatures */

//    struct inotify_event {
//       int      wd;       /* Watch descriptor */
//       uint32_t mask;     /* Mask describing event */
//       uint32_t cookie;   /* Unique cookie associating related
//                             events (for rename(2)) */
//       uint32_t len;      /* Size of name field */
//       char     name[];   /* Optional null-terminated name */
//    };

void queue_init(Queue *q);
void queue_destroy(Queue *q);
char *dequeue(Queue *q);
int queue_empty(Queue *q);
void enqueue(Queue *q, const char *path);
void sigint_handler(int signo);
void parse_event(struct inotify_event *events, FILE *log_file);
FILE *open_log_file(const char *path);
void close_log_file(FILE *log_file);

