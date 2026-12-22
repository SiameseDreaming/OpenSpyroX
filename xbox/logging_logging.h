#ifndef OPENSPYROX_XBOX_LOGGING_LOGGING_H
#define OPENSPYROX_XBOX_LOGGING_LOGGING_H

/* Bounded diagnostics for open-spyro's real host.log import. */
unsigned xbox_logging_log_count(void);
unsigned xbox_logging_log_level(void);
int xbox_logging_log_invalid(void);
const char *xbox_logging_first_log(void);
const char *xbox_logging_last_log(void);

#endif
