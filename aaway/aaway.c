/*
 * Auto-away plugin for GNU Gadu 2 
 * 
 * Copyright (C) 2003-2004 GNU Gadu Team 
 *
 *  This program is free software; you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation; either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  This program is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU Library General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with this program; if not, write to the Free Software
 *  Foundation, Inc., 59 Temple Place - Suite 330, Boston, MA 02111-1307, USA.
 */
 
 /* author: slawek mikula <zorba@silesianet.pl> */
 
 /* TODO:
 - pobieranie opisu statusow dla kazdego protokolu
 - 
 */
 
#ifdef HAVE_CONFIG_H
#  include <config.h>
#endif

#include <gtk/gtk.h>

#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <time.h>
#include <signal.h>
#include <sys/stat.h>

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/extensions/scrnsaver.h>
#include <gdk/gdkx.h>

#include "aaway.h"


gint ENABLE;
gint INTERVAL;
gint ENABLE_MESSAGE;
gchar* MESSAGE;
guint timer_handle;

GGaduStatusPrototype *tlen_status, *gg_status, *jabber_status;
GGaduPlugin *handler;
GGaduMenu *menu_pluginmenu;

GGadu_PLUGIN_INIT("aaway", GGADU_PLUGIN_TYPE_MISC);

int get_status_index(GGaduStatusPrototype *status_proto, int status_idx)
{
	gint i =0;
	
	while (status_proto[i].status != 0xFFFF) {
		if (status_proto[i].status == status_idx)
			return i;
		i++;
	}
	return 0xFFFF;
}

/* zwraca wartosc czasu bezczynnosci w minutach 
	@return gint : idle_time - w minutach - gdy brak bezczynnosci zwraca 0 */
gint get_idle()
{
	static XScreenSaverInfo *mit_info = NULL;
	int event_base, error_base;
	int idle_time;		
	if (XScreenSaverQueryExtension(GDK_DISPLAY(), &event_base, &error_base)) {
		if (mit_info == NULL) {
			mit_info = XScreenSaverAllocInfo();
		}
		XScreenSaverQueryInfo(GDK_DISPLAY(), GDK_ROOT_WINDOW(), mit_info);
		idle_time = (mit_info->idle) / 1000;
	} else {
		idle_time = 0;
	}
	
	return idle_time/60;
}

/* procedura sprawdzajaca czas idle oraz zmieniajaca stan protokolow komunika-
	cyjnych zgodnie z stanem bezczynnosci */
