#include "common.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <time.h>
/* =========================================================
   1. LINKED LIST
   Temporary list to store detected security problems
   ========================================================= */

typedef struct FindingNode {
    SecurityFinding finding;
    struct FindingNode *next;
} FindingNode;


/* =========================================================
   2. COMPARE TWO NAMES WITHOUT CASE SENSITIVITY
   Example: passwd = PASSWD
   ========================================================= */

static int same_name(const char *name1, const char *name2)
{
    int i = 0;

    while (name1[i] != '\0' && name2[i] != '\0') {
        if (tolower((unsigned char)name1[i]) !=
            tolower((unsigned char)name2[i])) {
            return 0;
        }

        i++;
    }

    if (name1[i] == '\0' && name2[i] == '\0') {
        return 1;
    }

    return 0;
}


/* =========================================================
   3. CHECK IF A FILE HAS A SENSITIVE NAME
   ========================================================= */

static int is_sensitive_name(const char *name)
{
    int length = (int)strlen(name);

    if (same_name(name, "passwd") ||
        same_name(name, "shadow") ||
        same_name(name, "id_rsa") ||
        same_name(name, "credentials") ||
        same_name(name, ".ssh")) {
        return 1;
    }

    /* Check if the filename ends with .key */

    if (length >= 4) {
        if (name[length - 4] == '.' &&
            tolower((unsigned char)name[length - 3]) == 'k' &&
            tolower((unsigned char)name[length - 2]) == 'e' &&
            tolower((unsigned char)name[length - 1]) == 'y') {
            return 1;
        }
    }

    return 0;
}


/* =========================================================
   4. ADD A FINDING TO THE LINKED LIST
   ========================================================= */

static int add_finding(
    FindingNode **head,
    FindingNode **tail,
    const Node *node,
    const char *rule_id,
    Severity severity,
    int effective
)
{
    FindingNode *new_node;

    new_node = malloc(sizeof(FindingNode));

    if (new_node == NULL) {
        return 0;
    }

    /* Initialize the new node */

    new_node->next = NULL;

    new_node->finding.node_id = node->id;
    new_node->finding.effective = effective;
    new_node->finding.severity = severity;

    snprintf(
        new_node->finding.rule_id,
        sizeof(new_node->finding.rule_id),
        "%s",
        rule_id
    );

    snprintf(
        new_node->finding.rule_desc,
        sizeof(new_node->finding.rule_desc),
        "%s",
        audit_rule_name(rule_id)
    );

    /* Get the file or directory path */

    if (tree_get_path(
            node,
            new_node->finding.path,
            sizeof(new_node->finding.path)
        ) != FS_OK) {

        free(new_node);
        return 0;
    }

    snprintf(
        new_node->finding.message,
        sizeof(new_node->finding.message),
        "Security rule %s violated",
        rule_id
    );

    /* Add the new node at the end of the list */

    if (*head == NULL) {
        *head = new_node;
        *tail = new_node;
    } else {
        (*tail)->next = new_node;
        *tail = new_node;
    }

    return 1;
}


/* =========================================================
   5. CHECK THE SECURITY RULES OF A NODE
   ========================================================= */

static int audit_node(
    const Node *node,
    const char *user,
    const char *group,
    FindingNode **head,
    FindingNode **tail
)
{
    int effective;

    /* Calculate effective permissions */

    effective = perm_effective(node, user, group);

    /* R5: sensitive file readable by group or others */

    if (node->type == NODE_FILE &&
        is_sensitive_name(node->name) &&
        ((node->perm_group & PERM_READ) ||
         (node->perm_other & PERM_READ))) {

        return add_finding(
            head, tail, node,
            "R5", SEV_CRITICAL, effective
        );
    }

    /* R1: file writable by others */

    if (node->type == NODE_FILE &&
        (node->perm_other & PERM_WRITE)) {

        return add_finding(
            head, tail, node,
            "R1", SEV_HIGH, effective
        );
    }

    /* R2: directory writable by others */

    if (node->type == NODE_DIR &&
        (node->perm_other & PERM_WRITE)) {

        return add_finding(
            head, tail, node,
            "R2", SEV_HIGH, effective
        );
    }

    /* R3: directory owner does not have execute permission */

    if (node->type == NODE_DIR &&
        !(node->perm_owner & PERM_EXEC)) {

        return add_finding(
            head, tail, node,
            "R3", SEV_MEDIUM, effective
        );
    }

    /* R4: file is not executable by its owner
       but is readable by others */

    if (node->type == NODE_FILE &&
        !(node->perm_owner & PERM_EXEC) &&
        (node->perm_other & PERM_READ)) {

        return add_finding(
            head, tail, node,
            "R4", SEV_LOW, effective
        );
    }

    return 1;
}


