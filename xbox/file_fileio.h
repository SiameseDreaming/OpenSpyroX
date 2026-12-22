#ifndef OPENSPYROX_XBOX_FILE_FILEIO_H
#define OPENSPYROX_XBOX_FILE_FILEIO_H

/* File I/O host-import diagnostics, independently of the game runtime. */
const char *xbox_file_last_path(void);
const char *xbox_file_last_mode(void);
const char *xbox_file_last_operation(void);
int xbox_file_last_status(void); /* -1=open failed; -2=bad args/mode; 0=OK */
unsigned xbox_file_open_count(void);
unsigned xbox_file_read_bytes(void);
void xbox_file_close_all(void);
#endif
