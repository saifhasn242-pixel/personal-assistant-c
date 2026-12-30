#ifndef NOTES_H
#define NOTES_H

#define MAX_NOTES            500
#define NOTE_TEXT_CAP        20000 /* bytes, including the final \0 */
#define NOTE_RECORD_LINE_CAP (NOTE_TEXT_CAP * 2 + 10000)
#define NOTES_FILE           "notes.txt"

typedef struct {
    int  id;
    char project[100];
    char title[200];
    char text[NOTE_TEXT_CAP];
} Note;

/* دوال النواة (التحميل والحفظ والبحث) */
int load_notes(Note notes[], int max_notes);
int save_notes(const Note notes[], int count);
int search_notes(const Note notes[], int count,
                 const char project[], const char keyword[],
                 int results[], int max_results);

/* عمليات القائمة التفاعلية */
void add_note(Note notes[], int *count);
void edit_note(Note notes[], int count);
void show_notes(const Note notes[], int count);
void search_notes_menu(const Note notes[], int count);

#endif /* NOTES_H */
