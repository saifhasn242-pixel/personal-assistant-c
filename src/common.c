#define _CRT_SECURE_NO_WARNINGS
#include "common.h"

#include <ctype.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void copy_str(char *dst, size_t dstsz, const char *src)
{
    size_t i = 0;
    if (dstsz == 0) return;
    while (src[i] != '\0' && i + 1 < dstsz) {
        dst[i] = src[i];
        ++i;
    }
    dst[i] = '\0';
}

void trim(char *s)
{
    size_t len = strlen(s);
    while (len > 0 && isspace((unsigned char)s[len - 1])) s[--len] = '\0';
    size_t i = 0;
    while (s[i] != '\0' && isspace((unsigned char)s[i])) ++i;
    if (i > 0) memmove(s, s + i, len - i + 1);
}

int read_line(char *buf, size_t size)
{
    if (size == 0 || size > (size_t)INT_MAX) return 0;

    for (;;) {
        size_t len;
        int c;

        if (fgets(buf, (int)size, stdin) == NULL) {
            buf[0] = '\0';
            return 0;
        }

        len = strlen(buf);
        if (len > 0 && buf[len - 1] == '\n') {
            buf[len - 1] = '\0';
            return 1;
        }

        c = getchar();
        if (c == '\n' || c == EOF) return 1;
        while (c != '\n' && c != EOF) c = getchar();

        printf("\nالإدخال أطول من المساحة المتاحة؛ أعد إدخاله بشكل أقصر.\nأعد الإدخال: ");
        fflush(stdout);
    }
}

int read_int(const char *prompt, int *out)
{
    char buf[64];
    char *end = NULL;
    long v;
    printf("%s", prompt);
    fflush(stdout);
    if (!read_line(buf, sizeof buf)) return 0;
    v = strtol(buf, &end, 10);
    if (end == buf) return 0;
    while (*end == ' ') ++end;
    if (*end != '\0') return 0;
    *out = (int)v;
    return 1;
}

void wait_enter(void)
{
    char buf[256];
    printf("\nاضغط Enter للمتابعة...");
    fflush(stdout);
    (void)read_line(buf, sizeof buf);
}

int equals_ci(const char *a, const char *b)
{
    while (*a != '\0' && *b != '\0') {
        if (tolower((unsigned char)*a) != tolower((unsigned char)*b)) return 0;
        ++a; ++b;
    }
    return *a == '\0' && *b == '\0';
}

int contains_ci(const char *hay, const char *needle)
{
    size_t nl;
    size_t i, j;
    if (needle[0] == '\0') return 1;
    nl = strlen(needle);
    for (i = 0; hay[i] != '\0'; ++i) {
        j = 0;
        while (j < nl && hay[i + j] != '\0' &&
               tolower((unsigned char)hay[i + j]) == tolower((unsigned char)needle[j]))
            ++j;
        if (j == nl) return 1;
    }
    return 0;
}

size_t utf8_prefix(const char *s, size_t max_bytes)
{
    size_t len = strlen(s);
    size_t end = len < max_bytes ? len : max_bytes;

    if (end == len) return end;

    while (end > 0 && ((unsigned char)s[end] & 0xC0) == 0x80)
        --end;

    return end;
}

void print_preview(const char *s)
{
    size_t len = strlen(s);
    size_t shown = utf8_prefix(s, 200);

    fwrite(s, 1, shown, stdout);
    if (shown < len)
        printf("... [تم إظهار %zu من %zu بايت]", shown, len);
}

/* يطبع النص في سطر واحد، وبحد أقصى 200 بايت، لأسئلة التعديل. */
void print_inline(const char *s)
{
    size_t len = strlen(s);
    size_t shown = utf8_prefix(s, 200);
    size_t i;

    for (i = 0; i < shown; ++i)
        putchar(s[i] == '\n' ? ' ' : s[i]);

    if (shown < len)
        printf("... [تم إظهار %zu من %zu بايت]", shown, len);
}

/* ---- ترميز الحقول في الملف ---- */
/* نهرّب \ و | والسطر الجديد حتى يبقى كل سجل في سطر واحد. */

int escape_field(const char *in, char *out, size_t outsz)
{
    size_t o = 0;
    size_t i;

    if (outsz == 0) return 0;
    for (i = 0; in[i] != '\0'; ++i) {
        char c = in[i];
        size_t needed = (c == '\\' || c == '\n' || c == '|') ? 2 : 1;
        if (needed >= outsz - o) {
            out[o] = '\0';
            return 0;
        }
        if (c == '\\')      { out[o++] = '\\'; out[o++] = '\\'; }
        else if (c == '\n') { out[o++] = '\\'; out[o++] = 'n';  }
        else if (c == '|')  { out[o++] = '\\'; out[o++] = 'p';  }
        else                { out[o++] = c; }
    }
    out[o] = '\0';
    return 1;
}

void unescape_field(const char *in, char *out, size_t outsz)
{
    size_t o = 0;
    size_t i;
    for (i = 0; in[i] != '\0' && o + 1 < outsz; ++i) {
        if (in[i] == '\\' && in[i + 1] != '\0') {
            char n = in[i + 1];
            if (n == 'n')      out[o++] = '\n';
            else if (n == 'p') out[o++] = '|';
            else               out[o++] = n;
            ++i;
        } else {
            out[o++] = in[i];
        }
    }
    out[o] = '\0';
}

int split_fields(char *line, char *fields[], int max_fields)
{
    int n = 0;
    char *p = line;
    if (max_fields <= 0) return 0;
    fields[n++] = p;
    while (*p != '\0') {
        if (*p == '\\' && p[1] != '\0') { p += 2; continue; }
        if (*p == '|') {
            *p = '\0';
            if (n >= max_fields) return n;
            fields[n++] = p + 1;
        }
        ++p;
    }
    return n;
}

int replace_file_from_tmp(const char *tmp_file, const char *target)
{
#ifdef _WIN32
    size_t tlen = strlen(target);
    char *bak_file = (char *)malloc(tlen + 5);
    int had_orig = 0;

    if (bak_file == NULL) {
        (void)remove(tmp_file);
        return 0;
    }
    memcpy(bak_file, target, tlen);
    memcpy(bak_file + tlen, ".bak", 5);

    (void)remove(bak_file);
    had_orig = (rename(target, bak_file) == 0);
    if (rename(tmp_file, target) != 0) {
        if (had_orig) (void)rename(bak_file, target);
        (void)remove(tmp_file);
        free(bak_file);
        return 0;
    }
    if (had_orig) (void)remove(bak_file);
    free(bak_file);
    return 1;
#else
    if (rename(tmp_file, target) != 0) {
        (void)remove(tmp_file);
        return 0;
    }
    return 1;
#endif
}
