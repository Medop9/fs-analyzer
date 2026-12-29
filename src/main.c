/* ============================================================================
 * main.c — application entry point  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * The program starts here. All real work is delegated to ui_run() in gui.c,
 * so main() stays a tiny entry point.
 * ==========================================================================*/
#include "gui.h"

/* Entry point (M6): forwards command-line arguments to ui_run() in gui.c (declared in gui.h) and returns its exit code. */
int main(int argc, char **argv)
{
    return ui_run(argc, argv);
}
