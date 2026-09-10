#include "../include/VigiFile.h"
#include <signal.h>
#include <stdio.h>
#include <sys/inotify.h>
#include <unistd.h>

extern volatile sig_atomic_t exit_f;

int main(int argc, char *argv[])
{
    CLI *clargs = arg_parse(argc, argv);
    int wfd;
    WatchList watches;
    FILE *log_file = open_log_file(clargs->log_path);
    if (!log_file) {
        fprintf(stderr, "Failed to open log file: %s\n", clargs->log_path);
        return EINIT;
    }
    if (init(&wfd, &watches, clargs) < 0) {
        close_log_file(log_file);
        return EINIT;
    }
    printf("VigiFile started. Watching current directory. Logging to: %s\n", clargs->log_path);
    printf("Press Ctrl+C to stop.\n");
    while (!exit_f){
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(wfd, &rfds);
    int rc = select(wfd + 1,&rfds,NULL,NULL,NULL);
    if (rc <= 0) continue;
    char buff[BUFSIZ];
    ssize_t len = read(wfd, buff, sizeof(buff));
    if (len <= 0) continue;
    size_t offset = 0;
    while (offset < (size_t)len)
    {struct inotify_event *event = (struct inotify_event *)(buff + offset);
        parse_event(event, log_file);
        offset += sizeof(struct inotify_event) + event->len;
    }
}
    if (deinit(&wfd, &watches, clargs, log_file) < 0)
        return EDEINIT;
    printf("\nVigiFile stopped.\n");
    return ESUCC;
}
