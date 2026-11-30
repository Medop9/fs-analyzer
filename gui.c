/* ============================================================================
 * main.c — FSPA Member-6 starter GUI  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * A working GTK3 skeleton of the final application: the Day-2 "never blocked"
 * deliverable. Every button calls the REAL contract functions (common.h);
 * while some modules are still stubs, the app still runs end-to-end.
 *
 * Read order (the spine of the app):
 *   1. App struct ............. shared state passed to every callback
 *   2. Utilities .............. status bar, error dialog, prompt dialog
 *   3. fill_store/refresh ..... mirror Node* tree into GtkTreeStore
 *   4. Callbacks .............. one small function per button/signal
 *   5. Layout + main .......... build widgets, initial dataset, gtk_main
 *
 * Golden rules encoded here:
 *   - The tree of record is Node* (M1). GtkTreeStore is only a MIRROR that is
 *     rebuilt after every mutation via refresh_tree(). (5,000 rows ~ 10-20 ms.)
 *   - Selection is tracked by NODE ID, never by pointer into the view.
 *   - Every FSError is shown to the user. No silent failures.
 * ==========================================================================*/
#include "common.h"
#include "gui.h"
#include "dataset.h"

#include <gtk/gtk.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ---------------------------------------------------------------------------
 * 1. APP STATE
 * -------------------------------------------------------------------------*/
enum { COL_NAME = 0, COL_TYPE, COL_OWNER, COL_PERMS, COL_ID, N_COLS };
enum { ACOL_SEV = 0, ACOL_RULE, ACOL_PATH, ACOL_MSG, A_NCOLS };

typedef struct {
    GtkWidget    *window;

    GtkWidget    *tree_view;
    GtkTreeStore *store;

    GtkWidget    *entry_name;
    GtkWidget    *entry_owner;
    GtkWidget    *entry_group;
    GtkWidget    *entry_octal;
    GtkWidget    *lbl_effective;
    GtkWidget    *lbl_status;

    GtkWidget    *text_traversal;
    GtkWidget    *audit_view;
    GtkTreeStore *audit_store;
    GtkWidget    *lbl_audit_summary;

    GtkWidget    *entry_search;

    Node         *root;
    Node         *selected;
    AuditReport  *last_audit;
    char          current_user[FS_WHO_MAX];
    char          current_group[FS_WHO_MAX];
} App;

/* ---------------------------------------------------------------------------
 * 2. UTILITIES
 * -------------------------------------------------------------------------*/
static void set_status(App *app, const char *fmt, ...)
{
    char buf[512];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(buf, sizeof buf, fmt, ap);
    va_end(ap);
    gtk_label_set_text(GTK_LABEL(app->lbl_status), buf);
}

static void show_error(App *app, FSError err)
{
    GtkWidget *dlg = gtk_message_dialog_new(GTK_WINDOW(app->window),
                                            GTK_DIALOG_MODAL,
                                            GTK_MESSAGE_ERROR, GTK_BUTTONS_OK,
                                            "%s", fs_error_string(err));
    gtk_dialog_run(GTK_DIALOG(dlg));
    gtk_widget_destroy(dlg);
    set_status(app, "Error: %s", fs_error_string(err));
}

/* Modal single-entry prompt; caller g_free()s the result. NULL on cancel. */
static char *prompt_string(App *app, const char *title, const char *initial)
{
    GtkWidget *dlg = gtk_dialog_new_with_buttons(
        title, GTK_WINDOW(app->window), GTK_DIALOG_MODAL,
        "_Cancel", GTK_RESPONSE_CANCEL, "_OK", GTK_RESPONSE_OK, NULL);
    GtkWidget *box = gtk_dialog_get_content_area(GTK_DIALOG(dlg));
    GtkWidget *entry = gtk_entry_new();
    if (initial) gtk_entry_set_text(GTK_ENTRY(entry), initial);
    gtk_box_pack_start(GTK_BOX(box), entry, FALSE, FALSE, 8);
    gtk_widget_show_all(dlg);

    char *result = NULL;
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_OK) {
        const char *txt = gtk_entry_get_text(GTK_ENTRY(entry));
        if (txt && *txt) result = g_strdup(txt);
    }
    gtk_widget_destroy(dlg);
    return result;
}

