/* tlen2 plugin for GNU Gadu 2
 *
 * Tlen protocol plugin based on libtlen2 library by Mati
 * (c) 2003
 *
 * $Id: tlen2_plugin.h,v 1.2 2004/01/25 10:56:16 maticompxp Exp $
 *
 */

#ifndef TLEN2_PLUGIN_H
#define TLEN2_PLUGIN_H

#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <libtlen2.h>

#include "gg2_core.h"

/* Meta status for setting description */
#define TLEN_PRESENCE_DESC 800

/* Config data */
enum
{
  GGADU_TLEN_UIN,
  GGADU_TLEN_NICK,
  GGADU_TLEN_GROUP,
  GGADU_TLEN_PASSWORD,
  GGADU_TLEN_LOG,
  GGADU_TLEN_AUTOCONNECT,
  GGADU_TLEN_AUTOCONNECT_STATUS
};

gpointer user_preferences_action (gpointer user_data);
void event_cb (TlenConnection * tc);
void my_signal_receive (gpointer name, gpointer signal_ptr);
GSList *status_init ();
GGaduMenu *build_tlen_menu();
void start_plugin ();
GGaduPlugin *initialize_plugin (gpointer conf_ptr);
void destroy_plugin ();
void my_tlen_connection_open ();
gpointer user_chat_action (gpointer user_data);
void ggadu_tlen_save_history (gchar *to, gchar *txt);
gpointer user_view_history_action (gpointer user_data);

#endif // TLEN2_PLUGIN_H
