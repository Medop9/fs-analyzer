/* ============================================================================
 * audit.c — M5 SECURITY AUDIT  (OWNER: Member 5)
 * ----------------------------------------------------------------------------
 * STUB: report lifecycle works; audit_run returns an empty report.
 * ==========================================================================*/
#include "common.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *audit_severity_string(Severity sev)
{
    switch (sev) {
    case SEV_INFO:     return "INFO";
    case SEV_LOW:      return "LOW";
    case SEV_MEDIUM:   return "MEDIUM";
    case SEV_HIGH:     return "HIGH";
    case SEV_CRITICAL: return "CRITICAL";
    }
    return "INFO";
}

const char *audit_rule_name(const char *rule_id)
{
    if (!rule_id) return "";
    if (strcmp(rule_id, "R1") == 0) return "World-writable file";
    if (strcmp(rule_id, "R2") == 0) return "World-writable directory";
    if (strcmp(rule_id, "R3") == 0) return "Non-traversable directory";
    if (strcmp(rule_id, "R4") == 0) return "File without execute bit";
    if (strcmp(rule_id, "R5") == 0) return "Sensitive name exposed";
    return "Unknown rule";
}

AuditReport *audit_run(const Node *root, const char *user, const char *group)
{
    if (!root) return NULL;

    AuditReport *report = calloc(1, sizeof *report);
    if (!report) return NULL;
    report->capacity = 16;
    report->items = calloc((size_t)report->capacity, sizeof *report->items);
    if (!report->items) { free(report); return NULL; }
    snprintf(report->audit_user, FS_WHO_MAX, "%s", user ? user : "auditor");
    snprintf(report->audit_group, FS_WHO_MAX, "%s", group ? group : "users");
    report->generated = time(NULL);
    return report;    /* STUB: no rules yet -> empty findings */
}

void audit_report_free(AuditReport *report)
{
    if (!report) return;
    free(report->items);
    free(report);
}

FSError audit_export(const AuditReport *report, const char *filepath)
{
    (void)report; (void)filepath;
    return FS_ERR_NOT_IMPLEMENTED;
}