gboolean check_idle_time()
{
	gint local_idle = get_idle();
	static gboolean away_enabled = FALSE;
	static gint gg_state;	
	static gchar* gg_state_description = NULL;
	static gint tlen_state;
	static gchar* tlen_state_description = NULL;	
	static gint jabber_state;
	static gchar* jabber_state_description = NULL;
	
	gchar *message;
	gint status;
	
    GGaduDialog *d_gg = ggadu_dialog_new(GGADU_DIALOG_GENERIC, NULL, NULL);
	GGaduDialog *d_tlen = ggadu_dialog_new(GGADU_DIALOG_GENERIC, NULL, NULL);
	GGaduDialog *d_jabber = ggadu_dialog_new(GGADU_DIALOG_GENERIC, NULL, NULL);\
	
    GGaduKeyValue *kv_gg = g_new0(GGaduKeyValue, 1);
    GGaduKeyValue *kv_tlen = g_new0(GGaduKeyValue, 1);
	GGaduKeyValue *kv_jabber = g_new0(GGaduKeyValue, 1);

    if ((local_idle >= INTERVAL) && ENABLE && !away_enabled) {
    	print_debug("%s : Setting AWAY state\n", GGadu_PLUGIN_NAME);	

		time_t actual_time;
		time(&actual_time);
		gchar str_time[50] = "\0";
		strftime(str_time,sizeof(str_time),"%H:%M",localtime(&actual_time));

		 
		/* GADU-GADU */
		gg_state = (gint)signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, "gadu-gadu");
    	print_debug("%s : got state %d \n", GGadu_PLUGIN_NAME, gg_state);			
		 
		// TODO: GET CURRENT DESCRIPTION !!!
		 
		if (gg_state == GG_STATUS_AVAIL || gg_state == GG_STATUS_AVAIL_DESCR || 
			gg_state == GG_STATUS_BUSY || gg_state == GG_STATUS_BUSY_DESCR ) {
			if ((gint) ggadu_config_var_get(handler,"enable_message") == 1) {
				if (g_strrstr(ggadu_config_var_get(handler,"message"),"%s\0") != NULL) {
					message = g_strdup_printf(ggadu_config_var_get (handler, "message"),str_time);
					/* jak podmienic szybko substring w stringu w gtk ? */
				} else {
					message = g_strdup(ggadu_config_var_get(handler,"message"));
				}
				status = get_status_index(gg_status, GG_STATUS_BUSY_DESCR);
			} else {
				status = get_status_index(gg_status, GG_STATUS_BUSY);
			}

			d_gg->response = GGADU_OK;
			d_gg->optlist = g_slist_append(d_gg->optlist, kv_gg);
			d_gg->user_data = &gg_status[status];
			kv_gg->value = (gpointer)message;
			signal_emit(GGadu_PLUGIN_NAME, "change status descr",d_gg, "gadu-gadu");
			if (message)
				g_free(message);
		}		 
	
		/* TLEN */
		tlen_state = (gint)signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, "tlen");
		// TODO: GET CURRENT DESCRIPTION !!!
		 
		if (tlen_state == TLEN_STATUS_AVAILABLE || tlen_state == TLEN_STATUS_AWAY || 
				tlen_state == TLEN_STATUS_CHATTY || tlen_state == TLEN_STATUS_EXT_AWAY ||
				tlen_state == TLEN_STATUS_DND) {
			if ((gint) ggadu_config_var_get(handler,"enable_message") == 1) {
				if (g_strrstr(ggadu_config_var_get(handler,"message"),"%s\0") != NULL) {
					message = g_strdup_printf(ggadu_config_var_get (handler, "message"),str_time);
					/* jak podmienic szybko substring w stringu w gtk ? */
				} else {
					message = g_strdup(ggadu_config_var_get(handler,"message"));
				}
				status = get_status_index(tlen_status,TLEN_STATUS_AWAY);
			} else {
				status = get_status_index(tlen_status,TLEN_STATUS_AWAY);
			}

			d_tlen->response = GGADU_OK;
			d_tlen->optlist = g_slist_append(d_tlen->optlist, kv_tlen);
			d_tlen->user_data = &tlen_status[status];
			kv_tlen->value = (gpointer)message;
			signal_emit(GGadu_PLUGIN_NAME, "change status descr",d_tlen, "tlen");
			if (message)
				g_free(message);
		}		 
		
		/* JABBER */
		jabber_state = (gint)signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, "jabber");
		// TODO: GET CURRENT DESCRIPTION !!!
		 
		if (jabber_state == JABBER_STATUS_AVAILABLE || jabber_state == JABBER_STATUS_CHAT || 
			jabber_state == JABBER_STATUS_AWAY || jabber_state == JABBER_STATUS_DESCR ||
			jabber_state == JABBER_STATUS_XA || jabber_state == JABBER_STATUS_DND) {
			if ((gint) ggadu_config_var_get(handler,"enable_message") == 1) {
				if (g_strrstr(ggadu_config_var_get(handler,"message"),"%s\0") != NULL) {
					message = g_strdup_printf(ggadu_config_var_get (handler, "message"),str_time);
					/* jak podmienic szybko substring w stringu w gtk ? */
				} else {
					message = g_strdup(ggadu_config_var_get(handler,"message"));
				}
			}
			
			status = get_status_index(jabber_status,JABBER_STATUS_AWAY);
			d_jabber->response = GGADU_OK;
			d_jabber->optlist = g_slist_append(d_jabber->optlist, kv_jabber);
			d_jabber->user_data = &jabber_status[status];
			kv_jabber->value = (gpointer)message;
			signal_emit(GGadu_PLUGIN_NAME, "change status descr",d_jabber, "jabber");
			
		}		 
		
		
		away_enabled = TRUE;
	}
	else if ((local_idle == 0) && away_enabled) {
		print_debug("%s : Setting ACTIVE state\n", GGadu_PLUGIN_NAME);

		/* GADU-GADU */
		if (gg_state == GG_STATUS_AVAIL || gg_state == GG_STATUS_AVAIL_DESCR || 
			gg_state == GG_STATUS_BUSY || gg_state == GG_STATUS_BUSY_DESCR ) {
		
			
			// TODO: MESSAGE !!
			if (gg_state == GG_STATUS_AVAIL_DESCR || gg_state == GG_STATUS_BUSY_DESCR) {
				message = g_strdup(gg_state_description);
				if (gg_state_description != NULL)
					g_free(gg_state_description);
			}
			
			message = g_strdup("");
			
			d_gg->response = GGADU_OK;
			kv_gg->value = (gpointer)message;
			d_gg->optlist = g_slist_append(d_gg->optlist, kv_gg);
			d_gg->user_data = &gg_status[get_status_index(gg_status,gg_state)];
			signal_emit(GGadu_PLUGIN_NAME, "change status descr",d_gg, "gadu-gadu");
			if (message)
				g_free(message);
		
		}		
		
		/* TLEN */
		if (tlen_state == TLEN_STATUS_AVAILABLE || tlen_state == TLEN_STATUS_AWAY || 
				tlen_state == TLEN_STATUS_CHATTY || tlen_state == TLEN_STATUS_EXT_AWAY ||
				tlen_state == TLEN_STATUS_DND) {
					
		
			// TODO: MESSAGE !!
			if (gg_state == TLEN_STATUS_DESC) {
				message = g_strdup(tlen_state_description);
				if (tlen_state_description != NULL)
					g_free(tlen_state_description);
			}
			message = g_strdup("");
			
			d_tlen->response = GGADU_OK;
			kv_tlen->value = (gpointer)message;					
			d_tlen->optlist = g_slist_append(d_tlen->optlist, kv_tlen);
			d_tlen->user_data = &tlen_status[get_status_index(tlen_status,tlen_state)];
			signal_emit(GGadu_PLUGIN_NAME, "change status descr",d_tlen, "tlen");
			if (message)
				g_free(message);
		
		}	
		
		/* JABBER */
		if (jabber_state == JABBER_STATUS_AVAILABLE || jabber_state == JABBER_STATUS_CHAT || 
			jabber_state == JABBER_STATUS_AWAY || jabber_state == JABBER_STATUS_DESCR ||
			jabber_state == JABBER_STATUS_XA || jabber_state == JABBER_STATUS_DND) {
						
			// TODO: MESSAGE !!
			if (jabber_state == JABBER_STATUS_DESCR) {
				message = g_strdup(jabber_state_description);
				if (jabber_state_description != NULL)
					g_free(jabber_state_description);
			}
			message = g_strdup("");
			
			d_jabber->response = GGADU_OK;
			kv_jabber->value = (gpointer)message;					
			d_jabber->optlist = g_slist_append(d_jabber->optlist, kv_jabber);
			d_jabber->user_data = &jabber_status[get_status_index(jabber_status,jabber_state)];
			signal_emit(GGadu_PLUGIN_NAME, "change status descr",d_jabber, "jabber");
			if (message)
				g_free(message);
		
		}
			
		
		away_enabled = FALSE;
	}
	
	
	return TRUE;
}

