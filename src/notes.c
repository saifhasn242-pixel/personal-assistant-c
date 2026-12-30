#define _CRT_SECURE_NO_WARNINGS
#include "notes.h"
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int load_notes(Note notes[], int max_notes)
{
    FILE *f = fopen(NOTES_FILE, "r");
    char line[NOTE_RECORD_LINE_CAP];
    int count = 0;

    if (f == NULL) return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        size_t len = strlen(line);
        char *fields[4];
        int nf;
        Note *nt;

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;
        if (count >= max_notes) break;

        nf = split_fields(line, fields, 4);
        if (nf < 4) continue;

        nt = &notes[count];
        nt->id = atoi(fields[0]);
        unescape_field(fields[1], nt->project, sizeof nt->project);
        unescape_field(fields[2], nt->title,   sizeof nt->title);
        unescape_field(fields[3], nt->text,    sizeof nt->text);
        ++count;
    }
    fclose(f);
    return count;
}

int save_notes(const Note notes[], int count)
{
    const char *tmp_file = NOTES_FILE ".tmp";
    FILE *f = fopen(tmp_file, "w");
    int i;

    if (f == NULL) return 0;
    if (fprintf(f, "#NOTES 1\n") < 0) {
        fclose(f);
        remove(tmp_file);
        return 0;
    }
    for (i = 0; i < count; ++i) {
        char p[400], t[800], x[NOTE_TEXT_CAP * 2 + 1];
        if (!escape_field(notes[i].project, p, sizeof p) ||
            !escape_field(notes[i].title,   t, sizeof t) ||
            !escape_field(notes[i].text,    x, sizeof x)) {
            fclose(f);
            remove(tmp_file);
            return 0;
        }
        if (fprintf(f, "%d|%s|%s|%s\n", notes[i].id, p, t, x) < 0) {
            fclose(f);
            remove(tmp_file);
            return 0;
        }
    }
    if (fclose(f) != 0) {
        remove(tmp_file);
        return 0;
    }
    return replace_file_from_tmp(tmp_file, NOTES_FILE);
}

int search_notes(const Note notes[], int count,
                 const char project[], const char keyword[],
                 int results[], int max_results)
{
    int found = 0;
    int i;

    for (i = 0; i < count && found < max_results; ++i) {
        if (project[0] != '\0' && !equals_ci(notes[i].project, project)) continue;
        if (keyword[0] != '\0' &&
            !contains_ci(notes[i].title, keyword) &&
            !contains_ci(notes[i].text,  keyword)) continue;
        results[found++] = i;
    }
    return found;
}

static int next_note_id(const Note notes[], int count)
{
    int mx = 0, i;
    for (i = 0; i < count; ++i) if (notes[i].id > mx) mx = notes[i].id;
    return mx + 1;
}

static void print_note(const Note *n)
{
    printf("  [#%d] المشروع: %s\n", n->id, n->project);
    printf("        العنوان: %s\n", n->title);
    printf("        النص   : ");
    print_preview(n->text);
    putchar('\n');
}

void add_note(Note notes[], int *count)
{
    Note n;

    if (*count >= MAX_NOTES) {
        printf("امتلأت قائمة الملاحظات.\n");
        return;
    }
    memset(&n, 0, sizeof n);
    n.id = next_note_id(notes, *count);

    printf("اسم المشروع: ");
    fflush(stdout);
    if (!read_line(n.project, sizeof n.project)) { printf("\nأُلغي الإدخال.\n"); return; }
    trim(n.project);

    printf("عنوان الملاحظة: ");
    fflush(stdout);
    if (!read_line(n.title, sizeof n.title)) { printf("\nأُلغي الإدخال.\n"); return; }
    trim(n.title);

    printf("نص الملاحظة: ");
    fflush(stdout);
    if (!read_line(n.text, sizeof n.text)) { printf("\nأُلغي الإدخال.\n"); return; }

    if (n.title[0] == '\0' && n.text[0] == '\0') {
        printf("لم تُحفظ: العنوان والنص فارغان.\n");
        return;
    }
    if (n.project[0] == '\0') copy_str(n.project, sizeof n.project, "عام");

    notes[*count] = n;
    ++(*count);
    if (save_notes(notes, *count))
        printf("تمت إضافة الملاحظة #%d.\n", n.id);
    else
        printf("أُضيفت الملاحظة #%d في الذاكرة، لكن تعذر حفظها في الملف.\n", n.id);
}

void edit_note(Note notes[], int count)
{
    int id, i;
    char buf[NOTE_TEXT_CAP];
    Note *n = NULL;

    if (!read_int("رقم الملاحظة (ID): ", &id)) return;
    for (i = 0; i < count; ++i) {
        if (notes[i].id == id) { n = &notes[i]; break; }
    }
    if (n == NULL) { printf("لا توجد ملاحظة بهذا الرقم.\n"); return; }

    printf("اترك الحقل فارغًا للإبقاء على قيمته، واكتب - لتفريغه.\n");

    printf("المشروع الحالي [%s]، الجديد: ", n->project);
    if (!read_line(buf, sizeof buf)) return;
    trim(buf);
    if (strcmp(buf, "-") == 0) copy_str(n->project, sizeof n->project, "عام");
    else if (buf[0] != '\0') copy_str(n->project, sizeof n->project, buf);

    printf("العنوان الحالي [%s]، الجديد: ", n->title);
    if (!read_line(buf, sizeof buf)) return;
    trim(buf);
    if (strcmp(buf, "-") == 0) n->title[0] = '\0';
    else if (buf[0] != '\0') copy_str(n->title, sizeof n->title, buf);

    printf("النص الحالي [");
    print_inline(n->text);
    printf("]، النص الجديد: ");
    if (!read_line(buf, sizeof buf)) return;
    if (strcmp(buf, "-") == 0) n->text[0] = '\0';
    else if (buf[0] != '\0') copy_str(n->text, sizeof n->text, buf);

    if (save_notes(notes, count)) printf("تم تعديل الملاحظة #%d.\n", id);
    else printf("تعذر حفظ التعديل في الملف.\n");
}

void show_notes(const Note notes[], int count)
{
    int i;
    if (count == 0) { printf("لا توجد ملاحظات.\n"); return; }
    for (i = 0; i < count; ++i) print_note(&notes[i]);
    printf("المجموع: %d\n", count);
}

void search_notes_menu(const Note notes[], int count)
{
    char project[100], keyword[200];
    int results[MAX_NOTES];
    int found, i;

    printf("المشروع (اتركه فارغًا للبحث في الكل): ");
    fflush(stdout);
    read_line(project, sizeof project);
    trim(project);

    printf("الكلمة المطلوبة (اتركها فارغة لعرض كل ملاحظات المشروع): ");
    fflush(stdout);
    read_line(keyword, sizeof keyword);
    trim(keyword);

    found = search_notes(notes, count, project, keyword, results, MAX_NOTES);
    if (found == 0) { printf("لا نتائج.\n"); return; }
    for (i = 0; i < found; ++i) print_note(&notes[results[i]]);
    printf("عدد النتائج: %d\n", found);
}
