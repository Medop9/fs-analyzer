
/* ============================================================================
 * audit.c — M5 SECURITY AUDIT  (OWNER: Member 5)
 * ----------------------------------------------------------------------------
 * Security audit rules R1-R5, report management and CSV/Markdown export.
 * ==========================================================================*/

#include "audit.h"
#include "permissions.h"
#include "tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <limits.h>

/* --------------------------------------------------------------------------
 * Severity and rule names
 * --------------------------------------------------------------------------*/

const char *audit_severity_string(Severity sev)
{
    switch (sev) {
    case SEV_INFO:     return "INFO";
    case SEV_LOW:      return "LOW";
    case SEV_MEDIUM:   return "MEDIUM";
    case SEV_HIGH:     return "HIGH";
    case SEV_CRITICAL: return "CRITICAL";
    default:           return "INFO";
    }
}

const char *audit_rule_name(const char *rule_id)
{
    if (!rule_id)
        return "";

    if (strcmp(rule_id, "R1") == 0)
        return "World-writable file";

    if (strcmp(rule_id, "R2") == 0)
        return "World-writable directory";

    if (strcmp(rule_id, "R3") == 0)
        return "Non-traversable directory";

    if (strcmp(rule_id, "R4") == 0)
        return "World-readable non-executable file";

    if (strcmp(rule_id, "R5") == 0)
        return "Sensitive name exposed";

    return NULL;
}

/* --------------------------------------------------------------------------
 * Helper: case-insensitive string comparison
 * --------------------------------------------------------------------------*/

static int same_name(const char *a, const char *b)
{
    if (!a || !b)
        return 0;

    while (*a && *b) {
        if (tolower((unsigned char)*a) !=
            tolower((unsigned char)*b))
            return 0;

        a++;
        b++;
    }

    return (*a == '\0' && *b == '\0');
}

/* --------------------------------------------------------------------------
 * Helper: check whether a file or directory has a sensitive name
 * --------------------------------------------------------------------------*/

static int is_sensitive_name(const char *name)
{
    size_t len;

    if (!name)
        return 0;

    if (same_name(name, "passwd") ||
        same_name(name, "shadow") ||
        same_name(name, "id_rsa") ||
        same_name(name, "credentials") ||
        same_name(name, ".ssh"))
        return 1;

    len = strlen(name);

    if (len >= 4 &&
        same_name(name + len - 4, ".key"))
        return 1;

    return 0;
}

/* --------------------------------------------------------------------------
 * Helper: increase the report storage capacity
 * --------------------------------------------------------------------------*/

static int reserve_finding(AuditReport *report)
{
    SecurityFinding *new_items;
    int new_capacity;

    if (report->count < report->capacity)
        return 1;

    if (report->capacity > INT_MAX / 2)
        return 0;

    new_capacity = report->capacity * 2;

    new_items = realloc(
        report->items,
        (size_t)new_capacity * sizeof(SecurityFinding)
    );

    if (!new_items)
        return 0;

    report->items = new_items;
    report->capacity = new_capacity;

    return 1;
}

/* --------------------------------------------------------------------------
 * Helper: add one finding to the report
 * --------------------------------------------------------------------------*/

static int add_finding(
    AuditReport *report,
    const Node *node,
    const char *rule_id,
    Severity severity,
    int effective
)
{
    SecurityFinding *finding;

    if (!reserve_finding(report))
        return 0;

    finding = &report->items[report->count];

    memset(finding, 0, sizeof *finding);

    finding->node_id = node->id;
    finding->effective = effective;
    finding->severity = severity;

    if (tree_get_path(node, finding->path,
                      sizeof finding->path) != FS_OK)
        return 0;

    snprintf(finding->rule_id,
             sizeof finding->rule_id,
             "%s", rule_id);

    snprintf(finding->rule_desc,
             sizeof finding->rule_desc,
             "%s", audit_rule_name(rule_id));

    snprintf(finding->message,
             sizeof finding->message,
             "%.80s detected on %.90s",
             audit_rule_name(rule_id),
             finding->path);

    report->count++;

    switch (severity) {
    case SEV_CRITICAL:
        report->critical_count++;
        break;

    case SEV_HIGH:
        report->high_count++;
        break;

    case SEV_MEDIUM:
        report->medium_count++;
        break;

    case SEV_LOW:
        report->low_count++;
        break;

    case SEV_INFO:
        report->info_count++;
        break;

    default:
        break;
    }

    return 1;
}

/* --------------------------------------------------------------------------
 * Helper: apply R1-R5 to one node
 *
 * Priority:
 * R5 -> R1 -> R2 -> R3 -> R4
 *
 * Only one finding is generated per node.
 * --------------------------------------------------------------------------*/

