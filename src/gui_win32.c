#define _CRT_SECURE_NO_WARNINGS
#define UNICODE
#define _UNICODE

#include <windows.h>
#include <commctrl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "notes.h"
#include "tasks.h"

/* ---- معرفات عناصر الواجهة ---- */
enum {
    IDC_TAB = 100,

    /* عناصر تبويب الملاحظات */
    IDC_NOTE_FILTER_PROJ = 201,
    IDC_NOTE_FILTER_KEY  = 202,
    IDC_NOTE_SEARCH_BTN  = 203,
    IDC_NOTE_ALL_BTN     = 204,
    IDC_NOTE_LIST        = 205,
    IDC_NOTE_PROJ        = 206,
    IDC_NOTE_TITLE       = 207,
    IDC_NOTE_TEXT        = 208,
    IDC_NOTE_ADD         = 209,
    IDC_NOTE_SAVE        = 210,
    IDC_NOTE_DELETE      = 211,
    IDC_NOTE_CLEAR       = 212,
    IDC_NOTE_LBL_FPROJ   = 213,
    IDC_NOTE_LBL_FKEY    = 214,
    IDC_NOTE_LBL_PROJ    = 215,
    IDC_NOTE_LBL_TITLE   = 216,
    IDC_NOTE_LBL_TEXT    = 217,

    /* عناصر تبويب المهام */
    IDC_TASK_PERIOD      = 301,
    IDC_TASK_FILTER_DATE = 302,
    IDC_TASK_FILTER_PROJ = 303,
    IDC_TASK_FILTER_KEY  = 304,
    IDC_TASK_SEARCH_BTN  = 305,
    IDC_TASK_LIST        = 306,
    IDC_TASK_PROJ        = 307,
    IDC_TASK_TITLE       = 308,
    IDC_TASK_DATE        = 309,
    IDC_TASK_TIME        = 310,
    IDC_TASK_ADD         = 311,
    IDC_TASK_SAVE        = 312,
    IDC_TASK_DONE        = 313,
    IDC_TASK_DELETE      = 314,
    IDC_TASK_EXPORT      = 315,
    IDC_TASK_CLEAR       = 316,
    IDC_TASK_LBL_PERIOD  = 317,
    IDC_TASK_LBL_FDATE   = 318,
    IDC_TASK_LBL_FPROJ   = 319,
    IDC_TASK_LBL_FKEY    = 320,
    IDC_TASK_LBL_PROJ    = 321,
    IDC_TASK_LBL_TITLE   = 322,
    IDC_TASK_LBL_DATE    = 323,
    IDC_TASK_LBL_TIME    = 324
};

/* ---- حالة التطبيق ---- */
static Note g_notes[MAX_NOTES];
static int  g_note_count = 0;
static int  g_selected_note_id = -1;

static Task g_tasks[MAX_TASKS];
static int  g_task_count = 0;
static int  g_selected_task_id = -1;

static HWND  g_hwnd = NULL;
static HWND  g_tab = NULL;
static HFONT g_font = NULL;

/* ---- أدوات التحويل بين UTF-8 و UTF-16 ---- */

static void utf8_to_wide(const char *src, wchar_t *dst, int dst_chars)
{
    if (dst_chars <= 0) return;
    if (src == NULL || src[0] == '\0') {
        dst[0] = L'\0';
        return;
    }
    if (MultiByteToWideChar(CP_UTF8, 0, src, -1, dst, dst_chars) == 0) {
        dst[0] = L'\0';
    }
}

static void wide_to_utf8(const wchar_t *src, char *dst, int dst_bytes)
{
    if (dst_bytes <= 0) return;
    if (src == NULL || src[0] == L'\0') {
        dst[0] = '\0';
        return;
    }
    if (WideCharToMultiByte(CP_UTF8, 0, src, -1, dst, dst_bytes, NULL, NULL) == 0) {
        dst[0] = '\0';
    }
}

static void set_ctrl_utf8(HWND hCtrl, const char *utf8)
{
    size_t len = strlen(utf8);
    int wcap = (int)(len + 4);
    wchar_t *wbuf = (wchar_t *)malloc((size_t)wcap * sizeof(wchar_t));
    if (wbuf == NULL) return;
    utf8_to_wide(utf8, wbuf, wcap);
    SetWindowTextW(hCtrl, wbuf);
    free(wbuf);
}

