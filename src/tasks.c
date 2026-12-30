#define _CRT_SECURE_NO_WARNINGS
#include "tasks.h"
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static int is_digit_ascii(char c)
{
    return c >= '0' && c <= '9';
}

static int days_in_month(int year, int month)
{
    static const int days[] = { 31, 28, 31, 30, 31, 30,
                                31, 31, 30, 31, 30, 31 };
    int leap;
    if (month < 1 || month > 12) return 0;
    leap = (year % 400 == 0) || (year % 4 == 0 && year % 100 != 0);
    if (month == 2 && leap) return 29;
    return days[month - 1];
}

static int valid_date(const char *s)
{
    int y, m, d;
    int i;
    if (strlen(s) != 10 || s[4] != '-' || s[7] != '-') return 0;
    for (i = 0; i < 10; ++i) {
        if (i == 4 || i == 7) continue;
        if (!is_digit_ascii(s[i])) return 0;
    }
    y = (s[0] - '0') * 1000 + (s[1] - '0') * 100 +
        (s[2] - '0') * 10 + (s[3] - '0');
    m = (s[5] - '0') * 10 + (s[6] - '0');
    d = (s[8] - '0') * 10 + (s[9] - '0');
    if (y < 1900 || y > 2999 || m < 1 || m > 12) return 0;
    return d >= 1 && d <= days_in_month(y, m);
}

static int valid_time(const char *s)
{
    int h, mi;
    if (strlen(s) != 5 || s[2] != ':') return 0;
    if (!is_digit_ascii(s[0]) || !is_digit_ascii(s[1]) ||
        !is_digit_ascii(s[3]) || !is_digit_ascii(s[4])) return 0;
    h = (s[0] - '0') * 10 + (s[1] - '0');
    mi = (s[3] - '0') * 10 + (s[4] - '0');
    return h <= 23 && mi <= 59;
}

int load_tasks(Task tasks[], int max_tasks)
{
    FILE *f = fopen(TASKS_FILE, "r");
    char line[4096];
    int count = 0;

    if (f == NULL) return 0;

    while (fgets(line, sizeof line, f) != NULL) {
        size_t len = strlen(line);
        char *fields[6];
        int nf;
        Task *t;

        while (len > 0 && (line[len - 1] == '\n' || line[len - 1] == '\r'))
            line[--len] = '\0';
        if (len == 0 || line[0] == '#') continue;
        if (count >= max_tasks) break;

        nf = split_fields(line, fields, 6);
        if (nf < 6) continue;

        t = &tasks[count];
        t->id = atoi(fields[0]);
        unescape_field(fields[1], t->project, sizeof t->project);
        unescape_field(fields[2], t->title,   sizeof t->title);
        copy_str(t->date, sizeof t->date, fields[3]);
        copy_str(t->time, sizeof t->time, fields[4]);
        t->completed = atoi(fields[5]);
        ++count;
    }
    fclose(f);
    return count;
}

int save_tasks(const Task tasks[], int count)
{
    const char *tmp_file = TASKS_FILE ".tmp";
    FILE *f = fopen(tmp_file, "w");
    int i;

    if (f == NULL) return 0;
    if (fprintf(f, "#TASKS 1\n") < 0) {
        fclose(f);
        remove(tmp_file);
        return 0;
    }
    for (i = 0; i < count; ++i) {
        char p[400], t[800];
        if (!escape_field(tasks[i].project, p, sizeof p) ||
            !escape_field(tasks[i].title,   t, sizeof t)) {
            fclose(f);
            remove(tmp_file);
            return 0;
        }
        if (fprintf(f, "%d|%s|%s|%s|%s|%d\n",
                    tasks[i].id, p, t, tasks[i].date, tasks[i].time, tasks[i].completed) < 0) {
            fclose(f);
            remove(tmp_file);
            return 0;
        }
    }
    if (fclose(f) != 0) {
        remove(tmp_file);
        return 0;
    }
    return replace_file_from_tmp(tmp_file, TASKS_FILE);
}