static void update_effective_label(App *app)
{
    if (!app->selected) {
        gtk_label_set_text(GTK_LABEL(app->lbl_effective), "Effective: —");
        return;
    }
    int eff = perm_effective(app->selected, app->current_user,
                             app->current_group);
    char rwx[4];
    perm_format(eff, rwx);
    char buf[160];
    snprintf(buf, sizeof buf, "Effective for %s:%s → %s (%d)",
             app->current_user, app->current_group, rwx, eff);
    gtk_label_set_text(GTK_LABEL(app->lbl_effective), buf);
}

/* ---------------------------------------------------------------------------
 * 3. TREE MIRROR
 * -------------------------------------------------------------------------*/
static void fill_store(GtkTreeStore *store, GtkTreeIter *parent,
                       const Node *node)
{
    GtkTreeIter iter;
    char perms[10];
    perm_format_node(node, perms);

    gtk_tree_store_append(store, &iter, parent);
    gtk_tree_store_set(store, &iter,
                       COL_NAME,  node->name,
                       COL_TYPE,  node->type == NODE_DIR ? "dir" : "file",
                       COL_OWNER, node->owner,
                       COL_PERMS, perms,
                       COL_ID,    node->id,
                       -1);
    for (int i = 0; i < node->child_count; i++)
        fill_store(store, &iter, node->children[i]);
}

/* Call after ANY mutation of the Node* tree. */
static void refresh_tree(App *app)
{
    int selected_id = app->selected ? app->selected->id : -1;
    gtk_tree_store_clear(app->store);
    if (app->root)
        fill_store(app->store, NULL, app->root);
    gtk_tree_view_expand_all(GTK_TREE_VIEW(app->tree_view));

    app->selected = selected_id >= 0 ? tree_find_by_id(app->root, selected_id)
                                     : NULL;
    update_effective_label(app);
}

/* ---------------------------------------------------------------------------
 * 4. CALLBACKS
 * -------------------------------------------------------------------------*/
static void on_selection_changed(GtkTreeSelection *sel, gpointer data)
{
    App *app = data;
    GtkTreeModel *model;
    GtkTreeIter iter;
    if (!gtk_tree_selection_get_selected(sel, &model, &iter)) {
        app->selected = NULL;
        update_effective_label(app);
        return;
    }
    int id = -1;
    gtk_tree_model_get(model, &iter, COL_ID, &id, -1);
    app->selected = tree_find_by_id(app->root, id);
    if (!app->selected) return;

    gtk_entry_set_text(GTK_ENTRY(app->entry_name), app->selected->name);
    gtk_entry_set_text(GTK_ENTRY(app->entry_owner), app->selected->owner);
    gtk_entry_set_text(GTK_ENTRY(app->entry_group), app->selected->group);
    char octal[5];
    perm_octal_string(app->selected, octal);
    gtk_entry_set_text(GTK_ENTRY(app->entry_octal), octal);
    update_effective_label(app);

    char path[FS_PATH_MAX];
    tree_get_path(app->selected, path, sizeof path);
    set_status(app, "Selected: %s (id %d)", path, app->selected->id);
}

static void add_node_common(App *app, NodeType type)
{
    Node *parent = (app->selected && app->selected->type == NODE_DIR)
                 ? app->selected : app->root;
    char *name = prompt_string(app, type == NODE_DIR ? "New directory name"
                                                    : "New file name", "");
    if (!name) return;

    Node *out = NULL;
    FSError err = ops_add(parent, name, type,
                          app->current_user, app->current_group, &out);
    g_free(name);
    if (err != FS_OK) { show_error(app, err); return; }

    app->selected = out;
    refresh_tree(app);
    set_status(app, "Added %s", out->name);
}

static void on_add_file(GtkButton *b, gpointer d) { (void)b; add_node_common(d, NODE_FILE); }
static void on_add_dir(GtkButton *b, gpointer d)  { (void)b; add_node_common(d, NODE_DIR);  }

static void on_delete(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!app->selected) { set_status(app, "Nothing selected."); return; }
    if (!app->selected->parent) { show_error(app, FS_ERR_INVALID); return; }

    int removed = 0;
    FSError err = ops_delete(app->selected, &removed);
    if (err != FS_OK) { show_error(app, err); return; }
    app->selected = NULL;
    refresh_tree(app);
    set_status(app, "Deleted %d node(s).", removed);
}