static void get_ctrl_utf8(HWND hCtrl, char *out, size_t outsz)
{
    int wlen = GetWindowTextLengthW(hCtrl);
    wchar_t *wbuf;
    if (outsz == 0) return;
    if (wlen <= 0) {
        out[0] = '\0';
        return;
    }
    wbuf = (wchar_t *)malloc((size_t)(wlen + 1) * sizeof(wchar_t));
    if (wbuf == NULL) {
        out[0] = '\0';
        return;
    }
    GetWindowTextW(hCtrl, wbuf, wlen + 1);
    wide_to_utf8(wbuf, out, (int)outsz);
    free(wbuf);
}

static void lf_to_crlf(const char *in, char *out, size_t outsz)
{
    size_t i = 0, o = 0;
    if (outsz == 0) return;
    while (in[i] != '\0' && o + 1 < outsz) {
        if (in[i] == '\n') {
            if (o + 2 >= outsz) break;
            out[o++] = '\r';
            out[o++] = '\n';
        } else {
            out[o++] = in[i];
        }
        ++i;
    }
    out[o] = '\0';
}

static void crlf_to_lf(const char *in, char *out, size_t outsz)
{
    size_t i = 0, o = 0;
    if (outsz == 0) return;
    while (in[i] != '\0' && o + 1 < outsz) {
        if (in[i] == '\r' && in[i + 1] == '\n') {
            out[o++] = '\n';
            i += 2;
        } else {
            out[o++] = in[i++];
        }
    }
    out[o] = '\0';
}

static HWND make_ctrl(DWORD ex_style, const wchar_t *cls, const wchar_t *text,
                      DWORD style, int x, int y, int w, int h, int id)
{
    HWND hCtrl = CreateWindowExW(ex_style, cls, text, style | WS_CHILD,
                                 x, y, w, h, g_hwnd,
                                 (HMENU)(INT_PTR)id, GetModuleHandleW(NULL), NULL);
    if (hCtrl != NULL && g_font != NULL) {
        SendMessageW(hCtrl, WM_SETFONT, (WPARAM)g_font, TRUE);
    }
    return hCtrl;
}

static void show_msg(const wchar_t *text, UINT flags)
{
    MessageBoxW(g_hwnd, text, L"المساعد الشخصي", flags);
}

/* ---- التبديل بين تبويبي الملاحظات والمهام ---- */

static void switch_tab(int tab_idx)
{
    int id;
    int show_notes_tab = (tab_idx == 0) ? SW_SHOW : SW_HIDE;
    int show_tasks_tab = (tab_idx == 1) ? SW_SHOW : SW_HIDE;

    for (id = IDC_NOTE_FILTER_PROJ; id <= IDC_NOTE_LBL_TEXT; ++id) {
        HWND h = GetDlgItem(g_hwnd, id);
        if (h != NULL) ShowWindow(h, show_notes_tab);
    }
    for (id = IDC_TASK_PERIOD; id <= IDC_TASK_LBL_TIME; ++id) {
        HWND h = GetDlgItem(g_hwnd, id);
        if (h != NULL) ShowWindow(h, show_tasks_tab);
    }
}

/* ---- منطق تبويب الملاحظات ---- */

static Note *find_note_by_id(int id)
{
    int i;
    for (i = 0; i < g_note_count; ++i) {
        if (g_notes[i].id == id) return &g_notes[i];
    }
    return NULL;
}

static int gui_next_note_id(void)
{
    int mx = 0, i;
    for (i = 0; i < g_note_count; ++i) {
        if (g_notes[i].id > mx) mx = g_notes[i].id;
    }
    return mx + 1;
}

static void clear_note_editor(void)
{
    g_selected_note_id = -1;
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_NOTE_PROJ), L"");
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_NOTE_TITLE), L"");
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_NOTE_TEXT), L"");
    SendMessageW(GetDlgItem(g_hwnd, IDC_NOTE_LIST), LB_SETCURSEL, (WPARAM)-1, 0);
}

