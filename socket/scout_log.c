#include "scout_log.h"
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>


static FILE *log_file = NULL;
static log_config_t config;
static pthread_mutex_t log_mutex = PTHREAD_MUTEX_INITIALIZER;

static time_t last_rotation_check = 0;
static int log_since_check = 0;
static uint64_t total_logs = 0;

static const char* level_names[] = { "DEBUG", "INFO", "WARN", "ERROR", "FATAL" };
static const char *level_colors[] = { "\033[36m", "\033[32m", "\033[33m", "\033[31m", "\033[35m" };

static const char* get_mod_name(log_module_t mod){
    switch(mod){
        case MOD_SOCKET: return "SOCK";
        case MOD_CONFIG: return "CONF";
        case MOD_DAEMON: return "DAEM";
        case MOD_CLIENT: return "CLNT";
        default: return "GENR";
    }
}


static void rotate_log(void){
    if(config.rotate_size_mb <= 0 || !log_file) return;
    if(++log_since_check < config.check_interval) return;
    log_since_check = 0;
    struct stat st;
    if(stat(config.log_path, &st) == 0 && (st.st_size / (1024*1024)) >= config.rotate_size_mb){
        fclose(log_file);
        char old_p[512], new_p[512];
        for(int i = config.max_backups -1; i>0;i--){
            snprintf(old_p, sizeof(old_p), "%s.%d", config.log_path, i);
            snprintf(new_p, sizeof(new_p), "%s.%d", config.log_path, i+1);
            rename(old_p, new_p);
        }
        snprintf(new_p, sizeof(new_p), "%s.1", config.log_path);
        rename(config.log_path, new_p);

        log_file = fopen(config.log_path, "a");
        if(log_file) setvbuf(log_file, NULL, _IOLBF, 8192);
    }
}

void scout_log_init(const log_config_t *cfg){
    pthread_mutex_lock(&log_mutex);
    memcpy(&config, cfg, sizeof(log_config_t));
    if (config.check_interval <=0) config.check_interval = 50;
    log_file = fopen(config.log_path, "a");
    if (log_file){
        setvbuf(log_file, NULL, _IOLBF, 8192);
        pthread_mutex_unlock(&log_mutex);
        LOG_INFO("Log system initialized. Path: %s", config.log_path);
    }else{
        pthread_mutex_unlock(&log_mutex);
        fprintf(stderr, "Failed to open log file: %s\n", config.log_path);
    }
}

void scout_log(log_level_t level, log_module_t module, const char* file, int line, const char* func, const char* format, ...){
    if (level < config.level) return;
    if(level == LOG_DEBUG && !(config.modules & module)) return;

    pthread_mutex_lock(&log_mutex);
    rotate_log();

    struct timespec ts;
    clock_gettime(CLOCK_REALTIME, &ts);
    struct tm tm_info;
    localtime_r(&ts.tv_sec, &tm_info);
    char time_str[32];
    strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", &tm_info);

    va_list args, args_copy;
    va_start(args, format);
    va_copy(args_copy, args);

    int len = vsnprintf(NULL, 0, format, args_copy) + 1;
    va_end(args_copy);

    char stack_buf[1024];
    char *msg = stack_buf;
    int is_heap = 0;

    if(len > (int)sizeof(stack_buf)){
        msg = (char *)malloc(len);
        if(!msg){
            msg = stack_buf;
            vsnprintf(msg, sizeof(stack_buf), format, args);
        }else{
            is_heap = 1;
            vsnprintf(msg, len, format, args);
        }
    }else{
        vsnprintf(msg, sizeof(stack_buf), format, args);
    }
    va_end(args);

    const char* m_name = get_mod_name(module);
    if (log_file) {
        fprintf(log_file, "[%s.%03ld] [%s] [%s] [%s:%d] %s\n",
                time_str, ts.tv_nsec / 1000000, level_names[level],
                m_name, file, line, msg);
        if (config.flush_on_error && level >= LOG_ERROR) fflush(log_file);
    }
    if (config.stdout_console) {
        fprintf(stderr, "%s[%s]%s [%s] [%s] %s\n",
                level_colors[level], level_names[level], "\033[0m",
                time_str, m_name, msg);
    }

    if(is_heap) free(msg);
    total_logs++;
    pthread_mutex_unlock(&log_mutex);
    if (level == LOG_FATAL){
        scout_log_close();
        exit(EXIT_FAILURE);
    }
}

void scout_log_close(void){
    pthread_mutex_lock(&log_mutex);
    if(log_file){
        LOG_INFO("LOGGING STOPPED. Total log count: %llu", (unsigned long long)total_logs);
        fclose(log_file);
        log_file = NULL;
    }
    pthread_mutex_unlock(&log_mutex);
}
