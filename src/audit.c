
#include "audit.h"
#include "permissions.h"
#include "tree.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>

/* Temporary linked list */
typedef struct FindingNode {
    SecurityFinding finding;
    struct FindingNode *next;
} FindingNode;

/* Compare names without case sensitivity */
static int same_name(const char *name1, const char *name2)
{
    if (!name1 || !name2) return 0;

    while (*name1 && *name2) {
        if (tolower((unsigned char)*name1) !=
            tolower((unsigned char)*name2))
            return 0;
        name1++;
        name2++;
    }
    return *name1 == '\0' && *name2 == '\0';
}

/* Check sensitive filenames */
static int is_sensitive_name(const char *name)
{
    int len;

    if (!name) return 0;

    if (same_name(name, "passwd") ||
        same_name(name, "shadow") ||
        same_name(name, "id_rsa") ||
        same_name(name, "credentials") ||
        same_name(name, ".ssh"))
        return 1;

    len = (int)strlen(name);

    return len >= 4 &&
           name[len - 4] == '.' &&
           tolower((unsigned char)name[len - 3]) == 'k' &&
           tolower((unsigned char)name[len - 2]) == 'e' &&
           tolower((unsigned char)name[len - 1]) == 'y';
}

/* Add a finding to the linked list */
static int add_finding(
    FindingNode **head, FindingNode **tail,
    const Node *node, const char *rule_id,
    Severity severity, int effective)
{
    FindingNode *item = malloc(sizeof(FindingNode));
    const char *description;

    if (!item) return 0;

    item->next = NULL;
    item->finding.node_id = node->id;
    item->finding.effective = effective;
    item->finding.severity = severity;

    snprintf(item->finding.rule_id,
             sizeof(item->finding.rule_id), "%s", rule_id);

    description = audit_rule_name(rule_id);
    if (!description) description = "";

    snprintf(item->finding.rule_desc,
             sizeof(item->finding.rule_desc), "%s", description);

    if (tree_get_path(node, item->finding.path,
                      sizeof(item->finding.path)) != FS_OK) {
        free(item);
        return 0;
    }

    snprintf(item->finding.message,
             sizeof(item->finding.message),
             "Security rule %s violated", rule_id);

    if (!*head)
        *head = *tail = item;
    else {
        (*tail)->next = item;
        *tail = item;
    }

    return 1;
}

/* Apply security rules R1-R5 */
static int audit_node(
    const Node *node, const char *user, const char *group,
    FindingNode **head, FindingNode **tail)
{
    int effective = perm_effective(node, user, group);

    if (node->type == NODE_FILE &&
        is_sensitive_name(node->name) &&
        ((node->perm_group & PERM_READ) ||
         (node->perm_other & PERM_READ)))
        return add_finding(head, tail, node, "R5",
                           SEV_CRITICAL, effective);

    if (node->type == NODE_FILE &&
        (node->perm_other & PERM_WRITE))
        return add_finding(head, tail, node, "R1",
                           SEV_HIGH, effective);

    if (node->type == NODE_DIR &&
        (node->perm_other & PERM_WRITE))
        return add_finding(head, tail, node, "R2",
                           SEV_HIGH, effective);

    if (node->type == NODE_DIR &&
        !(node->perm_owner & PERM_EXEC))
        return add_finding(head, tail, node, "R3",
                           SEV_MEDIUM, effective);

    if (node->type == NODE_FILE &&
        !(node->perm_owner & PERM_EXEC) &&
        (node->perm_other & PERM_READ))
        return add_finding(head, tail, node, "R4",
                           SEV_LOW, effective);

    return 1;
}

/* Recursively traverse the tree */
static int audit_tree(
    const Node *node, const char *user, const char *group,
    FindingNode **head, FindingNode **tail)
{
    int i;

    if (!node) return 1;

    if (!audit_node(node, user, group, head, tail))
        return 0;

    for (i = 0; i < node->child_count; i++)
        if (!audit_tree(node->children[i], user, group,
                        head, tail))
            return 0;

    return 1;
}

/* Free temporary linked list */
static void free_finding_list(FindingNode *head)
{
    FindingNode *next;

    while (head) {
        next = head->next;
        free(head);
        head = next;
    }
}

