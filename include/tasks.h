#ifndef TASKS_H
#define TASKS_H

#define MAX_TASKS   500
#define TASKS_FILE  "tasks.txt"
#define EXPORT_FILE "tasks_export.txt"

typedef struct {
    int  id;
    char project[100];
    char title[200];
    char date[11];   /* YYYY-MM-DD */
    char time[6];    /* HH:MM      */
    int  completed;
} Task;

/* دوال النواة (التحميل والحفظ والبحث والتصدير) */
int load_tasks(Task tasks[], int max_tasks);
int save_tasks(const Task tasks[], int count);
int search_tasks(const Task tasks[], int count,
                 const char project[], const char keyword[],
                 int results[], int max_results);
int export_tasks_sorted(const Task tasks[], int count, const char *filename);
int valid_date(const char *s);
int valid_time(const char *s);
int make_period_range(int mode, char start[11], char end[11]);
int cmp_task(const void *a, const void *b);

/* عمليات القائمة التفاعلية */
void add_task(Task tasks[], int *count);
void show_tasks(const Task tasks[], int count);
void search_tasks_menu(const Task tasks[], int count);
void complete_task(Task tasks[], int count);
void edit_task(Task tasks[], int count);

#endif /* TASKS_H */
