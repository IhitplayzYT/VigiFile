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
    if (init(&wfd, &watches, clargs) < 0) return EINIT;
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
        parse_event(event);
        offset += sizeof(struct inotify_event) + event->len;
    }
}
    if (deinit(&wfd, &watches, clargs) < 0)
        return EDEINIT;
    return ESUCC;
}