static int audit_node(
    AuditReport *report,
    const Node *node,
    const char *user,
    const char *group
)
{
    int effective;

    effective = perm_effective(node, user, group);

    /* R5: sensitive name readable by group or others */
    if (is_sensitive_name(node->name) &&
        ((node->perm_group & PERM_READ) ||
         (node->perm_other & PERM_READ))) {

        return add_finding(
            report, node, "R5", SEV_CRITICAL, effective
        );
    }

    /* R1: world-writable file */
    if (node->type == NODE_FILE &&
        (node->perm_other & PERM_WRITE)) {

        return add_finding(
            report, node, "R1", SEV_HIGH, effective
        );
    }

    /* R2: world-writable directory */
    if (node->type == NODE_DIR &&
        (node->perm_other & PERM_WRITE)) {

        return add_finding(
            report, node, "R2", SEV_HIGH, effective
        );
    }

    /* R3: directory without owner execute permission */
    if (node->type == NODE_DIR &&
        !(node->perm_owner & PERM_EXEC)) {

        return add_finding(
            report, node, "R3", SEV_MEDIUM, effective
        );
    }

    /* R4: file without owner execute but readable by others */
    if (node->type == NODE_FILE &&
        !(node->perm_owner & PERM_EXEC) &&
        (node->perm_other & PERM_READ)) {

        return add_finding(
            report, node, "R4", SEV_LOW, effective
        );
    }

    return 1;
}

/* --------------------------------------------------------------------------
 * Helper: recursively audit the tree
 * --------------------------------------------------------------------------*/

static int audit_tree(
    AuditReport *report,
    const Node *node,
    const char *user,
    const char *group
)
{
    int i;

    if (!node)
        return 1;

    if (!audit_node(report, node, user, group))
        return 0;

    for (i = 0; i < node->child_count; i++) {
        if (!audit_tree(
                report,
                node->children[i],
                user,
                group))
            return 0;
    }

    return 1;
}

/* --------------------------------------------------------------------------
 * Run the security audit
 * --------------------------------------------------------------------------*/

AuditReport *audit_run(
    const Node *root,
    const char *user,
    const char *group
)
{
    AuditReport *report;

    if (!root)
        return NULL;

    report = calloc(1, sizeof *report);

    if (!report)
        return NULL;

    report->capacity = 16;

    report->items = calloc(
        (size_t)report->capacity,
        sizeof(SecurityFinding)
    );

    if (!report->items) {
        free(report);
        return NULL;
    }

    snprintf(
        report->audit_user,
        sizeof report->audit_user,
        "%s",
        (user && user[0]) ? user : "auditor"
    );

    snprintf(
        report->audit_group,
        sizeof report->audit_group,
        "%s",
        (group && group[0]) ? group : "users"
    );

    report->generated = time(NULL);

    if (!audit_tree(
            report,
            root,
            report->audit_user,
            report->audit_group)) {

        audit_report_free(report);
        return NULL;
    }

    return report;
}

/* --------------------------------------------------------------------------
 * Free an audit report
 * --------------------------------------------------------------------------*/

void audit_report_free(AuditReport *report)
{
    if (!report)
        return;

    free(report->items);
    free(report);
}

/* --------------------------------------------------------------------------
 * Helper: check file extension
 * --------------------------------------------------------------------------*/

static int has_extension(const char *filepath, const char *extension)
{
    size_t path_len;
    size_t ext_len;

    if (!filepath || !extension)
        return 0;

    path_len = strlen(filepath);
    ext_len = strlen(extension);

    if (path_len < ext_len)
        return 0;

    return same_name(
        filepath + path_len - ext_len,
        extension
    );
}

/* --------------------------------------------------------------------------
 * Helper: write one CSV field safely
 * --------------------------------------------------------------------------*/

static int csv_field(FILE *file, const char *value)
{
    const char *p;
    int quote = 0;

    if (!value)
        value = "";

    for (p = value; *p; p++) {
        if (*p == ',' || *p == '"' ||
            *p == '\n' || *p == '\r') {
            quote = 1;
            break;
        }
    }

    if (quote && fputc('"', file) == EOF)
        return 0;

    for (p = value; *p; p++) {
        if (*p == '"' && fputc('"', file) == EOF)
            return 0;

        if (fputc((unsigned char)*p, file) == EOF)
            return 0;
    }

    if (quote && fputc('"', file) == EOF)
        return 0;

    return 1;
}

/* --------------------------------------------------------------------------
 * Helper: export CSV report
 * --------------------------------------------------------------------------*/

