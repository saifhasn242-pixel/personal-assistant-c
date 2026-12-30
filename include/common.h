#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

/* أدوات النصوص والإدخال */
void copy_str(char *dst, size_t dstsz, const char *src);
void trim(char *s);
int read_line(char *buf, size_t size);
int read_int(const char *prompt, int *out);
void wait_enter(void);

int equals_ci(const char *a, const char *b);
int contains_ci(const char *hay, const char *needle);

size_t utf8_prefix(const char *s, size_t max_bytes);
void print_preview(const char *s);
void print_inline(const char *s);

/* ترميز الحقول في الملف */
int escape_field(const char *in, char *out, size_t outsz);
void unescape_field(const char *in, char *out, size_t outsz);
int split_fields(char *line, char *fields[], int max_fields);
int replace_file_from_tmp(const char *tmp_file, const char *target);

#endif /* COMMON_H */
