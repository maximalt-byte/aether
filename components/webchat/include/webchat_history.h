#pragma once
#include <stdbool.h>
#include <stddef.h>
/* Optional local webchat audit log, separate from Meshtastic history. */
bool webchat_history_append(const char *direction, const char *text);
size_t webchat_history_read(char *out, size_t capacity);
