#define _GNU_SOURCE

#include <gtk/gtk.h>
#include <unicode/ucal.h>
#include <dlfcn.h>
#include <stdio.h>

typedef GDateTime *(*GetCellDateFunc)(gpointer);

static GetCellDateFunc get_cell_date = NULL;

static const char *months[] = {
    "فروردین", "اردیبهشت", "خرداد",
    "تیر", "مرداد", "شهریور",
    "مهر", "آبان", "آذر",
    "دی", "بهمن", "اسفند"
};

static const char *digits[] = {
    "۰", "۱", "۲", "۳", "۴",
    "۵", "۶", "۷", "۸", "۹"
};

static UCalendar *persian_calendar = NULL;

static gchar *format_jalali(GDateTime *date)
{
    UErrorCode status = U_ZERO_ERROR;

    /*
     * Preserve the civil date independently of
     * the user's local timezone.
     */
    GDateTime *utc_date = g_date_time_new_utc(
        g_date_time_get_year(date),
        g_date_time_get_month(date),
        g_date_time_get_day_of_month(date),
        12, 0, 0
    );

    if (!utc_date)
        return NULL;

    UDate millis =
        (UDate)g_date_time_to_unix(utc_date) * 1000.0;

    g_date_time_unref(utc_date);

    ucal_setMillis(persian_calendar, millis, &status);

    int month = ucal_get(
        persian_calendar, UCAL_MONTH, &status
    );

    int day = ucal_get(
        persian_calendar, UCAL_DATE, &status
    );

    if (U_FAILURE(status) ||
        month < 0 || month > 11 ||
        day < 1 || day > 31)
        return NULL;

    if (day < 10)
        return g_strdup_printf(
            "%s %s",
            digits[day],
            months[month]
        );

    return g_strdup_printf(
        "%s%s %s",
        digits[day / 10],
        digits[day % 10],
        months[month]
    );
}

static GtkWidget *find_header(GtkWidget *widget)
{
    if (GTK_IS_BOX(widget)) {
        GtkWidget *first =
            gtk_widget_get_first_child(widget);

        if (first && GTK_IS_LABEL(first))
            return widget;
    }

    for (GtkWidget *child =
             gtk_widget_get_first_child(widget);
         child;
         child = gtk_widget_get_next_sibling(child)) {

        GtkWidget *result = find_header(child);

        if (result)
            return result;
    }

    return NULL;
}

static void update_cell(GtkWidget *cell)
{
    GDateTime *date = get_cell_date(cell);

    if (!date)
        return;

    GtkWidget *header = find_header(cell);

    if (!header)
        return;

    GtkWidget *label = NULL;

    for (GtkWidget *child =
             gtk_widget_get_first_child(header);
         child;
         child = gtk_widget_get_next_sibling(child)) {

        if (gtk_widget_has_css_class(
                child, "jalali-addon-date")) {
            label = child;
            break;
        }
    }

    guint date_key =
        g_date_time_get_year(date) * 10000 +
        g_date_time_get_month(date) * 100 +
        g_date_time_get_day_of_month(date);

    if (label &&
        GPOINTER_TO_UINT(g_object_get_data(
            G_OBJECT(label), "jalali-date-key"
        )) == date_key)
        return;

    gchar *text = format_jalali(date);

    if (!text)
        return;

    if (!label) {
        label = gtk_label_new(text);

        gtk_widget_add_css_class(
            label, "jalali-addon-date"
        );

        gtk_widget_add_css_class(label, "caption");

        gtk_widget_set_direction(
            label, GTK_TEXT_DIR_RTL
        );

        gtk_widget_set_margin_start(label, 4);
        gtk_widget_set_can_target(label, FALSE);

        gtk_label_set_ellipsize(
            GTK_LABEL(label), PANGO_ELLIPSIZE_END
        );

        gtk_box_append(GTK_BOX(header), label);

    } else if (g_strcmp0(
                   gtk_label_get_text(GTK_LABEL(label)),
                   text) != 0) {

        gtk_label_set_text(GTK_LABEL(label), text);
    }

    g_object_set_data(
        G_OBJECT(label),
        "jalali-date-key",
        GUINT_TO_POINTER(date_key)
    );

    g_free(text);
}


static guint pending_update = 0;

static gboolean update_calendar(gpointer data);