static int export_csv(
    FILE *file,
    const AuditReport *report
)
{
    int i;
    char number[32];
    char effective[4];

    if (fprintf(
            file,
            "severity,rule_id,rule,node_id,path,effective,message\n"
        ) < 0)
        return 0;

    for (i = 0; i < report->count; i++) {
        const SecurityFinding *f = &report->items[i];

        perm_format(f->effective, effective);

        if (!csv_field(file, audit_severity_string(f->severity)))
            return 0;
        if (fputc(',', file) == EOF)
            return 0;

        if (!csv_field(file, f->rule_id))
            return 0;
        if (fputc(',', file) == EOF)
            return 0;

        if (!csv_field(file, f->rule_desc))
            return 0;
        if (fputc(',', file) == EOF)
            return 0;

        snprintf(number, sizeof number, "%d", f->node_id);
        if (!csv_field(file, number))
            return 0;
        if (fputc(',', file) == EOF)
            return 0;

        if (!csv_field(file, f->path))
            return 0;
        if (fputc(',', file) == EOF)
            return 0;

        if (!csv_field(file, effective))
            return 0;
        if (fputc(',', file) == EOF)
            return 0;

        if (!csv_field(file, f->message))
            return 0;
        if (fputc('\n', file) == EOF)
            return 0;
    }

    if (fprintf(
            file,
            "# totals: critical=%d,high=%d,medium=%d,low=%d,info=%d\n",
            report->critical_count,
            report->high_count,
            report->medium_count,
            report->low_count,
            report->info_count
        ) < 0)
        return 0;

    return 1;
}

/* --------------------------------------------------------------------------
 * Helper: write a Markdown table cell safely
 * --------------------------------------------------------------------------*/

static int markdown_cell(FILE *file, const char *value)
{
    const char *p;

    if (!value)
        value = "";

    for (p = value; *p; p++) {
        if (*p == '|') {
            if (fputs("\\|", file) == EOF)
                return 0;
        }
        else if (*p == '\n' || *p == '\r') {
            if (fputc(' ', file) == EOF)
                return 0;
        }
        else {
            if (fputc((unsigned char)*p, file) == EOF)
                return 0;
        }
    }

    return 1;
}

/* --------------------------------------------------------------------------
 * Helper: export Markdown report
 * --------------------------------------------------------------------------*/

static int export_markdown(
    FILE *file,
    const AuditReport *report
)
{
    int i;
    char date[64];
    char effective[4];
    char number[32];
    struct tm *time_info;

    time_info = localtime(&report->generated);

    if (time_info) {
        strftime(
            date,
            sizeof date,
            "%Y-%m-%d %H:%M:%S",
            time_info
        );
    }
    else {
        snprintf(date, sizeof date, "Unknown");
    }

    if (fprintf(
            file,
            "# FSPA Security Audit Report\n\n"
            "**User:** %s\n\n"
            "**Group:** %s\n\n"
            "**Generated:** %s\n\n",
            report->audit_user,
            report->audit_group,
            date
        ) < 0)
        return 0;

    if (fputs(
            "| Severity | Rule ID | Rule | Node ID | Path | Effective | Message |\n"
            "|---|---|---|---:|---|---|---|\n",
            file
        ) == EOF)
        return 0;

    for (i = 0; i < report->count; i++) {
        const SecurityFinding *f = &report->items[i];

        perm_format(f->effective, effective);

        if (fputs("| ", file) == EOF)
            return 0;

        if (!markdown_cell(file, audit_severity_string(f->severity)))
            return 0;
        if (fputs(" | ", file) == EOF)
            return 0;

        if (!markdown_cell(file, f->rule_id))
            return 0;
        if (fputs(" | ", file) == EOF)
            return 0;

        if (!markdown_cell(file, f->rule_desc))
            return 0;
        if (fputs(" | ", file) == EOF)
            return 0;

        snprintf(number, sizeof number, "%d", f->node_id);
        if (!markdown_cell(file, number))
            return 0;
        if (fputs(" | ", file) == EOF)
            return 0;

        if (!markdown_cell(file, f->path))
            return 0;
        if (fputs(" | ", file) == EOF)
            return 0;

        if (!markdown_cell(file, effective))
            return 0;
        if (fputs(" | ", file) == EOF)
            return 0;

        if (!markdown_cell(file, f->message))
            return 0;

        if (fputs(" |\n", file) == EOF)
            return 0;
    }

    if (fprintf(
            file,
            "\n## Severity Totals\n\n"
            "- Critical: %d\n"
            "- High: %d\n"
            "- Medium: %d\n"
            "- Low: %d\n"
            "- Info: %d\n"
            "- Total findings: %d\n",
            report->critical_count,
            report->high_count,
            report->medium_count,
            report->low_count,
            report->info_count,
            report->count
        ) < 0)
        return 0;

    return 1;
}

/* --------------------------------------------------------------------------
 * Export report to CSV or Markdown
 * --------------------------------------------------------------------------*/

FSError audit_export(
    const AuditReport *report,
    const char *filepath
)
{
    FILE *file;
    int success;

    if (!report || !filepath || filepath[0] == '\0')
        return FS_ERR_INVALID;

    if (report->count < 0 ||
        report->capacity < report->count ||
        (report->count > 0 && !report->items))
        return FS_ERR_INVALID;

    if (!has_extension(filepath, ".csv") &&
        !has_extension(filepath, ".md"))
        return FS_ERR_INVALID;

    file = fopen(filepath, "w");

    if (!file)
        return FS_ERR_IO;

    if (has_extension(filepath, ".csv"))
        success = export_csv(file, report);
    else
        success = export_markdown(file, report);

    if (fclose(file) != 0)
        success = 0;

    return success ? FS_OK : FS_ERR_IO;
}
