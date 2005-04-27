/*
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
 
#include <stdlib.h>
#include <stdio.h>

#include "xmms/xmmsctrl.h"

#include "gg2_core.h"

#define USTAW_TLEN   1
#define USTAW_GG     2
#define USTAW_JABBER 3

GGaduPlugin *handler;
GGaduStatusPrototype *sp;
gpointer s;

GGaduMenu *menu;

gint timer = -1, gg_current_status, gg_last_status, tlen_current_status, tlen_last_status, jabber_current_status, jabber_last_status;
gint  xmms_pos;
gchar *desc = NULL, *last_desc;
gboolean tlen_set = FALSE, gg_set = FALSE, jabber_set = FALSE;

GGadu_PLUGIN_INIT("XMMS status", GGADU_PLUGIN_TYPE_MISC);

 
void set_GG(guint nth) // ustawia status dla GG
{
	GGaduPlugin *plugin = find_plugin_by_name("gadu-gadu");
	GGaduProtocol *protocol = plugin->plugin_data;
	GGaduStatusPrototype *sp2;
	sp = signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, plugin->name);
	GSList *status;
	
	if(ggadu_is_in_status(sp->status, protocol->online_status))
	{
		status = g_slist_nth(protocol->online_status, nth);
		sp2 = ggadu_find_status_prototype(protocol,(gint)status->data);
	}
	else if(ggadu_is_in_status(sp->status, protocol->away_status))
	{
		status = g_slist_nth(protocol->away_status, nth);
		sp2 = ggadu_find_status_prototype(protocol,(gint)status->data);
	}
	else if(ggadu_is_in_status(sp->status, protocol->offline_status))
	{
		status = g_slist_nth(protocol->offline_status, nth);
		sp2 = ggadu_find_status_prototype(protocol,(gint)status->data);
	}
	if(nth == 1) sp2->status_description = g_strdup(desc);
	else sp2->status_description = NULL;
	signal_emit_full(GGadu_PLUGIN_NAME, "change status",sp2, "gadu-gadu", GGaduStatusPrototype_free);
	gg_last_status = gg_current_status;
}

void set_Tlen() //ustawia status dla Tlen
{
	GGaduPlugin *plugin = find_plugin_by_name("tlen");
	GGaduStatusPrototype *sp2;
	sp = signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, plugin->name);
	sp2 = ggadu_find_status_prototype(plugin->plugin_data,(gint)sp->status);
	sp2->status_description = g_strdup(desc);
	signal_emit_full(GGadu_PLUGIN_NAME, "change status",sp2, "tlen", GGaduStatusPrototype_free);
	tlen_last_status = tlen_current_status;
}

void set_Jabber() //ustawia status dla Jabbera
{
	GGaduPlugin *plugin = find_plugin_by_name("jabber");
	GGaduStatusPrototype *sp2;
	sp = signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, plugin->name);
	sp2 = ggadu_find_status_prototype(plugin->plugin_data,(gint)sp->status);
	sp2->status_description = g_strdup(desc);
	signal_emit_full(GGadu_PLUGIN_NAME, "change status",sp2, "jabber", GGaduStatusPrototype_free);
	jabber_last_status = jabber_current_status;
}

gboolean check(gpointer data) //sprawdza czy utwor lub status sie zmienil
{
    if(xmms_remote_is_playing(0))
    {
    	xmms_pos = xmms_remote_get_playlist_pos(0);
    	desc = g_strdup(xmms_remote_get_playlist_title(0,xmms_pos));
	
	if(gg_set == TRUE)
	{
		 sp = signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, "gadu-gadu");
		 gg_current_status = sp->status;
	}
	if(tlen_set == TRUE)
	{
		sp = signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, "tlen");
		tlen_current_status = sp->status;
	}
	if(jabber_set == TRUE)
	{
		sp = signal_emit(GGadu_PLUGIN_NAME, "get current status", NULL, "jabber");
		jabber_current_status = sp->status;
	}
	
    	if(!last_desc || (g_strcasecmp(desc,last_desc)!= 0) || (tlen_last_status != tlen_current_status) || (gg_last_status != gg_current_status) || ((jabber_last_status != jabber_current_status) && (1 < jabber_current_status <= 5)))
    	{
		if(gg_set == TRUE) set_GG(1);
		if(tlen_set == TRUE) set_Tlen();
		if(jabber_set == TRUE) set_Jabber();
  	}
	if(last_desc) g_free(last_desc);
  	last_desc = g_strdup(desc);
	g_free(desc);
    }
    else if(last_desc) //czyszczenie po zakonczeniu XMMS
    {
	print_debug("%s : Cleaning...\n", GGadu_PLUGIN_NAME);
	g_free(last_desc);
	last_desc = NULL;
	desc = g_strdup("");

	if(gg_set == TRUE) set_GG(0);
	if(tlen_set == TRUE) set_Tlen();
	if(jabber_set == TRUE) set_Jabber();
	g_free(desc);
    }

    return TRUE;
}

gpointer preferences(gpointer user_data)
{
    GGaduDialog *d;

    print_debug("%s : Preferences\n", GGadu_PLUGIN_NAME);

    d = ggadu_dialog_new(GGADU_DIALOG_CONFIG, _("Ustawienia XMMS status"), "config");
    ggadu_dialog_add_entry(d, USTAW_TLEN, _("Tlen"), VAR_BOOL, (gpointer) ggadu_config_var_get(handler, "tlen"), VAR_FLAG_NONE);
    ggadu_dialog_add_entry(d, USTAW_GG, _("GaduGadu"), VAR_BOOL, (gpointer) ggadu_config_var_get(handler, "gadugadu"), VAR_FLAG_NONE);
    ggadu_dialog_add_entry(d, USTAW_JABBER, _("Jabber"), VAR_BOOL, (gpointer) ggadu_config_var_get(handler, "jabber"), VAR_FLAG_NONE);
    
    signal_emit(GGadu_PLUGIN_NAME, "gui show dialog", d, "main-gui");

    return NULL;
} 

GGaduMenu *menuf()
{
    GGaduMenu *root = ggadu_menu_create();
    GGaduMenu *item = ggadu_menu_add_item(root, "XMMS status", NULL, NULL);

    ggadu_menu_add_submenu(item, ggadu_menu_new_item(_("Ustawienia"), preferences, NULL));
   
    return root;
}

void signal_receive(gpointer name, gpointer signal_ptr)
{
    GGaduSignal *signal = (GGaduSignal *) signal_ptr;

    print_debug("%s : received signal %d\n", GGadu_PLUGIN_NAME, signal->name);

    if (signal->name == g_quark_from_static_string("config"))
    {
	GGaduDialog *d = signal->data;
	GSList *tmplist = d->optlist;

	if (d->response == GGADU_OK)
	{
	    while (tmplist) 
	    {
		GGaduKeyValue *kv = (GGaduKeyValue *) tmplist->data;
		switch (kv->key)
		{
		case USTAW_TLEN:
		    print_debug("change var tlen to %d\n", kv->value);
		    ggadu_config_var_set(handler, "tlen", kv->value);
		    tlen_set = (gboolean)kv->value;
		    break;
		case USTAW_GG:
		    print_debug("change var gg to %d\n", kv->value);
		    ggadu_config_var_set(handler, "gadugadu", kv->value);
		    gg_set = (gboolean)kv->value;
		    break;
		    
		case USTAW_JABBER:
		    print_debug("change var jabber to %d\n", kv->value);
		    ggadu_config_var_set(handler, "jabber", kv->value);
		    jabber_set = (gboolean)kv->value;
		    break;
		
		}
		tmplist = tmplist->next;
	    }
	    ggadu_config_save(handler);
	}
	GGaduDialog_free(d);

	return;
    }
}

GGaduPlugin *initialize_plugin(gpointer conf_ptr)
{
    gchar *this_configdir = NULL;
    print_debug("%s : initialize\n", GGadu_PLUGIN_NAME);
    GGadu_PLUGIN_ACTIVATE(conf_ptr);
    handler = (GGaduPlugin *) register_plugin(GGadu_PLUGIN_NAME, _("XMMS status"));
    print_debug("%s : read configuration\n", GGadu_PLUGIN_NAME);
    if (g_getenv("CONFIG_DIR"))
	this_configdir = g_build_filename(g_get_home_dir(), g_getenv("CONFIG_DIR"), "gg2", NULL);
    else
	this_configdir = g_build_filename(g_get_home_dir(), ".gg2", NULL);
    ggadu_config_set_filename((GGaduPlugin *) handler, g_build_filename(this_configdir, "XMMS_status", NULL));

    g_free(this_configdir);

    ggadu_config_var_add(handler, "tlen", VAR_BOOL);
    ggadu_config_var_add(handler, "gadugadu", VAR_BOOL);
    ggadu_config_var_add(handler, "jabber", VAR_BOOL);
           
    if (!ggadu_config_read(handler))
	g_warning(_("Unable to read config file for plugin xmms_status"));

    register_signal_receiver((GGaduPlugin *) handler, (signal_func_ptr) signal_receive);

    return handler;
}

void start_plugin()
{
    print_debug("%s : start_plugin\n", GGadu_PLUGIN_NAME);
    register_signal(handler, "config");
    print_debug("%s : create menu\n", GGadu_PLUGIN_NAME);
    menu = menuf();
    signal_emit(GGadu_PLUGIN_NAME, "gui register menu", menu, "main-gui");
    
    tlen_set = (gboolean)ggadu_config_var_get(handler, "tlen");
    gg_set = (gboolean)ggadu_config_var_get(handler, "gadugadu");
    jabber_set = (gboolean)ggadu_config_var_get(handler, "jabber");
    
    if (timer != -1)
	g_source_remove(timer);
	timer = g_timeout_add(10000, check, NULL);
	print_debug("%s : Timer ID set to %d\n", GGadu_PLUGIN_NAME, timer);
    
}

void destroy_plugin()
{
    print_debug("destroy_plugin %s\n", GGadu_PLUGIN_NAME);
    if (timer != -1)
	g_source_remove(timer);

    if (menu)
    {
	signal_emit(GGadu_PLUGIN_NAME, "gui unregister menu", menu, "main-gui");
	ggadu_menu_free(menu);
    }
}
