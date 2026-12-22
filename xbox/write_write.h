#ifndef OPENSPYROX_XBOX_WRITE_WRITE_H
#define OPENSPYROX_XBOX_WRITE_WRITE_H
#include <stdint.h>
unsigned xbox_write_write_calls(void);
unsigned xbox_write_write_bytes(void);
unsigned xbox_write_write_last_fd(void);
unsigned xbox_write_write_bad_pointer(void);
const char *xbox_write_write_first(void);
const char *xbox_write_write_last(void);
#endif