int search_tasks(const Task tasks[], int count,
                 const char project[], const char keyword[],
                 int results[], int max_results)
{
    int found = 0;
    int i;

    for (i = 0; i < count && found < max_results; ++i) {
        if (project[0] != '\0' && !equals_ci(tasks[i].project, project)) continue;
        if (keyword[0] != '\0' && !contains_ci(tasks[i].title, keyword)) continue;
        results[found++] = i;
    }
    return found;
}

static int next_task_id(const Task tasks[], int count)
{
    int mx = 0, i;
    for (i = 0; i < count; ++i) if (tasks[i].id > mx) mx = tasks[i].id;
    return mx + 1;
}

static void print_task(const Task *t)
{
    printf("  [#%d] %s %s  %s | %s | %s\n",
           t->id, t->date, t->time,
           t->completed ? "[تم]" : "[مفتوحة]",
           t->project, t->title);
}

static int cmp_task(const void *a, const void *b)
{
    const Task *x = (const Task *)a;
    const Task *y = (const Task *)b;
    int c = strcmp(x->date, y->date);
    if (c != 0) return c;
    c = strcmp(x->time, y->time);
    if (c != 0) return c;
    return x->id - y->id;
}

void add_task(Task tasks[], int *count)
{
    Task t;
    char buf[32];

    if (*count >= MAX_TASKS) {
        printf("امتلأت قائمة المهام.\n");
        return;
    }
    memset(&t, 0, sizeof t);
    t.id = next_task_id(tasks, *count);

    printf("اسم المشروع: ");
    fflush(stdout);
    read_line(t.project, sizeof t.project);
    trim(t.project);

    printf("عنوان المهمة: ");
    fflush(stdout);
    read_line(t.title, sizeof t.title);
    trim(t.title);
    if (t.title[0] == '\0') { printf("لم تُحفظ: العنوان فارغ.\n"); return; }

    for (;;) {
        printf("التاريخ (YYYY-MM-DD): ");
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) { printf("\nأُلغي الإدخال.\n"); return; }
        trim(buf);
        if (valid_date(buf)) break;
        printf("صيغة غير صحيحة، أعد المحاولة.\n");
    }
    copy_str(t.date, sizeof t.date, buf);

    for (;;) {
        printf("الوقت (HH:MM): ");
        fflush(stdout);
        if (!read_line(buf, sizeof buf)) { printf("\nأُلغي الإدخال.\n"); return; }
        trim(buf);
        if (valid_time(buf)) break;
        printf("صيغة غير صحيحة، أعد المحاولة.\n");
    }
    copy_str(t.time, sizeof t.time, buf);

    if (t.project[0] == '\0') copy_str(t.project, sizeof t.project, "عام");

    tasks[*count] = t;
    ++(*count);
    if (save_tasks(tasks, *count))
        printf("تمت إضافة المهمة #%d.\n", t.id);
    else
        printf("أُضيفت المهمة #%d في الذاكرة، لكن تعذر حفظها في الملف.\n", t.id);
}

static int format_tm_date(const struct tm *value, char out[11])
{
    return strftime(out, 11, "%Y-%m-%d", value) == 10;
}

static int make_period_range(int mode, char start[11], char end[11])
{
    time_t now = time(NULL);
    struct tm *ptr;
    struct tm cur;
    time_t stamp;

    ptr = localtime(&now);
    if (ptr == NULL) return 0;
    cur = *ptr;
    cur.tm_isdst = 0;   /* لا يوجد توقيت صيفي */

    if (mode == 1) { /* اليوم */
        return format_tm_date(&cur, start) && format_tm_date(&cur, end);
    }
    if (mode == 2) { /* الأسبوع الحالي، من السبت إلى الجمعة */
        cur.tm_mday -= (cur.tm_wday + 1) % 7;
        stamp = mktime(&cur);
        if (stamp == (time_t)-1) return 0;
        ptr = localtime(&stamp);
        if (ptr == NULL) return 0;
        cur = *ptr;
        cur.tm_isdst = 0;
        if (!format_tm_date(&cur, start)) return 0;
        cur.tm_mday += 6;
        stamp = mktime(&cur);
        if (stamp == (time_t)-1) return 0;
        ptr = localtime(&stamp);
        if (ptr == NULL) return 0;
        cur = *ptr;
        return format_tm_date(&cur, end);
    }
    if (mode == 3) { /* الشهر الحالي */
        cur.tm_mday = 1;
        if (!format_tm_date(&cur, start)) return 0;
        cur.tm_mday = days_in_month(cur.tm_year + 1900, cur.tm_mon + 1);
        return format_tm_date(&cur, end);
    }
    return 0;
}