/* =========================================================
   6. TRAVERSE THE TREE RECURSIVELY
   ========================================================= */

static int audit_tree(
    const Node *node,
    const char *user,
    const char *group,
    FindingNode **head,
    FindingNode **tail
)
{
    int i;

    if (node == NULL) {
        return 1;
    }

    /* Check the current node */

    if (!audit_node(node, user, group, head, tail)) {
        return 0;
    }

    /* Traverse all children */

    for (i = 0; i < node->child_count; i++) {

        if (!audit_tree(
                node->children[i],
                user,
                group,
                head,
                tail
            )) {
            return 0;
        }
    }

    return 1;
}


/* =========================================================
   7. FREE THE LINKED LIST
   ========================================================= */

static void free_finding_list(FindingNode *head)
{
    FindingNode *current;
    FindingNode *next;

    current = head;

    while (current != NULL) {

        next = current->next;

        free(current);

        current = next;
    }
}


/* =========================================================
   8. COUNT FINDINGS BY SEVERITY
   ========================================================= */

static void count_severity(AuditReport *report, Severity severity)
{
    if (severity == SEV_CRITICAL) {
        report->critical_count++;
    }
    else if (severity == SEV_HIGH) {
        report->high_count++;
    }
    else if (severity == SEV_MEDIUM) {
        report->medium_count++;
    }
    else if (severity == SEV_LOW) {
        report->low_count++;
    }
    else if (severity == SEV_INFO) {
        report->info_count++;
    }
}


/* =========================================================
   9. RUN THE SECURITY AUDIT
   Tree -> Linked List -> Array
   ========================================================= */

AuditReport *audit_run(
    const Node *root,
    const char *user,
    const char *group
)
{
    AuditReport *report;
    FindingNode *head;
    FindingNode *tail;
    FindingNode *current;

    int count;
    int i;

    if (root == NULL) {
        return NULL;
    }

    /* Create the report */

    report = calloc(1, sizeof(AuditReport));

    if (report == NULL) {
        return NULL;
    }

    /* Set audit information */

    if (user == NULL || user[0] == '\0') {
        snprintf(report->audit_user,
                 sizeof(report->audit_user),
                 "auditor");
    } else {
        snprintf(report->audit_user,
                 sizeof(report->audit_user),
                 "%s", user);
    }

    if (group == NULL || group[0] == '\0') {
        snprintf(report->audit_group,
                 sizeof(report->audit_group),
                 "users");
    } else {
        snprintf(report->audit_group,
                 sizeof(report->audit_group),
                 "%s", group);
    }

    report->generated = time(NULL);

    /* Initialize the linked list */

    head = NULL;
    tail = NULL;

    /* Traverse the tree and detect security problems */

    if (!audit_tree(root, user, group, &head, &tail)) {

        free_finding_list(head);
        free(report);

        return NULL;
    }

    /* Count the elements in the linked list */

    count = 0;
    current = head;

    while (current != NULL) {
        count++;
        current = current->next;
    }

    /* Prepare the final array */

    report->count = count;
    report->capacity = count;

    if (count > 0) {

        report->items = malloc(
            count * sizeof(SecurityFinding)
        );

        if (report->items == NULL) {

            free_finding_list(head);
            free(report);

            return NULL;
        }
    }

    /* Copy the findings from the list to the array */

    current = head;
    i = 0;

    while (current != NULL) {

        report->items[i] = current->finding;

        count_severity(
            report,
            current->finding.severity
        );

        i++;
        current = current->next;
    }

    /* Free the temporary linked list */

    free_finding_list(head);

    return report;
}


/* =========================================================
   10. FREE THE AUDIT REPORT
   ========================================================= */

void audit_report_free(AuditReport *report)
{
    if (report == NULL) {
        return;
    }

    free(report->items);
    free(report);
}


/* =========================================================
   11. CHECK THE FILE EXTENSION
   ========================================================= */

