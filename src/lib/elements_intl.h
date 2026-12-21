#ifndef ELEMENTS_INTL_H
#define ELEMENTS_INTL_H

#include <libintl.h>

#define _(text) dgettext("elements", text)
#define N_(text) (text)

void elements_intl_init(void);

#endif