static void on_rename(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!app->selected) { set_status(app, "Nothing selected."); return; }
    char *name = prompt_string(app, "New name", app->selected->name);
    if (!name) return;
    FSError err = ops_rename(app->selected, name);
    g_free(name);
    if (err != FS_OK) { show_error(app, err); return; }
    refresh_tree(app);
    set_status(app, "Renamed.");
}

static void on_apply_metadata(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!app->selected) { set_status(app, "Nothing selected."); return; }

    const char *owner = gtk_entry_get_text(GTK_ENTRY(app->entry_owner));
    const char *group = gtk_entry_get_text(GTK_ENTRY(app->entry_group));
    const char *octal = gtk_entry_get_text(GTK_ENTRY(app->entry_octal));

    if (*owner) snprintf(app->selected->owner, FS_WHO_MAX, "%s", owner);
    if (*group) snprintf(app->selected->group, FS_WHO_MAX, "%s", group);

    int po = 0, pg = 0, pw = 0;
    FSError err = perm_parse_octal(octal, &po, &pg, &pw);
    if (err == FS_OK) {
        perm_set_bits(app->selected, WHO_OWNER, po);
        perm_set_bits(app->selected, WHO_GROUP, pg);
        perm_set_bits(app->selected, WHO_OTHER, pw);
    }
    refresh_tree(app);
    set_status(app, "Metadata applied (%s).", fs_error_string(err));
}

static void traverse_common(App *app, int bfs)
{
    VisitList *list = visit_list_create();
    if (!list) return;
    FSError err = bfs ? traversal_bfs(app->root, list)
                      : traversal_dfs_preorder(app->root, list);
    if (err != FS_OK) { visit_list_free(list); show_error(app, err); return; }

    size_t cap = (size_t)list->count * 96 + 64;
    char *buf = malloc(cap);
    if (!buf) { visit_list_free(list); return; }
    visit_list_format(list, buf, cap);

    GtkTextBuffer *tb = gtk_text_view_get_buffer(
        GTK_TEXT_VIEW(app->text_traversal));
    gtk_text_buffer_set_text(tb, buf, -1);
    free(buf);

    set_status(app, "%s visited %d nodes.", bfs ? "BFS" : "DFS", list->count);
    visit_list_free(list);
}

static void on_bfs(GtkButton *b, gpointer d) { (void)b; traverse_common(d, 1); }
static void on_dfs(GtkButton *b, gpointer d) { (void)b; traverse_common(d, 0); }

static void run_audit(App *app)
{
    if (app->last_audit) { audit_report_free(app->last_audit); app->last_audit = NULL; }
    app->last_audit = audit_run(app->root, app->current_user, app->current_group);
    if (!app->last_audit) return;

    gtk_tree_store_clear(app->audit_store);
    for (int i = 0; i < app->last_audit->count; i++) {
        const SecurityFinding *f = &app->last_audit->items[i];
        GtkTreeIter iter;
        gtk_tree_store_append(app->audit_store, &iter, NULL);
        gtk_tree_store_set(app->audit_store, &iter,
                           ACOL_SEV,  audit_severity_string(f->severity),
                           ACOL_RULE, f->rule_id,
                           ACOL_PATH, f->path,
                           ACOL_MSG,  f->message,
                           -1);
    }
    char summary[256];
    snprintf(summary, sizeof summary,
             "%d findings — %d critical, %d high, %d medium, %d low",
             app->last_audit->count, app->last_audit->critical_count,
             app->last_audit->high_count, app->last_audit->medium_count,
             app->last_audit->low_count);
    gtk_label_set_text(GTK_LABEL(app->lbl_audit_summary), summary);
}

static void on_audit(GtkButton *b, gpointer data)
{
    (void)b;
    run_audit(data);
}

static void on_export(GtkButton *b, gpointer data)
{
    (void)b;
    App *app = data;
    if (!app->last_audit) run_audit(app);
    if (!app->last_audit) return;

    GtkWidget *dlg = gtk_file_chooser_dialog_new(
        "Export audit report", GTK_WINDOW(app->window),
        GTK_FILE_CHOOSER_ACTION_SAVE,
        "_Cancel", GTK_RESPONSE_CANCEL, "_Save", GTK_RESPONSE_ACCEPT, NULL);
    gtk_file_chooser_set_current_name(GTK_FILE_CHOOSER(dlg),
                                      "audit_report.csv");
    if (gtk_dialog_run(GTK_DIALOG(dlg)) == GTK_RESPONSE_ACCEPT) {
        char *path = gtk_file_chooser_get_filename(GTK_FILE_CHOOSER(dlg));
        FSError err = audit_export(app->last_audit, path);
        g_free(path);
        if (err != FS_OK) show_error(app, err);
        else set_status(app, "Report exported.");
    }
    gtk_widget_destroy(dlg);
}

