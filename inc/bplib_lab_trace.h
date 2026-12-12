/** Opt-in Linux mission test probes. Ordinary builds omit timers and trace I/O. */
#ifndef BPLIB_LAB_TRACE_H
#define BPLIB_LAB_TRACE_H
#ifdef BPLIB_LUNAR_TRACE
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#include <errno.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include <string.h>
/** Select one contact for per-transfer measurements on the native lab host. */
static inline int lab_selected_contact(const char *name, unsigned contact)
{
    const char *setting = getenv(name);
    char number[16];
    if (!setting) return 0;
    snprintf(number, sizeof(number), "%u", contact);
    return strcmp(number, setting) == 0;
}
#define lab_egress_contact(contact) lab_selected_contact("BPLIB_TRACE_EGRESS_CONTACT", contact)
#define lab_ground_contact(contact) lab_selected_contact("BPLIB_TRACE_GROUND_CONTACT", contact)
/** Use the same Linux monotonic epoch as the workload publisher and delivery probes. */
static inline uint64_t lab_clock(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}
/** Write a bounded event with a single write. Trace failures never change the caller's errno. */
static inline void lab_event(const char *kind, const char *format, ...)
{
    if (!getenv("BPLIB_ORBIT_PROBE")) return;
    int saved = errno;
    char line[512];
    int prefix = snprintf(line, sizeof(line), "BPTRACE %llu %s ", (unsigned long long)lab_clock(), kind);
    if (prefix > 0 && (size_t)prefix < sizeof(line)-1) {
        va_list args;
        va_start(args, format);
        int n = vsnprintf(line+prefix, sizeof(line)-(size_t)prefix-1, format, args);
        va_end(args);
        if (n >= 0 && (size_t)n < sizeof(line)-(size_t)prefix-1) {
            line[prefix+n] = '\n';
            /* One best-effort write. A short trace must never stall the mission on retry. */
            ssize_t written = write(STDERR_FILENO, line, (size_t)(prefix+n+1));
            (void)written;
        }
    }
    errno = saved;
}
#define BPLAB(...) lab_event(__VA_ARGS__)
#else
#define BPLAB(...) ((void)0)
#endif
#endif
