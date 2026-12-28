/* ============================================================================
 * main.c — application entry point  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * The program starts here. All real work is delegated to ui_run() in gui.c,
 * so main() stays a tiny entry point.
 * ==========================================================================*/
#include "gui.h"

int main(int argc, char **argv)
{
    return ui_run(argc, argv);
}