static void on_search_activate(GtkEntry *entry, gpointer data)
{
    App *app = data;
    const char *needle = gtk_entry_get_text(entry);
    if (!*needle) return;

    VisitList *list = visit_list_create();
    if (!list) return;
    traversal_dfs_preorder(app->root, list);
    for (int i = 0; i < list->count; i++) {
        if (!strstr(list->items[i].node->name, needle)) continue;

        Node *hit = (Node *)list->items[i].node;

        /* build the GtkTreePath by walking child indices from hit up to root */
        Node *chain[512];
        int depth = 0;
        for (Node *n = hit; n->parent && depth < 512; n = n->parent)
            chain[depth++] = n;

        GtkTreePath *gpath = gtk_tree_path_new();
        for (int k = depth - 1; k >= 0; k--) {
            Node *parent = chain[k]->parent;
            int idx = 0;
            for (int c = 0; c < parent->child_count; c++)
                if (parent->children[c] == chain[k]) { idx = c; break; }
            gtk_tree_path_append_index(gpath, idx);
        }

        GtkTreeSelection *sel = gtk_tree_view_get_selection(
            GTK_TREE_VIEW(app->tree_view));
        gtk_tree_view_expand_to_path(GTK_TREE_VIEW(app->tree_view), gpath);
        gtk_tree_selection_select_path(sel, gpath);
        gtk_tree_view_scroll_to_cell(GTK_TREE_VIEW(app->tree_view), gpath,
                                     NULL, TRUE, 0.5f, 0.0f);
        gtk_tree_path_free(gpath);

        char path[FS_PATH_MAX];
        tree_get_path(hit, path, sizeof path);
        set_status(app, "Found: %s", path);
        break;
    }
    visit_list_free(list);
}

static void generate_common(App *app, int n)
{
    if (app->root) tree_free(app->root);
    app->root = dataset_new_tree(n, SHAPE_RANDOM, 42);
    if (!app->root) return;
    app->selected = NULL;
    refresh_tree(app);
    set_status(app, "Generated %d nodes (count=%d).", n, tree_count(app->root));
}

static void on_gen_200(GtkButton *b, gpointer d)  { (void)b; generate_common(d, 200);  }
static void on_gen_1000(GtkButton *b, gpointer d) { (void)b; generate_common(d, 1000); }
static void on_gen_5000(GtkButton *b, gpointer d) { (void)b; generate_common(d, 5000); }

static void on_destroy(GtkWidget *w, gpointer data)
{
    (void)w;
    App *app = data;
    if (app->last_audit) audit_report_free(app->last_audit);
    if (app->root) tree_free(app->root);
    gtk_main_quit();
}

/* ---------------------------------------------------------------------------
 * 5. LAYOUT
 * -------------------------------------------------------------------------*/
static GtkWidget *build_tree_panel(App *app)
{
    app->store = gtk_tree_store_new(N_COLS, G_TYPE_STRING, G_TYPE_STRING,
                                    G_TYPE_STRING, G_TYPE_STRING, G_TYPE_INT);
    app->tree_view = gtk_tree_view_new_with_model(GTK_TREE_MODEL(app->store));
    g_object_unref(app->store);

    const char *titles[N_COLS] = { "Name", "Type", "Owner", "Permissions", "ID" };
    for (int i = 0; i < N_COLS; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        gtk_cell_renderer_set_padding(r, 4, 2);
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(
            titles[i], r, "text", i, NULL);
        gtk_tree_view_column_set_resizable(c, TRUE);
        if (i == COL_ID) gtk_tree_view_column_set_visible(c, FALSE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(app->tree_view), c);
    }
    GtkTreeSelection *sel = gtk_tree_view_get_selection(
        GTK_TREE_VIEW(app->tree_view));
    g_signal_connect(sel, "changed", G_CALLBACK(on_selection_changed), app);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_widget_set_size_request(scroll, 470, -1);
    gtk_container_add(GTK_CONTAINER(scroll), app->tree_view);
    return scroll;
}