void show_tasks(const Task tasks[], int count)
{
    int mode = 0, shown = 0, i;
    char start[11] = "", end[11] = "", date[16] = "";
    Task *list;

    printf("عرض المهام: 1) اليوم  2) هذا الأسبوع (السبت إلى الجمعة)\n");
    printf("             3) هذا الشهر  4) تاريخ محدد  5) جميع المهام\n");
    if (!read_int("اختيارك: ", &mode)) return;

    if (mode >= 1 && mode <= 3) {
        if (!make_period_range(mode, start, end)) {
            printf("تعذر قراءة تاريخ الجهاز.\n");
            return;
        }
    } else if (mode == 4) {
        printf("التاريخ (YYYY-MM-DD): ");
        if (!read_line(date, sizeof date)) { printf("\nأُلغي الإدخال.\n"); return; }
        trim(date);
        if (!valid_date(date)) { printf("التاريخ غير صالح.\n"); return; }
        copy_str(start, sizeof start, date);
        copy_str(end, sizeof end, date);
    } else if (mode != 5) {
        printf("اختيار غير صحيح.\n");
        return;
    }

    list = (Task *)malloc(sizeof(Task) * (count > 0 ? (size_t)count : 1));
    if (list == NULL) { printf("تعذر تخصيص الذاكرة.\n"); return; }

    for (i = 0; i < count; ++i) {
        if (mode != 5 && (strcmp(tasks[i].date, start) < 0 ||
                    strcmp(tasks[i].date, end) > 0)) continue;
        list[shown++] = tasks[i];
    }
    qsort(list, (size_t)shown, sizeof(Task), cmp_task);
    for (i = 0; i < shown; ++i) print_task(&list[i]);
    free(list);

    if (shown == 0) printf("لا توجد مهام مطابقة.\n");
    else printf("عدد المهام: %d\n", shown);
}

void search_tasks_menu(const Task tasks[], int count)
{
    char project[100], keyword[200];
    int results[MAX_TASKS];
    int found, i;

    printf("المشروع (اتركه فارغًا للبحث في الكل): ");
    fflush(stdout);
    read_line(project, sizeof project);
    trim(project);

    printf("كلمة في عنوان المهمة (اتركها فارغة لعرض كل مهام المشروع): ");
    fflush(stdout);
    read_line(keyword, sizeof keyword);
    trim(keyword);

    found = search_tasks(tasks, count, project, keyword, results, MAX_TASKS);
    if (found == 0) { printf("لا نتائج.\n"); return; }
    for (i = 0; i < found; ++i) print_task(&tasks[results[i]]);
    printf("عدد النتائج: %d\n", found);
}

void complete_task(Task tasks[], int count)
{
    int id = 0, i;
    if (!read_int("رقم المهمة (ID): ", &id)) return;
    for (i = 0; i < count; ++i) {
        if (tasks[i].id == id) {
            tasks[i].completed = 1;
            if (save_tasks(tasks, count)) printf("تم تعليم المهمة #%d كمنجزة.\n", id);
            else printf("عُدّلت المهمة #%d في الذاكرة، لكن تعذر حفظ التعديل.\n", id);
            return;
        }
    }
    printf("لا توجد مهمة بهذا الرقم.\n");
}

