#ifndef SCOUT_LOGS_H
#define SCOUT_LOGS_H

#include <stdio.h>
#include <time.h>
#include <stdarg.h>
#include <stdint.h>
#include <pthread.h>

typedef enum{
    LOG_DEBUG = 0,
    LOG_INFO,
    LOG_WARN,
    LOG_ERROR,
    LOG_FATAL
}log_level_t;

typedef enum{
    MOD_GENERAL = 1<<0,
    MOD_SOCKET  = 1<<1,
    MOD_CONFIG  = 1<<2,
    MOD_DAEMON  = 1<<3,
    MOD_CLIENT  = 1<<4,
    MOD_ALL     = 0xFFFFFFFF,
}log_module_t;

typedef struct{
    char log_path[256];
    log_level_t level;
    uint32_t modules;
    int rotate_size_mb;
    int max_backups;
    int stdout_console;
    int flush_on_error;
    int check_interval;
}log_config_t;

void scout_log(log_level_t level, log_module_t module, const char* file, int line, const char* func, const char* format, ...);
void scout_log_init(const log_config_t *cfg);
void scout_log_close(void);
void scout_log_set_level(log_level_t level);
void scout_log_set_module(log_module_t module, int enabled);


#define LOG_MOD(level, module, ...)\
    scout_log(level, module, __FILE__, __LINE__, __func__, __VA_ARGS__)

#define LOG_DEBUG(...) LOG_MOD(LOG_DEBUG, MOD_GENERAL, __VA_ARGS__)
#define LOG_INFO(...) LOG_MOD(LOG_INFO,  MOD_GENERAL, __VA_ARGS__)
#define LOG_WARN(...) LOG_MOD(LOG_WARN,  MOD_GENERAL, __VA_ARGS__)
#define LOG_ERROR(...) LOG_MOD(LOG_ERROR, MOD_GENERAL, __VA_ARGS__)
#define LOG_FATAL(...) LOG_MOD(LOG_FATAL, MOD_GENERAL, __VA_ARGS__)

#define LOG_DEBUG_SOCKET(...)  LOG_MOD(LOG_DEBUG, MODULE_SOCKET, __VA_ARGS__)
#define LOG_DEBUG_CONFIG(...)  LOG_MOD(LOG_DEBUG, MODULE_CONFIG, __VA_ARGS__)
#define LOG_DEBUG_DAEMON(...)  LOG_MOD(LOG_DEBUG, MODULE_DAEMON, __VA_ARGS__)
#define LOG_DEBUG_CLIENT(...)  LOG_MOD(LOG_DEBUG, MODULE_CLIENT, __VA_ARGS__)

#endif