static void refresh_notes_list(void)
{
    char proj[100], key[200];
    int results[MAX_NOTES];
    int found, i;
    HWND hList = GetDlgItem(g_hwnd, IDC_NOTE_LIST);

    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_FILTER_PROJ), proj, sizeof proj);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_FILTER_KEY), key, sizeof key);
    trim(proj);
    trim(key);

    found = search_notes(g_notes, g_note_count, proj, key, results, MAX_NOTES);
    SendMessageW(hList, LB_RESETCONTENT, 0, 0);

    for (i = 0; i < found; ++i) {
        const Note *n = &g_notes[results[i]];
        char line[360];
        wchar_t wline[360];
        int pos;

        snprintf(line, sizeof line, "[#%d] %s | %s",
                 n->id, n->project, n->title[0] ? n->title : "(بدون عنوان)");
        utf8_to_wide(line, wline, (int)(sizeof wline / sizeof wline[0]));
        pos = (int)SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)wline);
        if (pos != LB_ERR && pos != LB_ERRSPACE) {
            SendMessageW(hList, LB_SETITEMDATA, (WPARAM)pos, (LPARAM)n->id);
        }
    }
}

static void on_note_select(void)
{
    HWND hList = GetDlgItem(g_hwnd, IDC_NOTE_LIST);
    int sel = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
    int id;
    Note *n;
    char crlf[NOTE_TEXT_CAP];

    if (sel == LB_ERR) return;
    id = (int)SendMessageW(hList, LB_GETITEMDATA, (WPARAM)sel, 0);
    n = find_note_by_id(id);
    if (n == NULL) return;

    g_selected_note_id = id;
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_PROJ), n->project);
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_TITLE), n->title);
    lf_to_crlf(n->text, crlf, sizeof crlf);
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_TEXT), crlf);
}

static void on_note_add(void)
{
    Note n;
    char raw_text[NOTE_TEXT_CAP];

    if (g_note_count >= MAX_NOTES) {
        show_msg(L"امتلأت قائمة الملاحظات.", MB_OK | MB_ICONWARNING);
        return;
    }

    memset(&n, 0, sizeof n);
    n.id = gui_next_note_id();
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_PROJ), n.project, sizeof n.project);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_TITLE), n.title, sizeof n.title);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_TEXT), raw_text, sizeof raw_text);
    crlf_to_lf(raw_text, n.text, sizeof n.text);

    trim(n.project);
    trim(n.title);

    if (n.title[0] == '\0' && n.text[0] == '\0') {
        show_msg(L"لا يمكن حفظ ملاحظة فارغة العنوان والنص.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (n.project[0] == '\0') copy_str(n.project, sizeof n.project, "عام");

    g_notes[g_note_count++] = n;
    if (!save_notes(g_notes, g_note_count)) {
        show_msg(L"أُضيفت الملاحظة في الذاكرة، لكن تعذر حفظ الملف.", MB_OK | MB_ICONWARNING);
    }
    refresh_notes_list();
    clear_note_editor();
}

static void on_note_save(void)
{
    Note *n;
    char proj[100], title[200], raw_text[NOTE_TEXT_CAP], text[NOTE_TEXT_CAP];

    if (g_selected_note_id < 0) {
        show_msg(L"اختر ملاحظة من القائمة أولًا لتعديلها.", MB_OK | MB_ICONINFORMATION);
        return;
    }
    n = find_note_by_id(g_selected_note_id);
    if (n == NULL) return;

    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_PROJ), proj, sizeof proj);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_TITLE), title, sizeof title);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_NOTE_TEXT), raw_text, sizeof raw_text);
    crlf_to_lf(raw_text, text, sizeof text);

    trim(proj);
    trim(title);
    if (title[0] == '\0' && text[0] == '\0') {
        show_msg(L"لا يمكن ترك العنوان والنص فارغين.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (proj[0] == '\0') copy_str(proj, sizeof proj, "عام");

    copy_str(n->project, sizeof n->project, proj);
    copy_str(n->title, sizeof n->title, title);
    copy_str(n->text, sizeof n->text, text);

    if (!save_notes(g_notes, g_note_count)) {
        show_msg(L"تعذر حفظ التعديل في الملف.", MB_OK | MB_ICONERROR);
        return;
    }
    refresh_notes_list();
    show_msg(L"تم حفظ تعديل الملاحظة.", MB_OK | MB_ICONINFORMATION);
}

static void on_note_delete(void)
{
    int i, j;
    if (g_selected_note_id < 0) {
        show_msg(L"اختر ملاحظة من القائمة أولًا لحذفها.", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(g_hwnd, L"هل تريد حذف هذه الملاحظة؟", L"تأكيد الحذف",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    for (i = 0; i < g_note_count; ++i) {
        if (g_notes[i].id == g_selected_note_id) {
            for (j = i; j < g_note_count - 1; ++j) g_notes[j] = g_notes[j + 1];
            --g_note_count;
            save_notes(g_notes, g_note_count);
            refresh_notes_list();
            clear_note_editor();
            return;
        }
    }
}

/* ---- منطق تبويب المهام ---- */

static Task *find_task_by_id(int id)
{
    int i;
    for (i = 0; i < g_task_count; ++i) {
        if (g_tasks[i].id == id) return &g_tasks[i];
    }
    return NULL;
}

static int gui_next_task_id(void)
{
    int mx = 0, i;
    for (i = 0; i < g_task_count; ++i) {
        if (g_tasks[i].id > mx) mx = g_tasks[i].id;
    }
    return mx + 1;
}

static void clear_task_editor(void)
{
    g_selected_task_id = -1;
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_TASK_PROJ), L"");
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_TASK_TITLE), L"");
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_TASK_DATE), L"");
    SetWindowTextW(GetDlgItem(g_hwnd, IDC_TASK_TIME), L"");
    SendMessageW(GetDlgItem(g_hwnd, IDC_TASK_LIST), LB_SETCURSEL, (WPARAM)-1, 0);
}