static GtkWidget *build_editor_panel(App *app)
{
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 8);

    GtkWidget *grid = gtk_grid_new();
    gtk_grid_set_row_spacing(GTK_GRID(grid), 6);
    gtk_grid_set_column_spacing(GTK_GRID(grid), 8);
    const char *labels[] = { "Name", "Owner", "Group", "Octal (e.g. 640)" };
    GtkWidget **entries[] = { &app->entry_name, &app->entry_owner,
                              &app->entry_group, &app->entry_octal };
    for (int i = 0; i < 4; i++) {
        GtkWidget *l = gtk_label_new(labels[i]);
        gtk_widget_set_halign(l, GTK_ALIGN_END);
        *entries[i] = gtk_entry_new();
        gtk_grid_attach(GTK_GRID(grid), l, 0, i, 1, 1);
        gtk_grid_attach(GTK_GRID(grid), *entries[i], 1, i, 1, 1);
    }
    gtk_box_pack_start(GTK_BOX(vbox), grid, FALSE, FALSE, 0);

    app->lbl_effective = gtk_label_new("Effective: —");
    gtk_widget_set_halign(app->lbl_effective, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), app->lbl_effective, FALSE, FALSE, 0);

    GtkWidget *apply = gtk_button_new_with_label("Apply metadata");
    gtk_box_pack_start(GTK_BOX(vbox), apply, FALSE, FALSE, 0);
    g_signal_connect(apply, "clicked", G_CALLBACK(on_apply_metadata), app);

    gtk_box_pack_start(GTK_BOX(vbox),
                       gtk_separator_new(GTK_ORIENTATION_HORIZONTAL),
                       FALSE, FALSE, 4);

    GtkWidget *btnbox = gtk_button_box_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_button_box_set_layout(GTK_BUTTON_BOX(btnbox), GTK_BUTTONBOX_EXPAND);
    struct { const char *t; GCallback cb; } btns[] = {
        { "Add file", G_CALLBACK(on_add_file) },
        { "Add dir",  G_CALLBACK(on_add_dir)  },
        { "Rename",   G_CALLBACK(on_rename)   },
        { "Delete",   G_CALLBACK(on_delete)   },
    };
    for (size_t i = 0; i < sizeof btns / sizeof *btns; i++) {
        GtkWidget *b = gtk_button_new_with_label(btns[i].t);
        g_signal_connect(b, "clicked", btns[i].cb, app);
        gtk_container_add(GTK_CONTAINER(btnbox), b);
    }
    gtk_box_pack_start(GTK_BOX(vbox), btnbox, FALSE, FALSE, 0);

    return vbox;
}

static GtkWidget *build_traversal_panel(App *app)
{
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 8);

    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *bfs = gtk_button_new_with_label("Run BFS");
    GtkWidget *dfs = gtk_button_new_with_label("Run DFS (preorder)");
    g_signal_connect(bfs, "clicked", G_CALLBACK(on_bfs), app);
    g_signal_connect(dfs, "clicked", G_CALLBACK(on_dfs), app);
    gtk_box_pack_start(GTK_BOX(bar), bfs, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bar), dfs, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), bar, FALSE, FALSE, 0);

    app->text_traversal = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(app->text_traversal), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(app->text_traversal), TRUE);
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), app->text_traversal);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    return vbox;
}

static GtkWidget *build_audit_panel(App *app)
{
    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(vbox), 8);

    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    GtkWidget *run = gtk_button_new_with_label("Run audit");
    GtkWidget *exp = gtk_button_new_with_label("Export report…");
    g_signal_connect(run, "clicked", G_CALLBACK(on_audit), app);
    g_signal_connect(exp, "clicked", G_CALLBACK(on_export), app);
    gtk_box_pack_start(GTK_BOX(bar), run, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bar), exp, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(vbox), bar, FALSE, FALSE, 0);

    app->lbl_audit_summary = gtk_label_new("No audit run yet.");
    gtk_widget_set_halign(app->lbl_audit_summary, GTK_ALIGN_START);
    gtk_box_pack_start(GTK_BOX(vbox), app->lbl_audit_summary, FALSE, FALSE, 0);

    app->audit_store = gtk_tree_store_new(A_NCOLS, G_TYPE_STRING,
                                          G_TYPE_STRING, G_TYPE_STRING,
                                          G_TYPE_STRING);
    app->audit_view = gtk_tree_view_new_with_model(
        GTK_TREE_MODEL(app->audit_store));
    g_object_unref(app->audit_store);

    const char *titles[A_NCOLS] = { "Severity", "Rule", "Path", "Message" };
    for (int i = 0; i < A_NCOLS; i++) {
        GtkCellRenderer *r = gtk_cell_renderer_text_new();
        GtkTreeViewColumn *c = gtk_tree_view_column_new_with_attributes(
            titles[i], r, "text", i, NULL);
        gtk_tree_view_column_set_resizable(c, TRUE);
        gtk_tree_view_append_column(GTK_TREE_VIEW(app->audit_view), c);
    }
    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    gtk_container_add(GTK_CONTAINER(scroll), app->audit_view);
    gtk_box_pack_start(GTK_BOX(vbox), scroll, TRUE, TRUE, 0);
    return vbox;
}

