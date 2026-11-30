/* ============================================================================
 * main.c — application entry point  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Deliberately tiny: every real thing lives in gui.c, dataset.c, persistence.c.
 * Keeping main() dumb means the day you split gui.c into ui_*.c files, nothing
 * else has to change.
 * ==========================================================================*/
#include "gui.h"

int main(int argc, char **argv)
{
    return ui_run(argc, argv);
}
