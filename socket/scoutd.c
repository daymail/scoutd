//NOTE: scoutd daemonized socket
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <signal.h>
#include <sys/un.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include "scout_log.h"

#define SOCK_PATH "/tmp/scoutd.sock"
#define SOCK_PID "/tmp/scoutd.pid"
#define LOG_PATH "/tmp/scoutd.log"

static volatile sig_atomic_t running = 1;
static int server_fd = -1;

void sig_handler(int sig){

}

void daemonize(){
    pid_t pid = fork();
    if (pid < 0){
        perror("[ERROR]: Fork failed.");
        exit(EXIT_FAILURE);
    }
}
int main(int argc, char* argv[]){
    log_config_t log_cfg= {
        .log_path = LOG_PATH,
        .level = LOG_INFO,
        .modules = MOD_ALL,
        .rotate_size_mb = 10,
        .max_backups = 5,
        .stdout_console = 1,
        .flush_on_error = 1,
        .check_interval = 100
    };
    scout_log_init(&log_cfg);
    unlink(SOCK_PATH);
    struct sigaction action;
    action.sa_handler = sig_handler;
    while(running){
        printf("RUNNING");
    }
    unlink(SOCK_PATH);
    return 0;
}