/* Count findings by severity */
static void count_severity(AuditReport *report, Severity severity)
{
    switch (severity) {
        case SEV_CRITICAL: report->critical_count++; break;
        case SEV_HIGH:     report->high_count++; break;
        case SEV_MEDIUM:   report->medium_count++; break;
        case SEV_LOW:      report->low_count++; break;
        case SEV_INFO:     report->info_count++; break;
        default: break;
    }
}

/* Tree -> Linked List -> Array */
AuditReport *audit_run(const Node *root, const char *user,
                       const char *group)
{
    AuditReport *report;
    FindingNode *head = NULL, *tail = NULL, *current;
    int count = 0, i = 0;

    if (!root) return NULL;

    report = calloc(1, sizeof(AuditReport));
    if (!report) return NULL;

    snprintf(report->audit_user, sizeof(report->audit_user),
             "%s", (!user || !user[0]) ? "auditor" : user);

    snprintf(report->audit_group, sizeof(report->audit_group),
             "%s", (!group || !group[0]) ? "users" : group);

    report->generated = time(NULL);

    if (!audit_tree(root, report->audit_user, report->audit_group,
                    &head, &tail)) {
        free_finding_list(head);
        free(report);
        return NULL;
    }

    for (current = head; current; current = current->next)
        count++;

    report->count = report->capacity = count;

    if (count > 0) {
        report->items = malloc(count * sizeof(SecurityFinding));

        if (!report->items) {
            free_finding_list(head);
            free(report);
            return NULL;
        }
    }

    for (current = head; current; current = current->next) {
        report->items[i++] = current->finding;
        count_severity(report, current->finding.severity);
    }

    free_finding_list(head);
    return report;
}

/* Free final report */
void audit_report_free(AuditReport *report)
{
    if (!report) return;
    free(report->items);
    free(report);
}

/* Check file extension */
static int has_extension(const char *filepath, const char *extension)
{
    int len, ext_len;

    if (!filepath || !extension) return 0;

    len = (int)strlen(filepath);
    ext_len = (int)strlen(extension);

    if (len < ext_len) return 0;

    return same_name(filepath + len - ext_len, extension);
}

/* Write CSV field with escaping */
static int csv_field(FILE *file, const char *value)
{
    int i, quotes = 0;

    if (!file || !value) return 0;

    for (i = 0; value[i]; i++)
        if (value[i] == ',' || value[i] == '"' ||
            value[i] == '\n' || value[i] == '\r') {
            quotes = 1;
            break;
        }

    if (quotes && fputc('"', file) == EOF) return 0;

    for (i = 0; value[i]; i++) {
        if (value[i] == '"' && fputc('"', file) == EOF)
            return 0;
        if (fputc(value[i], file) == EOF) return 0;
    }

    return !quotes || fputc('"', file) != EOF;
}

/* Export CSV */
static FSError export_csv(const AuditReport *report, FILE *file)
{
    int i;
    char number[32], permissions[4];

    if (fprintf(file,
        "severity,rule_id,rule,node_id,path,effective,message\n") < 0)
        return FS_ERR_IO;

    for (i = 0; i < report->count; i++) {
        const SecurityFinding *f = &report->items[i];

        snprintf(number, sizeof(number), "%d", f->node_id);
        perm_format(f->effective, permissions);

        if (!csv_field(file, audit_severity_string(f->severity)) ||
            fputc(',', file) == EOF ||
            !csv_field(file, f->rule_id) ||
            fputc(',', file) == EOF ||
            !csv_field(file, f->rule_desc) ||
            fputc(',', file) == EOF ||
            !csv_field(file, number) ||
            fputc(',', file) == EOF ||
            !csv_field(file, f->path) ||
            fputc(',', file) == EOF ||
            !csv_field(file, permissions) ||
            fputc(',', file) == EOF ||
            !csv_field(file, f->message) ||
            fputc('\n', file) == EOF)
            return FS_ERR_IO;
    }

    if (fprintf(file,
        "# totals: critical=%d,high=%d,medium=%d,low=%d,info=%d\n",
        report->critical_count, report->high_count,
        report->medium_count, report->low_count,
        report->info_count) < 0)
        return FS_ERR_IO;

    return FS_OK;
}