static void refresh_tasks_list(void)
{
    int period_sel = (int)SendMessageW(GetDlgItem(g_hwnd, IDC_TASK_PERIOD), CB_GETCURSEL, 0, 0);
    char fdate[32], fproj[100], fkey[200];
    char start[11] = "", end[11] = "";
    int results[MAX_TASKS];
    int found, shown = 0, i;
    Task *sorted;
    HWND hList = GetDlgItem(g_hwnd, IDC_TASK_LIST);

    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_FILTER_DATE), fdate, sizeof fdate);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_FILTER_PROJ), fproj, sizeof fproj);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_FILTER_KEY), fkey, sizeof fkey);
    trim(fdate);
    trim(fproj);
    trim(fkey);

    /* period_sel: 0=الكل, 1=اليوم, 2=الأسبوع, 3=الشهر, 4=تاريخ محدد */
    if (period_sel >= 1 && period_sel <= 3) {
        if (!make_period_range(period_sel, start, end)) {
            show_msg(L"تعذر قراءة تاريخ الجهاز.", MB_OK | MB_ICONERROR);
            return;
        }
    } else if (period_sel == 4) {
        if (!valid_date(fdate)) {
            show_msg(L"أدخل تاريخًا صحيحًا بصيغة YYYY-MM-DD في حقل التاريخ.", MB_OK | MB_ICONWARNING);
            return;
        }
        copy_str(start, sizeof start, fdate);
        copy_str(end, sizeof end, fdate);
    }

    found = search_tasks(g_tasks, g_task_count, fproj, fkey, results, MAX_TASKS);
    sorted = (Task *)malloc(sizeof(Task) * (found > 0 ? (size_t)found : 1));
    if (sorted == NULL) return;

    for (i = 0; i < found; ++i) {
        const Task *t = &g_tasks[results[i]];
        if (period_sel >= 1 && period_sel <= 4) {
            if (strcmp(t->date, start) < 0 || strcmp(t->date, end) > 0) continue;
        }
        sorted[shown++] = *t;
    }
    qsort(sorted, (size_t)shown, sizeof(Task), cmp_task);

    SendMessageW(hList, LB_RESETCONTENT, 0, 0);
    for (i = 0; i < shown; ++i) {
        char line[400];
        wchar_t wline[400];
        int pos;

        snprintf(line, sizeof line, "[#%d] %s %s %s | %s | %s",
                 sorted[i].id, sorted[i].date, sorted[i].time,
                 sorted[i].completed ? "[تم]" : "[مفتوحة]",
                 sorted[i].project, sorted[i].title);
        utf8_to_wide(line, wline, (int)(sizeof wline / sizeof wline[0]));
        pos = (int)SendMessageW(hList, LB_ADDSTRING, 0, (LPARAM)wline);
        if (pos != LB_ERR && pos != LB_ERRSPACE) {
            SendMessageW(hList, LB_SETITEMDATA, (WPARAM)pos, (LPARAM)sorted[i].id);
        }
    }
    free(sorted);
}

