#include "webchat_history.h"
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#define HISTORY_PATH "/sdcard/Aether/webchat.log"
#define HISTORY_LIMIT 65536L
static StaticSemaphore_t mutex_storage;
static SemaphoreHandle_t mutex;
static portMUX_TYPE init_lock = portMUX_INITIALIZER_UNLOCKED;

static SemaphoreHandle_t lock_get(void)
{
    taskENTER_CRITICAL(&init_lock);
    if (!mutex) mutex = xSemaphoreCreateMutexStatic(&mutex_storage);
    SemaphoreHandle_t result = mutex;
    taskEXIT_CRITICAL(&init_lock);
    return result;
}

static bool safe_line(const char *s, size_t max)
{
    if (!s) return false;
    size_t n = strnlen(s, max + 1);
    if (!n || n > max) return false;
    for (size_t i = 0; i < n; i++) if ((unsigned char)s[i] < 32 || s[i] == '\\') return false;
    return true;
}

bool webchat_history_append(const char *direction, const char *text)
{
    if (!safe_line(direction, 12) || !safe_line(text, 200)) return false;
    SemaphoreHandle_t m = lock_get();
    if (!m || xSemaphoreTake(m, pdMS_TO_TICKS(200)) != pdTRUE) return false;
    struct stat st;
    bool ok = false;
    if (stat("/sdcard", &st) == 0 && S_ISDIR(st.st_mode)) {
        mkdir("/sdcard/Aether", 0755);
        if (stat(HISTORY_PATH, &st) == 0 && st.st_size > HISTORY_LIMIT) {
            /* Rotate rather than allow unbounded storage growth. */
            rename(HISTORY_PATH, "/sdcard/Aether/webchat.old.log");
        }
        FILE *f = fopen(HISTORY_PATH, "a");
        if (f) {
            ok = fprintf(f, "%s\t%s\n", direction, text) > 0;
            if (fflush(f) != 0) ok = false;
            if (fclose(f) != 0) ok = false;
        }
    }
    xSemaphoreGive(m);
    return ok;
}

size_t webchat_history_read(char *out, size_t capacity)
{
    if (!out || capacity < 2) return 0;
    out[0] = 0;
    SemaphoreHandle_t m = lock_get();
    if (!m || xSemaphoreTake(m, pdMS_TO_TICKS(200)) != pdTRUE) return 0;
    size_t n = 0;
    FILE *f = fopen(HISTORY_PATH, "r");
    if (f) {
        n = fread(out, 1, capacity - 1, f);
        out[n] = 0;
        fclose(f);
    }
    xSemaphoreGive(m);
    return n;
}
