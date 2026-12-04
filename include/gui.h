/* ============================================================================
 * gui.h — M6 GTK interface  (OWNER: Member 6)
 * ----------------------------------------------------------------------------
 * Public surface of the GUI. main.c only calls ui_run(); everyone else should
 * never include this header — modules talk to the UI only through common.h.
 * ==========================================================================*/
#ifndef FSPA_GUI_H
#define FSPA_GUI_H

/* Build the window, wire all buttons to the module APIs and run the GTK main
 * loop until the window closes. Returns 0 on clean exit. */
int ui_run(int argc, char **argv);

/* Optional (add later): force a full refresh of the tree mirror.
 * Useful if some module mutates the tree outside a UI callback. */
void ui_refresh(void);

#endif /* FSPA_GUI_H */
