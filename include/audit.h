/* ============================================================================
 * audit.h — M5 security audit  (OWNER: Member 5)
 * ----------------------------------------------------------------------------
 * Public API implemented in audit.c: rules R1-R5, report management and
 * CSV/Markdown export. Shared types come from common.h.
 * ==========================================================================*/
#ifndef FSPA_AUDIT_H
#define FSPA_AUDIT_H

#include "common.h"

typedef enum {
    SEV_INFO = 0,
    SEV_LOW,
    SEV_MEDIUM,
    SEV_HIGH,
    SEV_CRITICAL
} Severity;

typedef struct {
    int      node_id;
    char     path[FS_PATH_MAX];       /* absolute path of the affected node  */
    int      effective;               /* effective bits of audit user        */
    char     rule_id[8];              /* "R1".."R5"                          */
    char     rule_desc[128];          /* short rule name                     */
    Severity severity;
    char     message[192];            /* human-readable finding              */
} SecurityFinding;

typedef struct {
    SecurityFinding *items;
    int              count;
    int              capacity;
    int              critical_count;
    int              high_count;
    int              medium_count;
    int              low_count;
    int              info_count;
    char             audit_user[FS_WHO_MAX];
    char             audit_group[FS_WHO_MAX];
    time_t           generated;
} AuditReport;

/* Scan the tree and return a new report (NULL on allocation failure).
 * MUST be read-only: the audit never modifies the tree. */
AuditReport *audit_run(const Node *root, const char *user, const char *group);

void audit_report_free(AuditReport *report);

/* Export to .csv (machine-readable) or .md (human-readable), decided by
 * extension. Returns FS_ERR_IO on write failure. */
FSError audit_export(const AuditReport *report, const char *filepath);

const char *audit_severity_string(Severity sev);
const char *audit_rule_name(const char *rule_id);   /* "R1" -> description */

#endif /* FSPA_AUDIT_H */
