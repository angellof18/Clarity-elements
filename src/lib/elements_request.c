#define _GNU_SOURCE

#include <Ecore.h>
#include <Ecore_Con.h>
#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#include "elements_intl.h"
#include "elements_build_config.h"
#include "elements_request.h"

#define ELEMENTS_RESPONSE_LIMIT (4 * 1024 * 1024)

struct _Elements_Request
{
   Ecore_Con_Url *url;
   Ecore_Event_Handler *data_handler;
   Ecore_Event_Handler *complete_handler;
   Eina_Strbuf *body;
   Elements_Place place;
   Elements_Request_Cb done;
};

void
elements_request_free(Elements_Request *request)
{
   if (!request) return;
   if (request->data_handler) ecore_event_handler_del(request->data_handler);
   if (request->complete_handler) ecore_event_handler_del(request->complete_handler);
   if (request->url) ecore_con_url_free(request->url);
   if (request->body) eina_strbuf_free(request->body);
   free(request);
}

static void
_request_finish(Elements_Request *request, const Elements_Forecast *forecast, const char *error)
{
   Elements_Request_Cb done = request->done;

   elements_request_free(request);
   done(forecast, error);
}

static Eina_Bool
_request_data(void *data, int type EINA_UNUSED, void *event)
{
   Elements_Request *request = data;
   Ecore_Con_Event_Url_Data *chunk = event;

   if (chunk->url_con != request->url) return ECORE_CALLBACK_PASS_ON;
   if (chunk->size < 0 ||
       (size_t) chunk->size > ELEMENTS_RESPONSE_LIMIT - eina_strbuf_length_get(request->body) ||
       !eina_strbuf_append_length(request->body, (const char *) chunk->data, chunk->size))
     _request_finish(request, NULL, _("Could not read the weather response."));
   return ECORE_CALLBACK_PASS_ON;
}

static Eina_Bool
_request_complete(void *data, int type EINA_UNUSED, void *event)
{
   Elements_Request *request = data;
   Ecore_Con_Event_Url_Complete *complete = event;
   Elements_Forecast forecast;
   char error[96];

   if (complete->url_con != request->url) return ECORE_CALLBACK_PASS_ON;
   if (complete->status == 200)
     {
        if (elements_forecast_parse(eina_strbuf_string_get(request->body), &request->place,
                                    time(NULL), &forecast))
          _request_finish(request, &forecast, NULL);
        else
          _request_finish(request, NULL, _("The weather service returned no usable forecast."));
     }
   else
     {
        if (complete->status >= 100 && complete->status < 600)
          snprintf(error, sizeof(error), _("The weather service returned HTTP %d."), complete->status);
        else
          snprintf(error, sizeof(error), _("Could not reach the weather service."));
        _request_finish(request, NULL, error);
     }
   return ECORE_CALLBACK_PASS_ON;
}

static const char *
_ca_bundle_get(void)
{
   const char *paths[] =
   {
      getenv("SSL_CERT_FILE"),
      "/etc/ssl/certs/ca-certificates.crt",
      "/etc/pki/tls/certs/ca-bundle.crt",
      "/etc/ssl/cert.pem",
      "/etc/ssl/certs/ca-bundle.crt",
      getenv("SSL_CERT_DIR"),
      "/etc/ssl/certs"
   };
   struct stat info;

   for (size_t i = 0; i < EINA_C_ARRAY_LENGTH(paths); i++)
     {
        const char *path = paths[i];

        if (path && !stat(path, &info) &&
            (S_ISREG(info.st_mode) || S_ISDIR(info.st_mode)) &&
            !access(path, R_OK)) return path;
     }
   return NULL;
}

Elements_Request *
elements_request_start(const Elements_Place *place,
                       Elements_Request_Cb done)
{
   char url[256];
   const char *ca = _ca_bundle_get();
   locale_t ascii = newlocale(LC_NUMERIC_MASK, "C", (locale_t) 0);
   locale_t previous;
   Elements_Request *request;

   if (!ascii) return NULL;
   previous = uselocale(ascii);
   snprintf(url, sizeof(url), "https://www.enlightenment.org/weather.php?lat=%.4f&lon=%.4f",
            place->latitude, place->longitude);
   uselocale(previous);
   freelocale(ascii);

   request = calloc(1, sizeof(*request));
   if (!request) return NULL;
   request->done = done;
   request->place = *place;
   request->url = ecore_con_url_new(url);
   request->body = eina_strbuf_new();
   if (!request->url || !request->body) goto error;

   request->data_handler = ecore_event_handler_add(ECORE_CON_EVENT_URL_DATA, _request_data, request);
   request->complete_handler = ecore_event_handler_add(ECORE_CON_EVENT_URL_COMPLETE,
                                                        _request_complete, request);
   if (!request->data_handler || !request->complete_handler) goto error;

   /* Ecore Con passes a NULL CA path through and clears the backend default. */
   if (ca) ecore_con_url_ssl_ca_set(request->url, ca);
   ecore_con_url_ssl_verify_peer_set(request->url, EINA_TRUE);
   ecore_con_url_timeout_set(request->url, 15.0);
   ecore_con_url_additional_header_add(request->url, "User-Agent", "Elements/" ELEMENTS_VERSION);
   if (ecore_con_url_get(request->url)) return request;

error:
   elements_request_free(request);
   return NULL;
}
