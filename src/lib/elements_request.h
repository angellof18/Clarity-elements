#ifndef ELEMENTS_REQUEST_H
#define ELEMENTS_REQUEST_H

#include "elements_forecast.h"
#include "elements_places.h"

typedef struct _Elements_Request Elements_Request;
typedef void (*Elements_Request_Cb)(const Elements_Forecast *forecast, const char *error);

Elements_Request *elements_request_start(const Elements_Place *place,
                                         Elements_Request_Cb done);
void elements_request_free(Elements_Request *request);

#endif
