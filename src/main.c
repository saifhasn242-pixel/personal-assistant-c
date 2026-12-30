/* ====
   المساعد الشخصي — النسخة الأولى (مراجعة 2)
   ملاحظات ومهام مرتبطة بمشاريع، حفظ في ملفات، بحث، وتصدير.
   الأسبوع يبدأ يوم السبت، ولا يوجد توقيت صيفي.
   ==== */

#include "common.h"
#include "notes.h"
#include "tasks.h"

#include <stdio.h>

static void delete_record(Note notes[], int *note_count,
                          Task tasks[], int *task_count)
{
    int kind = 0, id = 0, i, j;

    if (!read_int("1) ملاحظة   2) مهمة : ", &kind)) return;
    if (!read_int("رقم السجل (ID): ", &id)) return;

    if (kind == 1) {
        for (i = 0; i < *note_count; ++i) {
            if (notes[i].id == id) {
                for (j = i; j < *note_count - 1; ++j) notes[j] = notes[j + 1];
                --(*note_count);
                if (save_notes(notes, *note_count)) printf("تم حذف الملاحظة #%d.\n", id);
                else printf("حُذفت الملاحظة #%d من الذاكرة، لكن تعذر حفظ الملف.\n", id);
                return;
            }
        }
        printf("لا توجد ملاحظة بهذا الرقم.\n");
    } else if (kind == 2) {
        for (i = 0; i < *task_count; ++i) {
            if (tasks[i].id == id) {
                for (j = i; j < *task_count - 1; ++j) tasks[j] = tasks[j + 1];
                --(*task_count);
                if (save_tasks(tasks, *task_count)) printf("تم حذف المهمة #%d.\n", id);
                else printf("حُذفت المهمة #%d من الذاكرة، لكن تعذر حفظ الملف.\n", id);
                return;
            }
        }
        printf("لا توجد مهمة بهذا الرقم.\n");
    } else {
        printf("اختيار غير صحيح.\n");
    }
}

static void print_menu(void)
{
    printf("\n==== المساعد الشخصي ====\n");
    printf("1) إضافة ملاحظة\n");
    printf("2) عرض الملاحظات\n");
    printf("3) البحث في الملاحظات\n");
    printf("4) إضافة مهمة\n");
    printf("5) عرض المهام (اليوم/الأسبوع/الشهر/تاريخ محدد)\n");
    printf("6) البحث في المهام\n");
    printf("7) تعديل ملاحظة\n");
    printf("8) تعديل مهمة\n");
    printf("9) تعليم مهمة كمنجزة\n");
    printf("10) حذف ملاحظة أو مهمة\n");
    printf("11) تصدير المهام إلى ملف\n");
    printf("0) خروج\n");
    printf("اختيارك: ");
    fflush(stdout);
}

int main(void)
{
    static Note notes[MAX_NOTES];
    static Task tasks[MAX_TASKS];
    int note_count, task_count, choice;

    note_count = load_notes(notes, MAX_NOTES);
    task_count = load_tasks(tasks, MAX_TASKS);
    printf("تم تحميل %d ملاحظة و%d مهمة.\n", note_count, task_count);

    for (;;) {
        print_menu();
        for (;;) {
            int read_status = read_int("", &choice);

            if (read_status) break;
            if (feof(stdin) || ferror(stdin)) {
                int saved_notes = save_notes(notes, note_count);
                int saved_tasks = save_tasks(tasks, task_count);
                if (saved_notes && saved_tasks)
                    printf("\nنهاية الإدخال. تم الحفظ والخروج.\n");
                else
                    printf("\nنهاية الإدخال. تعذر حفظ بعض البيانات قبل الخروج.\n");
                return (saved_notes && saved_tasks) ? 0 : 1;
            }
            printf("أدخل رقمًا من القائمة: ");
            fflush(stdout);
        }

        switch (choice) {
        case 1:
            add_note(notes, &note_count);
            wait_enter();
            break;
        case 2:
            show_notes(notes, note_count);
            wait_enter();
            break;
        case 3:
            search_notes_menu(notes, note_count);
            wait_enter();
            break;
        case 4:
            add_task(tasks, &task_count);
            wait_enter();
            break;
        case 5:
            show_tasks(tasks, task_count);
            wait_enter();
            break;
        case 6:
            search_tasks_menu(tasks, task_count);
            wait_enter();
            break;
        case 7:
            edit_note(notes, note_count);
            wait_enter();
            break;
        case 8:
            edit_task(tasks, task_count);
            wait_enter();
            break;
        case 9:
            complete_task(tasks, task_count);
            wait_enter();
            break;
        case 10:
            delete_record(notes, &note_count, tasks, &task_count);
            wait_enter();
            break;
        case 11:
            if (export_tasks_sorted(tasks, task_count, EXPORT_FILE))
                printf("تم التصدير إلى %s\n", EXPORT_FILE);
            else
                printf("فشل التصدير.\n");
            wait_enter();
            break;
        case 0: {
            int saved_notes = save_notes(notes, note_count);
            int saved_tasks = save_tasks(tasks, task_count);
            if (saved_notes && saved_tasks)
                printf("تم الحفظ. إلى اللقاء.\n");
            else
                printf("تعذر حفظ بعض البيانات. إلى اللقاء.\n");
            return (saved_notes && saved_tasks) ? 0 : 1;
        }
        default:
            printf("اختيار غير معروف.\n");
            break;
        }
    }
}
