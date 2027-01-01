// Files in one folder in place of the device's flash, plus the simulated clock chip and its time.
#pragma once

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

bool storage_open(const char *folder); // creates it if needed
bool storage_read(const char *name, void *buf, size_t max, size_t *size);
void storage_write(const char *name, const void *buf, size_t size);
