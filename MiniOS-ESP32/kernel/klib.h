#pragma once
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>

void  *memset(void *d, int c, size_t n);
void  *memcpy(void *d, const void *s, size_t n);
void  *memmove(void *d, const void *s, size_t n);
int    memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int    strcmp(const char *a, const char *b);
char  *strncpy(char *d, const char *s, size_t n);

typedef void (*kputc_fn)(char);
void kputc(char c);                                    /* UART, '\n' -> "\r\n" */
int  kvprintf(kputc_fn out, const char *fmt, va_list ap);
void kprintf(const char *fmt, ...);                    /* directo a UART, sin mutex */
int  kstrtoi(const char *s);                           /* decimal, 0x.. hex, signo */