/* Entry point called by main.c. Returns 0 on clean exit. */
int ui_run(int argc, char **argv)
{
    gtk_init(&argc, &argv);

    App app;
    memset(&app, 0, sizeof app);
    snprintf(app.current_user, FS_WHO_MAX, "alice");
    snprintf(app.current_group, FS_WHO_MAX, "users");

    app.window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(app.window),
                         "FSPA — File System Permission & Traversal Analyzer");
    gtk_window_set_default_size(GTK_WINDOW(app.window), 1180, 760);
    g_signal_connect(app.window, "destroy", G_CALLBACK(on_destroy), &app);

    GtkWidget *outer = gtk_box_new(GTK_ORIENTATION_VERTICAL, 0);
    gtk_container_add(GTK_CONTAINER(app.window), outer);

    /* toolbar */
    GtkWidget *bar = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 6);
    gtk_container_set_border_width(GTK_CONTAINER(bar), 6);
    app.entry_search = gtk_entry_new();
    gtk_entry_set_placeholder_text(GTK_ENTRY(app.entry_search), "Search name…");
    g_signal_connect(app.entry_search, "activate",
                     G_CALLBACK(on_search_activate), &app);
    gtk_box_pack_start(GTK_BOX(bar), app.entry_search, TRUE, TRUE, 0);

    GtkWidget *b200 = gtk_button_new_with_label("Generate 200");
    GtkWidget *b1k  = gtk_button_new_with_label("Generate 1,000");
    GtkWidget *b5k  = gtk_button_new_with_label("Generate 5,000");
    g_signal_connect(b200, "clicked", G_CALLBACK(on_gen_200), &app);
    g_signal_connect(b1k,  "clicked", G_CALLBACK(on_gen_1000), &app);
    g_signal_connect(b5k,  "clicked", G_CALLBACK(on_gen_5000), &app);
    gtk_box_pack_start(GTK_BOX(bar), b200, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bar), b1k, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(bar), b5k, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(outer), bar, FALSE, FALSE, 0);

    /* panes */
    GtkWidget *paned = gtk_paned_new(GTK_ORIENTATION_HORIZONTAL);
    gtk_box_pack_start(GTK_BOX(outer), paned, TRUE, TRUE, 0);
    gtk_paned_pack1(GTK_PANED(paned), build_tree_panel(&app), TRUE, FALSE);

    GtkWidget *notebook = gtk_notebook_new();
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), build_editor_panel(&app),
                             gtk_label_new("Metadata"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), build_traversal_panel(&app),
                             gtk_label_new("Traversal"));
    gtk_notebook_append_page(GTK_NOTEBOOK(notebook), build_audit_panel(&app),
                             gtk_label_new("Audit"));
    gtk_paned_pack2(GTK_PANED(paned), notebook, FALSE, FALSE);

    app.lbl_status = gtk_label_new("Ready.");
    gtk_widget_set_halign(app.lbl_status, GTK_ALIGN_START);
    gtk_widget_set_margin_start(app.lbl_status, 8);
    gtk_widget_set_margin_top(app.lbl_status, 4);
    gtk_widget_set_margin_bottom(app.lbl_status, 4);
    gtk_box_pack_start(GTK_BOX(outer), app.lbl_status, FALSE, FALSE, 0);

    /* initial tree: a small dataset so the demo looks alive on first launch */
    app.root = dataset_new_tree(40, SHAPE_RANDOM, 42);
    refresh_tree(&app);

    gtk_widget_show_all(app.window);
    gtk_main();
    return 0;
}

/* Local helper used only by this file */

