#include <locale.h>

#include "elements_build_config.h"
#include "elements_intl.h"

void
elements_intl_init(void)
{
   setlocale(LC_ALL, "");
   bindtextdomain("elements", ELEMENTS_LOCALE_DIR);
   bind_textdomain_codeset("elements", "UTF-8");
}
