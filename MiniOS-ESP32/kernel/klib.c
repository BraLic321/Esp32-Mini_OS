#include "klib.h"
#include "uart.h"

void *memset(void *d, int c, size_t n) { uint8_t *p = d; while (n--) *p++ = (uint8_t)c; return d; }
void *memcpy(void *d, const void *s, size_t n) { uint8_t *a = d; const uint8_t *b = s; while (n--) *a++ = *b++; return d; }
void *memmove(void *d, const void *s, size_t n)
{
    uint8_t *a = d; const uint8_t *b = s;
    if (a < b) { while (n--) *a++ = *b++; }
    else       { a += n; b += n; while (n--) *--a = *--b; }
    return d;
}
int memcmp(const void *x, const void *y, size_t n)
{
    const uint8_t *a = x, *b = y;
    while (n--) { if (*a != *b) return *a - *b; a++; b++; }
    return 0;
}
size_t strlen(const char *s) { size_t n = 0; while (s[n]) n++; return n; }
int strcmp(const char *a, const char *b) { while (*a && *a == *b) { a++; b++; } return (uint8_t)*a - (uint8_t)*b; }
char *strncpy(char *d, const char *s, size_t n)
{
    size_t i = 0;
    for (; i < n && s[i]; i++) d[i] = s[i];
    for (; i < n; i++) d[i] = 0;
    return d;
}

void kputc(char c)
{
    if (c == '\n') uart_putc('\r');
    uart_putc(c);
}

static int fmt_num(char *end, uint32_t v, unsigned base, int upper)
{
    const char *dig = upper ? "0123456789ABCDEF" : "0123456789abcdef";
    int n = 0;
    do { *--end = dig[v % base]; v /= base; n++; } while (v);
    return n;
}

static void pad(kputc_fn out, int n, char c) { while (n-- > 0) out(c); }

/* Soporta: %d %i %u %x %X %c %s %p %% con '-', '0', ancho y modificador 'l' */
int kvprintf(kputc_fn out, const char *f, va_list ap)
{
    int count = 0;
    while (*f) {
        if (*f != '%') { out(*f++); count++; continue; }
        f++;
        int left = 0, zero = 0, width = 0;
        if (*f == '-') { left = 1; f++; }
        if (*f == '0') { zero = 1; f++; }
        while (*f >= '0' && *f <= '9') width = width * 10 + (*f++ - '0');
        while (*f == 'l') f++;
        char buf[16];
        char *e = buf + sizeof buf;
        const char *s = 0;
        int len = 0, neg = 0, prefix = 0;
        switch (*f) {
        case 'd': case 'i': {
            int32_t v = va_arg(ap, int32_t);
            uint32_t u = (uint32_t)v;
            if (v < 0) { neg = 1; u = 0u - u; }
            len = fmt_num(e, u, 10, 0); s = e - len; break; }
        case 'u': len = fmt_num(e, va_arg(ap, uint32_t), 10, 0); s = e - len; break;
        case 'x': len = fmt_num(e, va_arg(ap, uint32_t), 16, 0); s = e - len; break;
        case 'X': len = fmt_num(e, va_arg(ap, uint32_t), 16, 1); s = e - len; break;
        case 'p': len = fmt_num(e, (uint32_t)va_arg(ap, void *), 16, 0); s = e - len; prefix = 1; zero = 1; width = 10; break;
        case 'c': buf[0] = (char)va_arg(ap, int); s = buf; len = 1; break;
        case 's': s = va_arg(ap, const char *); if (!s) s = "(null)"; len = (int)strlen(s); break;
        case '%': out('%'); count++; f++; continue;
        default:  out('%'); out(*f); count += 2; if (*f) f++; continue;
        }
        int total = len + neg + (prefix ? 2 : 0);
        int padn = width > total ? width - total : 0;
        if (!left && !zero) pad(out, padn, ' ');
        if (neg) out('-');
        if (prefix) { out('0'); out('x'); }
        if (!left && zero) pad(out, padn, '0');
        for (int i = 0; i < len; i++) out(s[i]);
        if (left) pad(out, padn, ' ');
        count += total + padn;
        f++;
    }
    return count;
}

void kprintf(const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    kvprintf(kputc, fmt, ap);
    va_end(ap);
}

int kstrtoi(const char *s)
{
    int neg = 0, base = 10, v = 0;
    if (*s == '-') { neg = 1; s++; }
    if (s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) { base = 16; s += 2; }
    for (;; s++) {
        int d;
        if (*s >= '0' && *s <= '9') d = *s - '0';
        else if (base == 16 && *s >= 'a' && *s <= 'f') d = *s - 'a' + 10;
        else if (base == 16 && *s >= 'A' && *s <= 'F') d = *s - 'A' + 10;
        else break;
        v = v * base + d;
    }
    return neg ? -v : v;
}
