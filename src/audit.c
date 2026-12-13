
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "audit.h"
#include "permissions.h"

static AuditFinding *head = NULL;


/* Add one record */
static void audit_add_finding(const Node *node)
{
    AuditFinding *newNode;

    newNode = malloc(sizeof(AuditFinding));

    if (newNode == NULL)
        return;

    newNode->node_id = node->id;

    if (tree_get_path(node, newNode->path,
                      sizeof(newNode->path)) != STATUS_OK)
    {
        free(newNode);
        return;
    }

    /* Save permissions */
    newNode->perm_owner = node->perm_owner;
    newNode->perm_group = node->perm_group;
    newNode->perm_other = node->perm_other;

    strcpy(newNode->rule, "Others can write");
    strcpy(newNode->severity, "HIGH");

    newNode->next = head;
    head = newNode;
}


/* Check permissions */
void audit_check_node(const Node *node)
{
    int effective;

    if (node == NULL)
        return;

    effective = perm_effective(node, NULL, NULL);

    if ((effective & PERM_WRITE) != 0)
    {
        audit_add_finding(node);
    }
}


/* Traverse the tree */
static void audit_node(const Node *node)
{
    const Node *child;

    if (node == NULL)
        return;

    audit_check_node(node);

    child = node->first_child;

    while (child != NULL)
    {
        audit_node(child);
        child = child->next_sibling;
    }
}


/* Start audit */
void audit_tree(const FileTree *tree)
{
    audit_clear();

    if (tree == NULL || tree->root == NULL)
        return;

    audit_node(tree->root);
}


/* Display records */
void audit_display_report(void)
{
    AuditFinding *temp = head;

    printf("\n--- AUDIT REPORT ---\n");

    if (temp == NULL)
    {
        printf("No problems found.\n");
        return;
    }

    while (temp != NULL)
    {
        printf("\nNode ID: %d\n", temp->node_id);
        printf("Path: %s\n", temp->path);

        printf("Permissions: %d%d%d\n",
               temp->perm_owner,
               temp->perm_group,
               temp->perm_other);

        printf("Rule: %s\n", temp->rule);
        printf("Severity: %s\n", temp->severity);

        temp = temp->next;
    }
}


/* Clear linked list */
void audit_clear(void)
{
    AuditFinding *temp;

    while (head != NULL)
    {
        temp = head;
        head = head->next;
        free(temp);
    }
}


/* Initialize audit */
void audit_init(void)
{
    audit_clear();
}