/* Escape Markdown table cells */
static int markdown_cell(FILE *file, const char *value)
{
    int i;

    if (!file || !value) return 0;

    for (i = 0; value[i]; i++) {
        if (value[i] == '|') {
            if (fputs("\\|", file) == EOF) return 0;
        } else if (value[i] == '\n' || value[i] == '\r') {
            if (fputc(' ', file) == EOF) return 0;
        } else if (fputc(value[i], file) == EOF) {
            return 0;
        }
    }
    return 1;
}

/* Export Markdown */
static FSError export_markdown(const AuditReport *report, FILE *file)
{
    int i;
    char date_text[64], permissions[4], number[32];
    struct tm *date_info = localtime(&report->generated);

    if (date_info)
        strftime(date_text, sizeof(date_text),
                 "%Y-%m-%d %H:%M:%S", date_info);
    else
        snprintf(date_text, sizeof(date_text), "%s", "Unknown");

    if (fprintf(file, "# FSPA Security Audit Report\n\n"
        "- Audit user: %s\n- Audit group: %s\n"
        "- Generated: %s\n- Total findings: %d\n\n"
        "| Severity | Rule | Description | Node ID | Path | Effective | Message |\n"
        "|---|---|---|---:|---|---|---|\n",
        report->audit_user, report->audit_group,
        date_text, report->count) < 0)
        return FS_ERR_IO;

    for (i = 0; i < report->count; i++) {
        const SecurityFinding *f = &report->items[i];

        perm_format(f->effective, permissions);
        snprintf(number, sizeof(number), "%d", f->node_id);

        if (fputc('|', file) == EOF ||
            !markdown_cell(file, audit_severity_string(f->severity)) ||
            fputc('|', file) == EOF ||
            !markdown_cell(file, f->rule_id) ||
            fputc('|', file) == EOF ||
            !markdown_cell(file, f->rule_desc) ||
            fputc('|', file) == EOF ||
            !markdown_cell(file, number) ||
            fputc('|', file) == EOF ||
            !markdown_cell(file, f->path) ||
            fputc('|', file) == EOF ||
            !markdown_cell(file, permissions) ||
            fputc('|', file) == EOF ||
            !markdown_cell(file, f->message) ||
            fputs("|\n", file) == EOF)
            return FS_ERR_IO;
    }

    if (fprintf(file,
        "\n## Severity Summary\n\n"
        "- Critical: %d\n- High: %d\n- Medium: %d\n"
        "- Low: %d\n- Info: %d\n",
        report->critical_count, report->high_count,
        report->medium_count, report->low_count,
        report->info_count) < 0)
        return FS_ERR_IO;

    return FS_OK;
}

/* Public export function */
FSError audit_export(const AuditReport *report, const char *filepath)
{
    FILE *file;
    FSError result;
    int close_result;

    if (!report || !filepath || !filepath[0] ||
        report->count < 0 || report->capacity < report->count ||
        (report->count > 0 && !report->items))
        return FS_ERR_INVALID;

    if (!has_extension(filepath, ".csv") &&
        !has_extension(filepath, ".md"))
        return FS_ERR_INVALID;

    file = fopen(filepath, "w");
    if (!file) return FS_ERR_IO;

    result = has_extension(filepath, ".csv")
             ? export_csv(report, file)
             : export_markdown(report, file);

    close_result = fclose(file);
    if (close_result != 0) result = FS_ERR_IO;

    return result;
}

/* Return severity name */
const char *audit_severity_string(Severity sev)
{
    switch (sev) {
        case SEV_CRITICAL: return "CRITICAL";
        case SEV_HIGH:     return "HIGH";
        case SEV_MEDIUM:   return "MEDIUM";
        case SEV_LOW:      return "LOW";
        case SEV_INFO:     return "INFO";
        default:           return "INFO";
    }
}

/* Return rule description */
const char *audit_rule_name(const char *rule_id)
{
    if (!rule_id) return NULL;

    if (strcmp(rule_id, "R1") == 0) return "World-writable file";
    if (strcmp(rule_id, "R2") == 0) return "World-writable directory";
    if (strcmp(rule_id, "R3") == 0) return "Non-traversable directory";
    if (strcmp(rule_id, "R4") == 0) return "File without execute bit";
    if (strcmp(rule_id, "R5") == 0) return "Sensitive name exposed";

    return NULL;
}