static int has_extension(const char *filepath, const char *extension)
{
    int path_length;
    int extension_length;

    path_length = (int)strlen(filepath);
    extension_length = (int)strlen(extension);

    if (path_length < extension_length) {
        return 0;
    }

    return same_name(
        filepath + path_length - extension_length,
        extension
    );
}


/* =========================================================
   12. WRITE A CSV FIELD
   Handle commas and quotation marks
   ========================================================= */

static int csv_field(FILE *file, const char *value)
{
    int i;
    int needs_quotes;

    needs_quotes = 0;

    /* Check if the field contains special characters */

    for (i = 0; value[i] != '\0'; i++) {

        if (value[i] == ',' ||
            value[i] == '"' ||
            value[i] == '\n' ||
            value[i] == '\r') {

            needs_quotes = 1;
            break;
        }
    }

    if (needs_quotes) {
        if (fputc('"', file) == EOF) {
            return 0;
        }
    }

    /* Write the field content */

    for (i = 0; value[i] != '\0'; i++) {

        if (value[i] == '"') {
            if (fputc('"', file) == EOF) {
                return 0;
            }
        }

        if (fputc(value[i], file) == EOF) {
            return 0;
        }
    }

    if (needs_quotes) {
        if (fputc('"', file) == EOF) {
            return 0;
        }
    }

    return 1;
}


/* =========================================================
   13. EXPORT THE REPORT TO CSV
   ========================================================= */

static FSError export_csv(
    const AuditReport *report,
    FILE *file
)
{
    int i;
    char number[32];
    char permissions[4];

    /* Write the CSV header */

    if (fprintf(file,
        "severity,rule_id,rule,node_id,path,effective,message\n") < 0) {
        return FS_ERR_IO;
    }

    /* Write each finding */

    for (i = 0; i < report->count; i++) {

        const SecurityFinding *finding = &report->items[i];

        snprintf(number, sizeof(number),
                 "%d", finding->node_id);

        perm_format(finding->effective, permissions);

        if (!csv_field(file, audit_severity_string(finding->severity)))
            return FS_ERR_IO;

        if (fputc(',', file) == EOF)
            return FS_ERR_IO;

        if (!csv_field(file, finding->rule_id))
            return FS_ERR_IO;

        if (fputc(',', file) == EOF)
            return FS_ERR_IO;

        if (!csv_field(file, finding->rule_desc))
            return FS_ERR_IO;

        if (fputc(',', file) == EOF)
            return FS_ERR_IO;

        if (!csv_field(file, number))
            return FS_ERR_IO;

        if (fputc(',', file) == EOF)
            return FS_ERR_IO;

        if (!csv_field(file, finding->path))
            return FS_ERR_IO;

        if (fputc(',', file) == EOF)
            return FS_ERR_IO;

        if (!csv_field(file, permissions))
            return FS_ERR_IO;

        if (fputc(',', file) == EOF)
            return FS_ERR_IO;

        if (!csv_field(file, finding->message))
            return FS_ERR_IO;

        if (fputc('\n', file) == EOF)
            return FS_ERR_IO;
    }

    /* Write the severity totals */

    if (fprintf(file,
        "# totals: critical=%d,high=%d,medium=%d,low=%d,info=%d\n",
        report->critical_count,
        report->high_count,
        report->medium_count,
        report->low_count,
        report->info_count
    ) < 0) {
        return FS_ERR_IO;
    }

    return FS_OK;
}


/* =========================================================
   14. WRITE A MARKDOWN TABLE CELL
   ========================================================= */

static int markdown_cell(FILE *file, const char *value)
{
    int i;

    for (i = 0; value[i] != '\0'; i++) {

        if (value[i] == '|') {

            if (fputs("\\|", file) == EOF) {
                return 0;
            }
        }
        else if (value[i] == '\n' || value[i] == '\r') {

            if (fputc(' ', file) == EOF) {
                return 0;
            }
        }
        else {

            if (fputc(value[i], file) == EOF) {
                return 0;
            }
        }
    }

    return 1;
}


/* =========================================================
   15. EXPORT THE REPORT TO MARKDOWN
   ========================================================= */