void GG_status_init() 
{
	int sp = 0;
    gg_status = g_new0(GGaduStatusPrototype, 10);

	gg_status[sp].status = GG_STATUS_AVAIL;
	gg_status[sp].description = g_strdup(_("Available"));
	gg_status[sp].image = g_strdup("gadu-gadu-online.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_AVAIL_DESCR;
	gg_status[sp].description = g_strdup(_("Available with description"));
	gg_status[sp].image = g_strdup("gadu-gadu-online-descr.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_BUSY;
	gg_status[sp].description = g_strdup(_("Busy"));
	gg_status[sp].image = g_strdup("gadu-gadu-away.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_BUSY_DESCR;
	gg_status[sp].description = g_strdup(_("Busy with description"));
	gg_status[sp].image = g_strdup("gadu-gadu-away-descr.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_INVISIBLE;
	gg_status[sp].description = g_strdup(_("Invisible"));
	gg_status[sp].image = g_strdup("gadu-gadu-invisible.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_INVISIBLE_DESCR;
	gg_status[sp].description = g_strdup(_("Invisible with description"));
	gg_status[sp].image = g_strdup("gadu-gadu-invisible-descr.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_NOT_AVAIL;
	gg_status[sp].description = g_strdup(_("Offline"));
	gg_status[sp].image = g_strdup("gadu-gadu-offline.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_NOT_AVAIL_DESCR;
	gg_status[sp].description = g_strdup(_("Offline with description"));
	gg_status[sp].image = g_strdup("gadu-gadu-offline-descr.png");
	gg_status[sp].receive_only = FALSE;
	sp++;
	
	gg_status[sp].status = GG_STATUS_BLOCKED;
	gg_status[sp].description = g_strdup(_("Blocked"));
	gg_status[sp].image = g_strdup("gadu-gadu-invisible.png");
	gg_status[sp].receive_only = TRUE;
	sp++;

	gg_status[sp].status = 0xFFFF;
}

void Tlen_status_init() 
{
	int sp = 0;
	tlen_status = g_new0(GGaduStatusPrototype, 9);

	tlen_status[sp].status = TLEN_STATUS_AVAILABLE;
	tlen_status[sp].description = g_strdup(_("Available"));
	tlen_status[sp].image = g_strdup("tlen-online.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_AWAY;
	tlen_status[sp].description = g_strdup(_("Away"));
	tlen_status[sp].image = g_strdup("tlen-away.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_CHATTY;
	tlen_status[sp].description = g_strdup(_("Chatty"));
	tlen_status[sp].image = g_strdup("tlen-chat.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_EXT_AWAY;
	tlen_status[sp].description = g_strdup(_("Very busy"));
	tlen_status[sp].image = g_strdup("tlen-beback.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_DND;
	tlen_status[sp].description = g_strdup(_("DND"));
	tlen_status[sp].image = g_strdup("tlen-occupied.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_INVISIBLE;
	tlen_status[sp].description = g_strdup(_("Invisible"));
	tlen_status[sp].image = g_strdup("tlen-invisible.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_UNAVAILABLE;
	tlen_status[sp].description = g_strdup(_("Unavailable"));
	tlen_status[sp].image = g_strdup("tlen-offline.png");
	sp++;

	tlen_status[sp].status = TLEN_STATUS_DESC;
	tlen_status[sp].description = g_strdup(_("Set description ..."));
	tlen_status[sp].image = g_strdup("tlen-desc.png");
	sp++;
	
	tlen_status[sp].status = 0xFFFF;	

}

void Jabber_status_init() 
{
	int sp = 0;
	jabber_status = g_new0(GGaduStatusPrototype, 9);

	jabber_status[sp].status = JABBER_STATUS_AVAILABLE;
	jabber_status[sp].description = g_strdup(_("Available"));
	jabber_status[sp].image = g_strdup("jabber-online.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_CHAT;
	jabber_status[sp].description = g_strdup(_("Free for chat"));
	jabber_status[sp].image = g_strdup("jabber-online.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_AWAY;
	jabber_status[sp].description = g_strdup(_("Away"));
	jabber_status[sp].image = g_strdup("jabber-away.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_XA;
	jabber_status[sp].description = g_strdup(_("eXtended Away"));
	jabber_status[sp].image = g_strdup("jabber-xa.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_DND;
	jabber_status[sp].description = g_strdup(_("DND"));
	jabber_status[sp].image = g_strdup("jabber-dnd.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_UNAVAILABLE;
	jabber_status[sp].description = g_strdup(_("Unavailable"));
	jabber_status[sp].image = g_strdup("jabber-offline.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_DESCR;
	jabber_status[sp].description = g_strdup(_("Set description ..."));
	jabber_status[sp].image = g_strdup("tlen-desc.png");
	sp++;

	jabber_status[sp].status = JABBER_STATUS_ERROR;
	jabber_status[sp].description = g_strdup(_("Error"));
	jabber_status[sp].image = g_strdup("jabber-error.png");
	jabber_status[sp].receive_only = TRUE;
	sp++;
	
	jabber_status[sp].status = 0xFFFF;
}

/* strictly debug stuff */
void timeout_remove()
{
	print_debug("%s : Timeout REMOVED !\n", GGadu_PLUGIN_NAME);				
}

void my_signal_receive(gpointer name, gpointer signal_ptr)
{
    GGaduSignal *signal = (GGaduSignal *) signal_ptr;
	
    print_debug("%s : receive signal %d\n", GGadu_PLUGIN_NAME, signal->name);

    if (signal->name == g_quark_from_static_string("update config"))
    {
	GGaduDialog *d = signal->data;
	gchar* utf = NULL;
		
	if (ggadu_dialog_get_response(d) == GGADU_OK)
	{
	
		GSList *tmplist = ggadu_dialog_get_entries(d);

	    while (tmplist)
	    {
		GGaduKeyValue *kv = (GGaduKeyValue *) tmplist->data;
		switch (kv->key)
		{
			case GGADU_AAWAY_CONFIG_ENABLE_AUTOAWAY:
				print_debug("%s : changing var setting enable-autoaway to %d\n", GGadu_PLUGIN_NAME, kv->value);
				ggadu_config_var_set(handler, "enable", kv->value);
				break;
			case GGADU_AAWAY_CONFIG_INTERVAL:
				print_debug("%s : changing var setting interval to %d\n", GGadu_PLUGIN_NAME, kv->value);
				ggadu_config_var_set(handler, "interval", kv->value);
				break;
			case GGADU_AAWAY_CONFIG_ENABLE_AWAY_MSG:
				print_debug("%s - changing var setting enable_message to %d\n", GGadu_PLUGIN_NAME, kv->value);
				ggadu_config_var_set(handler, "enable_message", kv->value);
				break;
			case GGADU_AAWAY_CONFIG_AWAY_MSG:
				print_debug("%s - changing var setting message to %s\n", GGadu_PLUGIN_NAME, kv->value);
				utf = from_utf8 ("ISO-8859-2", kv->value);
				ggadu_config_var_set(handler, "message", utf);
				break;
			
		}
		tmplist = tmplist->next;
	    }
	    ggadu_config_save(handler);
	    set_configuration();
	}
	g_free(utf);
	GGaduDialog_free(d);
	return;
    }

	
    return;
}

gint set_configuration(void)
{
	ENABLE = GGADU_AAWAY_CONFIG_DEFAULT_ENABLE_AUTOAWAY;
	INTERVAL = GGADU_AAWAY_CONFIG_DEFAULT_INTERVAL;
	ENABLE_MESSAGE = GGADU_AAWAY_CONFIG_DEFAULT_ENABLE_AWAY_MSG;
	MESSAGE = GGADU_AAWAY_CONFIG_DEFAULT_AWAY_MSG;
	
	if (!ggadu_config_var_check(handler, "enable"))
		print_debug("aaway: No enable config found, setting default\n");
    else
		ENABLE = (gint) ggadu_config_var_get(handler, "enable");
		
	if (!ggadu_config_var_check(handler, "interval"))
		print_debug("aaway: No interval config found, setting default\n");
    else
		INTERVAL = (gint) ggadu_config_var_get(handler, "interval");
	
	if (!ggadu_config_var_check(handler, "enable_message"))
		print_debug("aaway: No enable_message config found, setting default\n");
    else
		ENABLE_MESSAGE = (gint) ggadu_config_var_get(handler, "enable_message");
	
	if (!ggadu_config_var_check(handler, "message"))
		print_debug("aaway: No message config found, setting default\n");
    else
		MESSAGE = (gchar*) ggadu_config_var_get(handler, "message");
	
	return 1;
}

gpointer aaway_preferences(gpointer user_data)
{
 	GGaduDialog *d;

    print_debug("%s: Preferences\n", "aaway");

	d = ggadu_dialog_new(GGADU_DIALOG_CONFIG,_("Auto-Away Preferences"),"update config");

    gchar* utf = NULL;
	ggadu_dialog_add_entry(d, GGADU_AAWAY_CONFIG_ENABLE_AUTOAWAY, _("Enable auto-away"), VAR_BOOL, (gpointer) ggadu_config_var_get(handler,"enable"), VAR_FLAG_NONE);
    ggadu_dialog_add_entry(d, GGADU_AAWAY_CONFIG_INTERVAL, _("Auto away after time (minutes)"), VAR_INT, (gpointer) ggadu_config_var_get(handler,"interval"), VAR_FLAG_NONE);
    ggadu_dialog_add_entry(d, GGADU_AAWAY_CONFIG_ENABLE_AWAY_MSG, _("Enable away message"), VAR_BOOL, (gpointer) ggadu_config_var_get(handler,"enable_message"), VAR_FLAG_NONE);    
	utf = to_utf8 ("ISO-8859-2", ggadu_config_var_get (handler, "message"));
	ggadu_dialog_add_entry(d, GGADU_AAWAY_CONFIG_AWAY_MSG, _("Away message (%s-time)"), VAR_STR, utf, VAR_FLAG_NONE);	

    signal_emit(GGadu_PLUGIN_NAME, "gui show dialog", d, "main-gui");

    return NULL;
}

GGaduMenu *build_plugin_menu()
{
    GGaduMenu *root = ggadu_menu_create();
    GGaduMenu *item_gg = ggadu_menu_add_item(root, "Auto-Away", NULL, NULL);
    ggadu_menu_add_submenu(item_gg, ggadu_menu_new_item(_("Preferences"), aaway_preferences, NULL));
	
    return root;
}

void start_plugin()
{
    print_debug("%s : start_plugin\n", GGadu_PLUGIN_NAME);

    /* Menu stuff */
    print_debug("%s : Create Menu\n", GGadu_PLUGIN_NAME);
    menu_pluginmenu = build_plugin_menu();
    signal_emit(GGadu_PLUGIN_NAME, "gui register menu", menu_pluginmenu, "main-gui");
    
	register_signal(handler, "update config");

    GG_status_init();
    Tlen_status_init();
    Jabber_status_init();

	print_debug("%s : Start Timer\n", GGadu_PLUGIN_NAME);	
	timer_handle = g_timeout_add_full(G_PRIORITY_DEFAULT_IDLE, 2000, check_idle_time, NULL, timeout_remove);
}



GGaduPlugin *initialize_plugin(gpointer conf_ptr)
{
    gchar *this_configdir = NULL;

    print_debug("%s : initialize\n", GGadu_PLUGIN_NAME);

    GGadu_PLUGIN_ACTIVATE(conf_ptr);

    handler = (GGaduPlugin *) register_plugin(GGadu_PLUGIN_NAME, _("Auto Away"));

    print_debug("%s : READ CONFIGURATION\n", GGadu_PLUGIN_NAME);

    if (g_getenv("HOME_ETC"))
		this_configdir = g_build_filename(g_getenv("HOME_ETC"), "gg2", NULL);
    else
		this_configdir = g_build_filename(g_get_home_dir(), ".gg2", NULL);

    ggadu_config_set_filename((GGaduPlugin *) handler, g_build_filename(this_configdir, "aaway", NULL));

    g_free(this_configdir);
	
    ggadu_config_var_add(handler, "enable", VAR_BOOL);
    ggadu_config_var_add(handler, "interval", VAR_INT);
    ggadu_config_var_add(handler, "enable_message", VAR_BOOL);	
    ggadu_config_var_add(handler, "message", VAR_STR);
	
    if (!ggadu_config_read(handler))
		g_warning(_("Unable to read configuration file for plugin %s"), "aaway");
    
	set_configuration();
	
    register_signal_receiver((GGaduPlugin *) handler, (signal_func_ptr) my_signal_receive);

    return handler;
}

void destroy_plugin()
{
    print_debug("destroy_plugin %s\n", GGadu_PLUGIN_NAME);

    if (menu_pluginmenu)
    {
		signal_emit(GGadu_PLUGIN_NAME, "gui unregister menu", menu_pluginmenu, "main-gui");
		ggadu_menu_free(menu_pluginmenu);
    }
	
	if (timer_handle)
	{
		g_source_remove(timer_handle);
	}

}