static void schedule_update(void)
{
    if (pending_update == 0) {
        pending_update = g_idle_add(
            update_calendar, NULL
        );
    }
}

static void on_label_changed(
    GObject *object,
    GParamSpec *pspec,
    gpointer data)
{
    (void)object;
    (void)pspec;
    (void)data;

    schedule_update();
}

static void scan_widgets(GtkWidget *widget)
{
    if (g_strcmp0(
            G_OBJECT_TYPE_NAME(widget),
            "GcalMonthCell") == 0) {

        GtkWidget *header = find_header(widget);

        if (header) {
            GtkWidget *day_label =
                gtk_widget_get_first_child(header);

            if (day_label &&
                GTK_IS_LABEL(day_label) &&
                !g_object_get_data(
                    G_OBJECT(day_label),
                    "jalali-watched")) {

                g_signal_connect(
                    day_label,
                    "notify::label",
                    G_CALLBACK(on_label_changed),
                    NULL
                );

                g_object_set_data(
                    G_OBJECT(day_label),
                    "jalali-watched",
                    GINT_TO_POINTER(1)
                );
            }
        }

        update_cell(widget);
        return;
    }

    for (GtkWidget *child =
             gtk_widget_get_first_child(widget);
         child;
         child = gtk_widget_get_next_sibling(child)) {

        scan_widgets(child);
    }
}

static gboolean update_calendar(gpointer data)
{
    (void)data;

    pending_update = 0;

    GListModel *windows = gtk_window_get_toplevels();

    guint count = g_list_model_get_n_items(windows);

    for (guint i = 0; i < count; i++) {
        GtkWindow *window =
            g_list_model_get_item(windows, i);

        scan_widgets(GTK_WIDGET(window));

        g_object_unref(window);
    }

    g_print("[Jalali] Event-driven update completed.\n");

    return G_SOURCE_REMOVE;
}

static gboolean on_widget_mapped(
    GSignalInvocationHint *hint,
    guint n_values,
    const GValue *values,
    gpointer data)
{
    (void)hint;
    (void)data;

    if (n_values > 0) {
        GObject *object = g_value_get_object(&values[0]);

        if (object &&
            (GTK_IS_WINDOW(object) ||
             g_strcmp0(
                 G_OBJECT_TYPE_NAME(object),
                 "GcalMonthCell") == 0)) {

            schedule_update();
        }
    }

    return TRUE;
}

static void on_windows_changed(
    GListModel *model,
    guint position,
    guint removed,
    guint added,
    gpointer data)
{
    (void)model;
    (void)position;
    (void)removed;
    (void)added;
    (void)data;

    schedule_update();
}

static gboolean setup_observers(gpointer data)
{
    (void)data;

    GListModel *windows = gtk_window_get_toplevels();

    g_signal_connect(
        windows,
        "items-changed",
        G_CALLBACK(on_windows_changed),
        NULL
    );

    gpointer klass = g_type_class_ref(GTK_TYPE_WIDGET);

    guint map_signal =
        g_signal_lookup("map", GTK_TYPE_WIDGET);

    if (map_signal != 0) {
        g_signal_add_emission_hook(
            map_signal,
            0,
            on_widget_mapped,
            NULL,
            NULL
        );
    }

    g_type_class_unref(klass);

    schedule_update();

    g_print("[Jalali] Event-driven observers initialized.\n");

    return G_SOURCE_REMOVE;
}

__attribute__((constructor))
static void addon_init(void)
{
    get_cell_date = (GetCellDateFunc)
        dlsym(RTLD_DEFAULT, "gcal_month_cell_get_date");

    if (!get_cell_date) {
        fprintf(stderr,
                "[Jalali] Required symbol unavailable.\n");
        return;
    }

    UErrorCode status = U_ZERO_ERROR;

    const UChar utc[] = { 'U', 'T', 'C', 0 };

    persian_calendar = ucal_open(
        utc,
        -1,
        "fa_IR@calendar=persian",
        UCAL_DEFAULT,
        &status
    );

    if (U_FAILURE(status) || !persian_calendar) {
        fprintf(stderr,
                "[Jalali] ICU initialization failed.\n");
        return;
    }

    fprintf(stderr, "[Jalali] Add-on initialized.\n");

    g_idle_add(setup_observers, NULL);
}

__attribute__((destructor))
static void addon_cleanup(void)
{
    if (persian_calendar)
        ucal_close(persian_calendar);
}
