/* $Id: tlen2_plugin.h,v 1.3 2004/01/29 06:49:39 maticompxp Exp $ */

/* 
 * Tlen 2 (based on libtlen2) plugin for GNU Gadu 2 
 * 
 * Copyright (C) 2003-2004 Mateusz Papiernik
 * 
 * This program is free software; you can redistribute it and/or modify 
 * it under the terms of the GNU General Public License as published by 
 * the Free Software Foundation; either version 2 of the License, or 
 * (at your option) any later version. 
 * 
 * This program is distributed in the hope that it will be useful, 
 * but WITHOUT ANY WARRANTY; without even the implied warranty of 
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the 
 * GNU General Public License for more details. 
 * 
 * You should have received a copy of the GNU General Public License 
 * along with this program; if not, write to the Free Software 
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA 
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
