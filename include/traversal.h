#ifndef TRAVERSAL_H
#define TRAVERSAL_H

#include "common.h"

typedef void (*VisitFunction)(Node *node);

StatusCode tree_bfs(FileTree *tree, VisitFunction visit);
StatusCode tree_dfs(FileTree *tree, VisitFunction visit);

#endif