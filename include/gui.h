/* ============================================================================
 * gui.h — M6 GTK interface  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Public surface of the GUI, implemented in gui.c. main.c only calls ui_run().
 * ==========================================================================*/
#ifndef FSPA_GUI_H
#define FSPA_GUI_H

/* Build the window, wire all buttons to the module APIs and run the GTK main
 * loop until the window closes. Returns 0 on clean exit. */
int ui_run(int argc, char **argv);

#endif /* FSPA_GUI_H */
