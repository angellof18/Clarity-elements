#include <Elementary.h>
#include <Ecore_Con.h>

#include "elements_intl.h"
#include "elements_ui.h"

int
main(int argc, char **argv)
{
   int status = 1;

   elements_intl_init();
   if (elm_init(argc, argv) <= 0) return 1;
   if (ecore_con_url_init() > 0)
     {
        elm_policy_set(ELM_POLICY_QUIT, ELM_POLICY_QUIT_LAST_WINDOW_CLOSED);
        if (elements_ui_show())
          {
             elm_run();
             elements_ui_shutdown();
             status = 0;
          }
        ecore_con_url_shutdown();
     }
   elm_shutdown();
   return status;
}