void edit_task(Task tasks[], int count)
{
    int id, i;
    char buf[1000];
    Task *t = NULL;

    if (!read_int("رقم المهمة (ID): ", &id)) return;
    for (i = 0; i < count; ++i) {
        if (tasks[i].id == id) { t = &tasks[i]; break; }
    }
    if (t == NULL) { printf("لا توجد مهمة بهذا الرقم.\n"); return; }

    printf("اترك الحقل فارغًا للإبقاء على قيمته، واكتب - لتفريغ المشروع أو العنوان.\n");

    printf("المشروع الحالي [%s]، الجديد: ", t->project);
    if (!read_line(buf, sizeof buf)) return;
    trim(buf);
    if (strcmp(buf, "-") == 0) copy_str(t->project, sizeof t->project, "عام");
    else if (buf[0] != '\0') copy_str(t->project, sizeof t->project, buf);

    printf("العنوان الحالي [%s]، الجديد: ", t->title);
    if (!read_line(buf, sizeof buf)) return;
    trim(buf);
    if (strcmp(buf, "-") == 0) {
        printf("لا يمكن ترك عنوان المهمة فارغًا؛ أُبقي العنوان كما هو.\n");
    } else if (buf[0] != '\0') {
        copy_str(t->title, sizeof t->title, buf);
    }

    for (;;) {
        printf("التاريخ الحالي [%s]، الجديد (YYYY-MM-DD أو فارغ): ", t->date);
        if (!read_line(buf, sizeof buf)) return;
        trim(buf);
        if (buf[0] == '\0') break;
        if (valid_date(buf)) { copy_str(t->date, sizeof t->date, buf); break; }
        printf("تاريخ غير صالح؛ تحقق من اليوم والشهر والسنة.\n");
    }

    for (;;) {
        printf("الوقت الحالي [%s]، الجديد (HH:MM أو فارغ): ", t->time);
        if (!read_line(buf, sizeof buf)) return;
        trim(buf);
        if (buf[0] == '\0') break;
        if (valid_time(buf)) { copy_str(t->time, sizeof t->time, buf); break; }
        printf("وقت غير صالح؛ استخدم 00:00 إلى 23:59.\n");
    }

    if (save_tasks(tasks, count)) printf("تم تعديل المهمة #%d.\n", id);
    else printf("تعذر حفظ التعديل في الملف.\n");
}

int export_tasks_sorted(const Task tasks[], int count, const char *filename)
{
    Task *copy;
    size_t flen;
    char *tmp_file;
    FILE *f;
    int i;
    int ok;

    flen = strlen(filename);
    tmp_file = (char *)malloc(flen + 5);
    if (tmp_file == NULL) return 0;
    memcpy(tmp_file, filename, flen);
    memcpy(tmp_file + flen, ".tmp", 5);

    copy = (Task *)malloc(sizeof(Task) * (count > 0 ? (size_t)count : 1));
    if (copy == NULL) {
        free(tmp_file);
        return 0;
    }
    if (count > 0) memcpy(copy, tasks, sizeof(Task) * (size_t)count);
    qsort(copy, (size_t)count, sizeof(Task), cmp_task);

    f = fopen(tmp_file, "w");
    if (f == NULL) {
        free(copy);
        free(tmp_file);
        return 0;
    }

    if (fprintf(f, "ID | DATE | TIME | STATE | PROJECT | TITLE\n") < 0) {
        fclose(f);
        remove(tmp_file);
        free(copy);
        free(tmp_file);
        return 0;
    }
    for (i = 0; i < count; ++i) {
        if (fprintf(f, "%d | %s | %s | %s | %s | %s\n",
                    copy[i].id, copy[i].date, copy[i].time,
                    copy[i].completed ? "DONE" : "OPEN",
                    copy[i].project, copy[i].title) < 0) {
            fclose(f);
            remove(tmp_file);
            free(copy);
            free(tmp_file);
            return 0;
        }
    }
    free(copy);

    if (fclose(f) != 0) {
        remove(tmp_file);
        free(tmp_file);
        return 0;
    }
    ok = replace_file_from_tmp(tmp_file, filename);
    free(tmp_file);
    return ok;
}