static void on_task_select(void)
{
    HWND hList = GetDlgItem(g_hwnd, IDC_TASK_LIST);
    int sel = (int)SendMessageW(hList, LB_GETCURSEL, 0, 0);
    int id;
    Task *t;

    if (sel == LB_ERR) return;
    id = (int)SendMessageW(hList, LB_GETITEMDATA, (WPARAM)sel, 0);
    t = find_task_by_id(id);
    if (t == NULL) return;

    g_selected_task_id = id;
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_PROJ), t->project);
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_TITLE), t->title);
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_DATE), t->date);
    set_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_TIME), t->time);
}

static void on_task_add(void)
{
    Task t;
    char dbuf[32], tbuf[32];

    if (g_task_count >= MAX_TASKS) {
        show_msg(L"امتلأت قائمة المهام.", MB_OK | MB_ICONWARNING);
        return;
    }
    memset(&t, 0, sizeof t);
    t.id = gui_next_task_id();

    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_PROJ), t.project, sizeof t.project);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_TITLE), t.title, sizeof t.title);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_DATE), dbuf, sizeof dbuf);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_TIME), tbuf, sizeof tbuf);

    trim(t.project);
    trim(t.title);
    trim(dbuf);
    trim(tbuf);

    if (t.title[0] == '\0') {
        show_msg(L"أدخل عنوان المهمة.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!valid_date(dbuf)) {
        show_msg(L"التاريخ غير صالح. استخدم الصيغة YYYY-MM-DD.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!valid_time(tbuf)) {
        show_msg(L"الوقت غير صالح. استخدم الصيغة HH:MM (00:00 إلى 23:59).", MB_OK | MB_ICONWARNING);
        return;
    }
    if (t.project[0] == '\0') copy_str(t.project, sizeof t.project, "عام");

    copy_str(t.date, sizeof t.date, dbuf);
    copy_str(t.time, sizeof t.time, tbuf);

    g_tasks[g_task_count++] = t;
    if (!save_tasks(g_tasks, g_task_count)) {
        show_msg(L"أُضيفت المهمة في الذاكرة، لكن تعذر حفظ الملف.", MB_OK | MB_ICONWARNING);
    }
    refresh_tasks_list();
    clear_task_editor();
}

static void on_task_save(void)
{
    Task *t;
    char proj[100], title[200], dbuf[32], tbuf[32];

    if (g_selected_task_id < 0) {
        show_msg(L"اختر مهمة من القائمة أولًا لتعديلها.", MB_OK | MB_ICONINFORMATION);
        return;
    }
    t = find_task_by_id(g_selected_task_id);
    if (t == NULL) return;

    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_PROJ), proj, sizeof proj);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_TITLE), title, sizeof title);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_DATE), dbuf, sizeof dbuf);
    get_ctrl_utf8(GetDlgItem(g_hwnd, IDC_TASK_TIME), tbuf, sizeof tbuf);

    trim(proj);
    trim(title);
    trim(dbuf);
    trim(tbuf);

    if (title[0] == '\0') {
        show_msg(L"لا يمكن ترك عنوان المهمة فارغًا.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!valid_date(dbuf)) {
        show_msg(L"التاريخ غير صالح. استخدم YYYY-MM-DD.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (!valid_time(tbuf)) {
        show_msg(L"الوقت غير صالح. استخدم HH:MM.", MB_OK | MB_ICONWARNING);
        return;
    }
    if (proj[0] == '\0') copy_str(proj, sizeof proj, "عام");

    copy_str(t->project, sizeof t->project, proj);
    copy_str(t->title, sizeof t->title, title);
    copy_str(t->date, sizeof t->date, dbuf);
    copy_str(t->time, sizeof t->time, tbuf);

    if (!save_tasks(g_tasks, g_task_count)) {
        show_msg(L"تعذر حفظ التعديل في الملف.", MB_OK | MB_ICONERROR);
        return;
    }
    refresh_tasks_list();
    show_msg(L"تم حفظ تعديل المهمة.", MB_OK | MB_ICONINFORMATION);
}

static void on_task_done(void)
{
    Task *t;
    if (g_selected_task_id < 0) {
        show_msg(L"اختر مهمة من القائمة أولًا.", MB_OK | MB_ICONINFORMATION);
        return;
    }
    t = find_task_by_id(g_selected_task_id);
    if (t == NULL) return;
    t->completed = 1;
    save_tasks(g_tasks, g_task_count);
    refresh_tasks_list();
}

static void on_task_delete(void)
{
    int i, j;
    if (g_selected_task_id < 0) {
        show_msg(L"اختر مهمة من القائمة أولًا لحذفها.", MB_OK | MB_ICONINFORMATION);
        return;
    }
    if (MessageBoxW(g_hwnd, L"هل تريد حذف هذه المهمة؟", L"تأكيد الحذف",
                    MB_YESNO | MB_ICONQUESTION) != IDYES) {
        return;
    }
    for (i = 0; i < g_task_count; ++i) {
        if (g_tasks[i].id == g_selected_task_id) {
            for (j = i; j < g_task_count - 1; ++j) g_tasks[j] = g_tasks[j + 1];
            --g_task_count;
            save_tasks(g_tasks, g_task_count);
            refresh_tasks_list();
            clear_task_editor();
            return;
        }
    }
}

static void on_task_export(void)
{
    if (export_tasks_sorted(g_tasks, g_task_count, EXPORT_FILE)) {
        show_msg(L"تم تصدير المهام مرتبة إلى الملف tasks_export.txt", MB_OK | MB_ICONINFORMATION);
    } else {
        show_msg(L"فشل تصدير المهام.", MB_OK | MB_ICONERROR);
    }
}

/* ---- إنشاء عناصر النافذة ---- */

static void create_ui(HWND hwnd)
{
    TCITEMW tie;
    HWND hPeriod;

    g_hwnd = hwnd;
    g_font = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");

    g_tab = CreateWindowExW(0, WC_TABCONTROLW, L"",
                            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS,
                            12, 10, 880, 560, hwnd,
                            (HMENU)(INT_PTR)IDC_TAB, GetModuleHandleW(NULL), NULL);
    SendMessageW(g_tab, WM_SETFONT, (WPARAM)g_font, TRUE);

    tie.mask = TCIF_TEXT;
    tie.pszText = L"الملاحظات";
    SendMessageW(g_tab, TCM_INSERTITEMW, 0, (LPARAM)&tie);
    tie.pszText = L"المهام";
    SendMessageW(g_tab, TCM_INSERTITEMW, 1, (LPARAM)&tie);

    /* ---- تبويب الملاحظات ---- */
    make_ctrl(0, L"STATIC", L"المشروع:", WS_VISIBLE, 28, 56, 65, 24, IDC_NOTE_LBL_FPROJ);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | ES_AUTOHSCROLL, 98, 54, 180, 26, IDC_NOTE_FILTER_PROJ);
    make_ctrl(0, L"STATIC", L"بحث:", WS_VISIBLE, 294, 56, 45, 24, IDC_NOTE_LBL_FKEY);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | ES_AUTOHSCROLL, 344, 54, 240, 26, IDC_NOTE_FILTER_KEY);
    make_ctrl(0, L"BUTTON", L"بحث", WS_VISIBLE | BS_PUSHBUTTON, 600, 53, 85, 28, IDC_NOTE_SEARCH_BTN);
    make_ctrl(0, L"BUTTON", L"عرض الكل", WS_VISIBLE | BS_PUSHBUTTON, 695, 53, 95, 28, IDC_NOTE_ALL_BTN);

    make_ctrl(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
              WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
              28, 92, 845, 190, IDC_NOTE_LIST);

    make_ctrl(0, L"STATIC", L"المشروع:", WS_VISIBLE, 28, 298, 65, 24, IDC_NOTE_LBL_PROJ);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | ES_AUTOHSCROLL, 98, 296, 220, 26, IDC_NOTE_PROJ);
    make_ctrl(0, L"STATIC", L"العنوان:", WS_VISIBLE, 336, 298, 60, 24, IDC_NOTE_LBL_TITLE);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", WS_VISIBLE | ES_AUTOHSCROLL, 402, 296, 471, 26, IDC_NOTE_TITLE);

    make_ctrl(0, L"STATIC", L"النص:", WS_VISIBLE, 28, 336, 65, 24, IDC_NOTE_LBL_TEXT);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"",
              WS_VISIBLE | ES_MULTILINE | ES_AUTOVSCROLL | WS_VSCROLL | ES_WANTRETURN,
              98, 334, 775, 170, IDC_NOTE_TEXT);

    make_ctrl(0, L"BUTTON", L"إضافة جديدة", WS_VISIBLE | BS_PUSHBUTTON, 98, 518, 120, 32, IDC_NOTE_ADD);
    make_ctrl(0, L"BUTTON", L"حفظ التعديل", WS_VISIBLE | BS_PUSHBUTTON, 228, 518, 120, 32, IDC_NOTE_SAVE);
    make_ctrl(0, L"BUTTON", L"حذف", WS_VISIBLE | BS_PUSHBUTTON, 358, 518, 100, 32, IDC_NOTE_DELETE);
    make_ctrl(0, L"BUTTON", L"تفريغ الحقول", WS_VISIBLE | BS_PUSHBUTTON, 468, 518, 120, 32, IDC_NOTE_CLEAR);

    /* ---- تبويب المهام ---- */
    make_ctrl(0, L"STATIC", L"الفترة:", 0, 28, 56, 50, 24, IDC_TASK_LBL_PERIOD);
    hPeriod = make_ctrl(0, L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL,
                        82, 53, 185, 180, IDC_TASK_PERIOD);
    SendMessageW(hPeriod, CB_ADDSTRING, 0, (LPARAM)L"جميع المهام");
    SendMessageW(hPeriod, CB_ADDSTRING, 0, (LPARAM)L"اليوم");
    SendMessageW(hPeriod, CB_ADDSTRING, 0, (LPARAM)L"هذا الأسبوع (السبت - الجمعة)");
    SendMessageW(hPeriod, CB_ADDSTRING, 0, (LPARAM)L"هذا الشهر");
    SendMessageW(hPeriod, CB_ADDSTRING, 0, (LPARAM)L"تاريخ محدد");
    SendMessageW(hPeriod, CB_SETCURSEL, 0, 0);

    make_ctrl(0, L"STATIC", L"تاريخ:", 0, 276, 56, 45, 24, IDC_TASK_LBL_FDATE);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 324, 54, 105, 26, IDC_TASK_FILTER_DATE);

    make_ctrl(0, L"STATIC", L"المشروع:", 0, 438, 56, 62, 24, IDC_TASK_LBL_FPROJ);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 504, 54, 115, 26, IDC_TASK_FILTER_PROJ);

    make_ctrl(0, L"STATIC", L"بحث:", 0, 626, 56, 40, 24, IDC_TASK_LBL_FKEY);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 668, 54, 115, 26, IDC_TASK_FILTER_KEY);

    make_ctrl(0, L"BUTTON", L"تطبيق", BS_PUSHBUTTON, 792, 53, 81, 28, IDC_TASK_SEARCH_BTN);

    make_ctrl(WS_EX_CLIENTEDGE, L"LISTBOX", L"",
              WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
              28, 92, 845, 240, IDC_TASK_LIST);

    make_ctrl(0, L"STATIC", L"المشروع:", 0, 28, 352, 65, 24, IDC_TASK_LBL_PROJ);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 98, 350, 220, 26, IDC_TASK_PROJ);
    make_ctrl(0, L"STATIC", L"العنوان:", 0, 336, 352, 60, 24, IDC_TASK_LBL_TITLE);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 402, 350, 471, 26, IDC_TASK_TITLE);

    make_ctrl(0, L"STATIC", L"التاريخ (YYYY-MM-DD):", 0, 28, 394, 165, 24, IDC_TASK_LBL_DATE);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 198, 392, 150, 26, IDC_TASK_DATE);
    make_ctrl(0, L"STATIC", L"الوقت (HH:MM):", 0, 370, 394, 120, 24, IDC_TASK_LBL_TIME);
    make_ctrl(WS_EX_CLIENTEDGE, L"EDIT", L"", ES_AUTOHSCROLL, 496, 392, 110, 26, IDC_TASK_TIME);

    make_ctrl(0, L"BUTTON", L"إضافة مهمة", BS_PUSHBUTTON, 28, 450, 120, 32, IDC_TASK_ADD);
    make_ctrl(0, L"BUTTON", L"حفظ التعديل", BS_PUSHBUTTON, 158, 450, 120, 32, IDC_TASK_SAVE);
    make_ctrl(0, L"BUTTON", L"تعليم كمنجزة", BS_PUSHBUTTON, 288, 450, 130, 32, IDC_TASK_DONE);
    make_ctrl(0, L"BUTTON", L"حذف", BS_PUSHBUTTON, 428, 450, 95, 32, IDC_TASK_DELETE);
    make_ctrl(0, L"BUTTON", L"تصدير المهام", BS_PUSHBUTTON, 533, 450, 130, 32, IDC_TASK_EXPORT);
    make_ctrl(0, L"BUTTON", L"تفريغ الحقول", BS_PUSHBUTTON, 673, 450, 120, 32, IDC_TASK_CLEAR);

    switch_tab(0);
    refresh_notes_list();
    refresh_tasks_list();
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_CREATE:
        create_ui(hwnd);
        return 0;

    case WM_NOTIFY: {
        LPNMHDR nm = (LPNMHDR)lParam;
        if (nm->idFrom == IDC_TAB && nm->code == TCN_SELCHANGE) {
            int idx = (int)SendMessageW(g_tab, TCM_GETCURSEL, 0, 0);
            switch_tab(idx);
        }
        return 0;
    }

    case WM_COMMAND: {
        int id = LOWORD(wParam);
        int code = HIWORD(wParam);

        if (id == IDC_NOTE_LIST && code == LBN_SELCHANGE) { on_note_select(); return 0; }
        if (id == IDC_TASK_LIST && code == LBN_SELCHANGE) { on_task_select(); return 0; }

        if (id == IDC_NOTE_SEARCH_BTN) { refresh_notes_list(); return 0; }
        if (id == IDC_NOTE_ALL_BTN) {
            SetWindowTextW(GetDlgItem(g_hwnd, IDC_NOTE_FILTER_PROJ), L"");
            SetWindowTextW(GetDlgItem(g_hwnd, IDC_NOTE_FILTER_KEY), L"");
            refresh_notes_list();
            return 0;
        }
        if (id == IDC_NOTE_ADD)    { on_note_add(); return 0; }
        if (id == IDC_NOTE_SAVE)   { on_note_save(); return 0; }
        if (id == IDC_NOTE_DELETE) { on_note_delete(); return 0; }
        if (id == IDC_NOTE_CLEAR)  { clear_note_editor(); return 0; }

        if (id == IDC_TASK_SEARCH_BTN) { refresh_tasks_list(); return 0; }
        if (id == IDC_TASK_PERIOD && code == CBN_SELCHANGE) {
            int sel = (int)SendMessageW(GetDlgItem(g_hwnd, IDC_TASK_PERIOD), CB_GETCURSEL, 0, 0);
            if (sel != 4) refresh_tasks_list();
            return 0;
        }
        if (id == IDC_TASK_ADD)    { on_task_add(); return 0; }
        if (id == IDC_TASK_SAVE)   { on_task_save(); return 0; }
        if (id == IDC_TASK_DONE)   { on_task_done(); return 0; }
        if (id == IDC_TASK_DELETE) { on_task_delete(); return 0; }
        if (id == IDC_TASK_EXPORT) { on_task_export(); return 0; }
        if (id == IDC_TASK_CLEAR)  { clear_task_editor(); return 0; }
        break;
    }

    case WM_CLOSE:
        save_notes(g_notes, g_note_count);
        save_tasks(g_tasks, g_task_count);
        DestroyWindow(hwnd);
        return 0;

    case WM_DESTROY:
        if (g_font != NULL) DeleteObject(g_font);
        PostQuitMessage(0);
        return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    INITCOMMONCONTROLSEX icc;
    WNDCLASSEXW wc;
    HWND hwnd;
    MSG msg;

    (void)hPrevInstance;
    (void)lpCmdLine;

    g_note_count = load_notes(g_notes, MAX_NOTES);
    g_task_count = load_tasks(g_tasks, MAX_TASKS);

    icc.dwSize = sizeof icc;
    icc.dwICC = ICC_TAB_CLASSES;
    InitCommonControlsEx(&icc);

    memset(&wc, 0, sizeof wc);
    wc.cbSize = sizeof wc;
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"PersonalAssistantWin32";

    if (!RegisterClassExW(&wc)) return 1;

    hwnd = CreateWindowExW(WS_EX_LAYOUTRTL,
                           L"PersonalAssistantWin32",
                           L"المساعد الشخصي",
                           WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
                           CW_USEDEFAULT, CW_USEDEFAULT, 920, 620,
                           NULL, NULL, hInstance, NULL);
    if (hwnd == NULL) return 1;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