static FSError export_markdown(
    const AuditReport *report,
    FILE *file
)
{
    int i;
    char date_text[64];
    char permissions[4];
    char number[32];
    struct tm *date_info;

    /* Convert the timestamp into a readable date */

    date_info = localtime(&report->generated);

    if (date_info != NULL) {
        strftime(
            date_text,
            sizeof(date_text),
            "%Y-%m-%d %H:%M:%S",
            date_info
        );
    } else {
        snprintf(date_text, sizeof(date_text), "Unknown");
    }

    /* Write the report title */

    if (fprintf(file,
        "# FSPA Security Audit Report\n\n") < 0) {
        return FS_ERR_IO;
    }

    /* Write general information */

    if (fprintf(file,
        "- Audit user: %s\n"
        "- Audit group: %s\n"
        "- Generated: %s\n"
        "- Total findings: %d\n\n",
        report->audit_user,
        report->audit_group,
        date_text,
        report->count
    ) < 0) {
        return FS_ERR_IO;
    }

    /* Write the table header */

    if (fprintf(file,
        "| Severity | Rule | Description | Node ID | Path | Effective | Message |\n"
        "|---|---|---|---:|---|---|---|\n") < 0) {
        return FS_ERR_IO;
    }

    /* Add all findings to the table */

    for (i = 0; i < report->count; i++) {

        const SecurityFinding *finding = &report->items[i];

        perm_format(finding->effective, permissions);

        snprintf(number, sizeof(number),
                 "%d", finding->node_id);

        if (fputc('|', file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file,
            audit_severity_string(finding->severity)))
            return FS_ERR_IO;

        if (fputs("|", file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file, finding->rule_id))
            return FS_ERR_IO;

        if (fputs("|", file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file, finding->rule_desc))
            return FS_ERR_IO;

        if (fputs("|", file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file, number))
            return FS_ERR_IO;

        if (fputs("|", file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file, finding->path))
            return FS_ERR_IO;

        if (fputs("|", file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file, permissions))
            return FS_ERR_IO;

        if (fputs("|", file) == EOF)
            return FS_ERR_IO;

        if (!markdown_cell(file, finding->message))
            return FS_ERR_IO;

        if (fputs("|\n", file) == EOF)
            return FS_ERR_IO;
    }

    /* Write the severity summary */

    if (fprintf(file,
        "\n## Severity Summary\n\n"
        "- Critical: %d\n"
        "- High: %d\n"
        "- Medium: %d\n"
        "- Low: %d\n"
        "- Info: %d\n",
        report->critical_count,
        report->high_count,
        report->medium_count,
        report->low_count,
        report->info_count
    ) < 0) {
        return FS_ERR_IO;
    }

    return FS_OK;
}


/* =========================================================
   16. PUBLIC EXPORT FUNCTION
   ========================================================= */

FSError audit_export(
    const AuditReport *report,
    const char *filepath
)
{
    FILE *file;
    FSError result;
    int close_result;

    /* Validate the input parameters */

    if (report == NULL ||
        filepath == NULL ||
        filepath[0] == '\0' ||
        report->count < 0 ||
        report->capacity < report->count ||
        (report->count > 0 && report->items == NULL)) {

        return FS_ERR_INVALID;
    }

    /* Check the file extension */

    if (!has_extension(filepath, ".csv") &&
        !has_extension(filepath, ".md")) {

        return FS_ERR_INVALID;
    }

    /* Open the output file */

    file = fopen(filepath, "w");

    if (file == NULL) {
        return FS_ERR_IO;
    }

    /* Select the export format */

    if (has_extension(filepath, ".csv")) {
        result = export_csv(report, file);
    }
    else {
        result = export_markdown(report, file);
    }

    /* Close the output file */

    close_result = fclose(file);

    if (close_result != 0) {
        result = FS_ERR_IO;
    }

    return result;
}
const char *audit_severity_string(Severity sev)
{
    switch (sev) {
    case SEV_CRITICAL: return "CRITICAL";
    case SEV_HIGH:     return "HIGH";
    case SEV_MEDIUM:   return "MEDIUM";
    case SEV_LOW:      return "LOW";
    default:           return "INFO";
    }
}

const char *audit_rule_name(const char *rule_id)
{
    if (!rule_id) return "";

    if (!strcmp(rule_id, "R1")) return "World-writable file";
    if (!strcmp(rule_id, "R2")) return "World-writable directory";
    if (!strcmp(rule_id, "R3")) return "Non-traversable directory";
    if (!strcmp(rule_id, "R4")) return "File without execute bit";
    if (!strcmp(rule_id, "R5")) return "Sensitive name exposed";

    return NULL;
}
