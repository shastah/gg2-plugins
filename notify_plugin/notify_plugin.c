/* 
 * Notify plugin for GNU Gadu 2 
 * 
 * Copyright (C) 2003-2005 GNU Gadu Team 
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

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#include <glib.h>
#include <string.h>
#include <stdlib.h>
#include <gtk/gtk.h>
#include <gdk/gdkx.h>
#include <X11/Xlib.h>
#include <gg2_core.h>

#include "notify_plugin.h"


GGaduPlugin *handler = NULL;

static gchar *this_configdir = NULL;

static GdkColor clFontColor = { 0 , 0 , 0 , 0 };
static GdkColor clBackground = { 0 , 65535 , 65535 , 65535 };

static GSList * user_list = NULL;


#define NOTIFY_WINDOW_HEIGHT 	20
#define NOTIFY_WINDOW_MAX_WIDTH 300
#define MAX_NOTIFY_WINDOW 		10
#define NOTIFY_BOTTOM_MARGIN	20
#define NOTIFY_RIGHT_MARGIN		20

struct nWindow * notify_windows[MAX_NOTIFY_WINDOW];
	
//=======================================================================================
GGadu_PLUGIN_INIT("notify", GGADU_PLUGIN_TYPE_MISC);
//================================ PRIVATE STUFF ========================================
static gint button_event (GtkWidget *widget, GdkEventExpose *event)
{
	int i;
	
	for ( i = 0 ; i < MAX_NOTIFY_WINDOW ; i++)
	{
		if ( notify_windows[i] && ( notify_windows[i]->window == widget ))
		{
			if ( notify_windows[i]->user->id )
			{
				GGaduMsg * message = g_new0(GGaduMsg,1);
				message->message = NULL;
				message->id = g_strdup(notify_windows[i]->user->id);
				message->class = GGADU_CLASS_CHAT;
				signal_emit(notify_windows[i]->user->protocol,"gui msg receive",message,"main-gui");
			}
			else
			{
				signal_emit_full(GGadu_PLUGIN_NAME, "gui show invisible chats", NULL, "main-gui", NULL);
			}
		}
	}


	return FALSE;
}

gboolean destroy_window(gpointer data)
{
	struct nWindow * window = data;
	int i;
	
	for ( i = 0 ; i < MAX_NOTIFY_WINDOW ; i++)
	{
		if ( notify_windows[i] && ( notify_windows[i] == window ))
		{	
			notify_windows[i] = NULL;
			gtk_widget_hide( window->window );
			gtk_widget_destroy(window->window );
			g_object_unref(window->store_map);
			g_object_unref(window->gc);
			free( window );
			return FALSE;
		}
	}
	
	return FALSE;
}

static gint redraw_event (GtkWidget *widget, GdkEventExpose *event)
{
	int i;
	for ( i = 0 ; i < MAX_NOTIFY_WINDOW ; i++)
	{
		if ( notify_windows[i] && notify_windows[i]->window == widget )
		{	
			gdk_draw_drawable(notify_windows[i]->window->window, notify_windows[i]->gc, notify_windows[i]->store_map, 0, 0, 0, 0, -1, -1);
			return FALSE;
		}
	}
	return FALSE;
}

//zaladuj rysunek subdir -podkatalog PACKAGE_DATA_DIR
GdkPixbuf *notify_create_pixbuf(const gchar * directory, const gchar * filename)
{
	gchar *path = NULL;
	GdkPixbuf *pixbuf = NULL;

	path = ggadu_get_image_path(directory, filename);

	print_debug("notify_create_pixbuf %s",path);
	pixbuf = gdk_pixbuf_new_from_file(path, NULL);
	g_free(path);
	return pixbuf;

}


void create_notify_window( gchar * message, struct nContact * user,	gchar * image_name)
{
	
	struct nWindow * nwindow = NULL;
	PangoLayout * pText;
	GdkPixbuf * image;
	int width = 0 ,height = 0,  i, left = 0 , top = 0 ;

// nie ma miejca na nowe okienka
	if ( notify_windows[MAX_NOTIFY_WINDOW - 1 ] ) return;

	nwindow = g_new0(struct nWindow, 1);

	left = gdk_screen_width();
	top = gdk_screen_height();

	nwindow->window = gtk_window_new(GTK_WINDOW_POPUP);
	gtk_window_set_decorated (GTK_WINDOW(nwindow->window),FALSE);
	gtk_widget_set_size_request(nwindow->window, 300, NOTIFY_WINDOW_HEIGHT);
	gtk_widget_set_app_paintable(nwindow->window, TRUE);
	gtk_widget_set_events(nwindow->window, GDK_BUTTON_PRESS_MASK | GDK_EXPOSURE_MASK);	
	gtk_window_stick(GTK_WINDOW(nwindow->window));
	gtk_signal_connect (GTK_OBJECT (nwindow->window), "expose_event", (GtkSignalFunc) redraw_event, NULL);
	if ( user )
		gtk_signal_connect (GTK_OBJECT (nwindow->window), "button_press_event", (GtkSignalFunc) button_event, NULL);
							
	gtk_widget_realize(nwindow->window);
	
	nwindow->gc = gdk_gc_new(nwindow->window->window);
	
	gtk_widget_modify_font(nwindow->window, pango_font_description_from_string(ggadu_config_var_get(handler, "userfont")));

	pText = gtk_widget_create_pango_layout(nwindow->window, message);	
	pango_layout_get_pixel_size (pText,&width,&height);	

	width = ( width + 28  > NOTIFY_WINDOW_MAX_WIDTH ) ? NOTIFY_WINDOW_MAX_WIDTH : width + 28;
	gtk_widget_set_size_request(nwindow->window, width, 20);
	
// tworzymy pixmape z ktorej bedziemy kopiowac
	nwindow->store_map = gdk_pixmap_new(nwindow->window->window, width, 20, -1);
	
	gdk_gc_set_rgb_fg_color(nwindow->gc, &clBackground);
	gdk_draw_rectangle(nwindow->store_map, nwindow->gc , TRUE , 0 , 0 , -1 , -1 );
	gdk_gc_set_rgb_fg_color(nwindow->gc, &clFontColor);

	gdk_draw_layout( nwindow->store_map, nwindow->gc , 24 , 2 , pText );

// pixmapa z ikona
	if (image_name)
	{
		image = notify_create_pixbuf("rozgwiazda",image_name);
		if (image)
		{
			gdk_draw_pixbuf(nwindow->store_map, nwindow->gc,image, 0 , 0 , 4 , 2 , -1 , -1 , GDK_RGB_DITHER_NONE, 0 , 0);
			g_object_unref(image);
		}
	}

// obramowanie
	gdk_draw_line(nwindow->store_map, nwindow->gc, 0 , 0 , 0 , NOTIFY_WINDOW_HEIGHT - 1);
	gdk_draw_line(nwindow->store_map, nwindow->gc, 0 , 0 , width - 1 , 0 );	
	gdk_draw_line(nwindow->store_map, nwindow->gc, 0 , NOTIFY_WINDOW_HEIGHT - 1, width - 1 , NOTIFY_WINDOW_HEIGHT - 1);	
	gdk_draw_line(nwindow->store_map, nwindow->gc, width - 1  , 0 , width - 1 , NOTIFY_WINDOW_HEIGHT - 1);	
	
	for ( i = MAX_NOTIFY_WINDOW - 1; i > 0  ; i-- )
	{
		int top2,left2;
		notify_windows[i] = notify_windows[i-1];
		if ( notify_windows[i] )
		{
			gtk_window_get_position(GTK_WINDOW(notify_windows[i]->window), &left2,&top2);
			gtk_window_move(GTK_WINDOW(notify_windows[i]->window),left2,top2 - 22);
			redraw_event(notify_windows[i]->window ,NULL);
		}
	}
	
	top = top - NOTIFY_BOTTOM_MARGIN - NOTIFY_WINDOW_HEIGHT;
	left = left - NOTIFY_RIGHT_MARGIN - width;
	
	gtk_window_move(GTK_WINDOW(nwindow->window),left,top);
	
	redraw_event( nwindow->window, NULL);

	nwindow->user = user;
	notify_windows[0] = nwindow;
	
	gtk_widget_show_all( nwindow->window );

	g_object_unref(pText);
	
	g_timeout_add((int)ggadu_config_var_get(handler, "timeout") * 1000 , destroy_window , nwindow);
	
}

struct nContact * find_user(gchar * protocol, GGaduContact *k)
{
	GSList * tmp = user_list;

	while ( tmp )
	{
		struct nContact * user = (struct nContact *) tmp->data;

		if (
				( ggadu_strcasecmp( protocol , user->protocol ) == 0 ) &&
				( ggadu_strcasecmp( k->id , user->id ) == 0 ) &&
				( ggadu_strcasecmp( k->nick , user->nick ) == 0 )
		   )
		{
			return user;
		}
		
		tmp = tmp->next;
	}
	
	return NULL;
}


//================================ MAIN STUFF ===========================================

void notify_callback(gchar * repo_name, gpointer key, gint actions)
{
	GGaduProtocol *p = NULL;
	gpointer key2 = NULL, index = NULL;
	GGaduContact *k = NULL;
	gchar *utf;
	int user_status;
	struct nContact * user = NULL;
	gchar opis[200];
	
	
	print_debug("%s : notify on protocol %s\n", GGadu_PLUGIN_NAME, repo_name);
	
	/* stop if unknown contact */
	if ((k = ggadu_repo_find_value(repo_name, key)) == NULL)
		return;

	/* find protocol in repo */
	index = ggadu_repo_value_first("_protocols_", REPO_VALUE_PROTOCOL, (gpointer *) & key2);
	while (index)
	{
		p = ggadu_repo_find_value("_protocols_", key2);
		utf = to_utf8("ISO-8859-2", p->display_name);
		if (!ggadu_strcasecmp(utf, repo_name))
			break;

		index = ggadu_repo_value_next("_protocols_", REPO_VALUE_PROTOCOL, (gpointer *) & key2, index);
	}

	if (!index)
		return;		/* unknown protocol */

	if (g_slist_find(p->offline_status, (gint *) k->status) != NULL)
		user_status = GGADU_NOTIFY_STATUS_OFFLINE;
	else
		user_status = GGADU_NOTIFY_STATUS_VISIBLE;

	/* find user */
	user = find_user( repo_name , k );

	if ( user_status == GGADU_NOTIFY_STATUS_OFFLINE )
	{
// jak go nie ma a status pokazal offline - to nas nie obchodzi
		if ( user )
			user->status = GGADU_NOTIFY_STATUS_OFFLINE;

		return;
	}

// jak nie ma usera dodajemy
	if ( !user )
	{
		user = g_new0(struct nContact, 1);
		user_list = g_slist_append( user_list , user );
	}
	
	user->protocol = g_strdup(repo_name);
	user->id = g_strdup(k->id);
	user->nick = g_strdup(k->nick);

	if (user->status != GGADU_NOTIFY_STATUS_VISIBLE )
	{
		GSList * tmp = p->statuslist;
		char * image_name = NULL;
		user->status = GGADU_NOTIFY_STATUS_VISIBLE;

		while (tmp)
		{
			GGaduStatusPrototype *sp = tmp->data;

			if (sp->status == k->status)
			{
				image_name = sp->image;
				break;
			}

			tmp = tmp->next;
		}

// nic tylko malnac okienko ...
		snprintf(opis , 199 , "%s (%s)"  , k->nick , k->id);
		opis[199] = 0;
		create_notify_window( opis , user , image_name);
	}
}

void my_signal_receive(gpointer name, gpointer signal_ptr)
{
	GGaduSignal *signal = (GGaduSignal *) signal_ptr;
//	GSList *sigdata = (GSList *) signal->data;

	print_debug("%s : receive signal %d %s\n", GGadu_PLUGIN_NAME, signal->name, g_quark_to_string(signal->name));
	
	/* update config */
	if (signal->name == g_quark_from_static_string("update config"))
	{
		GGaduDialog *dialog = signal->data;
		GSList *tmplist = ggadu_dialog_get_entries(dialog); 
								
		if (ggadu_dialog_get_response(dialog) == GGADU_OK)
		{
			while (tmplist)
			{
				GGaduKeyValue *kv = (GGaduKeyValue *) tmplist->data;

				switch (kv->key)
				{

					case GGADU_NOTIFY_USERFONT:
					print_debug("changing var setting userfont to %s\n", kv->value);
					ggadu_config_var_set(handler, "userfont", kv->value);
					break; 		

					case GGADU_NOTIFY_FONTCOLOR:
					print_debug("changing var setting font color to %s\n", kv->value);
					ggadu_config_var_set(handler, "fontcolor", kv->value);
					gdk_color_parse (kv->value, &clFontColor);
					break;

					case GGADU_NOTIFY_BACKCOLOR:
					print_debug("changing var setting back color to %s\n", kv->value);
					ggadu_config_var_set(handler, "backcolor", kv->value);
					gdk_color_parse (kv->value, &clBackground);
					break;

					case GGADU_NOTIFY_TIMEOUT:
					print_debug("changing var setting timeout to %d\n", kv->value);
					ggadu_config_var_set(handler, "timeout", kv->value);
					break;

				}
				
				tmplist = tmplist->next;
			}
			
			ggadu_config_save(handler);

		}
		return;
	}

	/* show message */
	if (signal->name == g_quark_from_static_string("notify show message"))
	{
		gchar * message = signal->data;
		create_notify_window( message , NULL , "new-msg.gif");
		return;
	}

	/* new message */
	if (signal->name == g_quark_from_static_string("docklet set icon"))
	{
		gchar *filename = g_strdup(g_slist_nth_data(signal->data, 1));
		gchar *msg = g_strdup(g_slist_nth_data(signal->data, 2));
		create_notify_window( msg , user_list->data , filename);
		g_free(filename);
		g_free(msg);
		return;
	}

}

gpointer user_preferences_action(gpointer user_data)
{
	GGaduDialog *dialog = ggadu_dialog_new(GGADU_DIALOG_CONFIG, _("Notify plugin configuration"), "update config"); 
	
	ggadu_dialog_add_entry(dialog, GGADU_NOTIFY_USERFONT, _("User status font"), VAR_FONT_CHOOSER, ggadu_config_var_get(handler, "userfont"), VAR_FLAG_NONE);
	ggadu_dialog_add_entry(dialog, GGADU_NOTIFY_FONTCOLOR, _("Status color"), VAR_COLOUR_CHOOSER, ggadu_config_var_get(handler, "fontcolor"), VAR_FLAG_NONE);
	ggadu_dialog_add_entry(dialog, GGADU_NOTIFY_BACKCOLOR, _("Background color"), VAR_COLOUR_CHOOSER, ggadu_config_var_get(handler, "backcolor"), VAR_FLAG_NONE);
	ggadu_dialog_add_entry(dialog, GGADU_NOTIFY_TIMEOUT, _("Timeout (s)"), VAR_INT, ggadu_config_var_get(handler, "timeout"), VAR_FLAG_NONE);


	signal_emit(GGadu_PLUGIN_NAME, "gui show dialog", dialog, "main-gui"); 	

	return NULL;	
}

	
//================================= PLUGIN STUFF ==========================================
//Koñczy pracê plugina, funkcja exportowana - musi byc
void destroy_plugin()
{
	print_debug("destroy_plugin %s\n", GGadu_PLUGIN_NAME);
}

//Funkcja startowa pluginu, exportowana,musi byc
void start_plugin()
{
	struct nContact * user;
	
	//ustwawiamy kolory
	gdk_color_parse (ggadu_config_var_get(handler, "fontcolor"), &clFontColor);
	gdk_color_parse (ggadu_config_var_get(handler, "backcolor"), &clBackground);

	//rejestracja sygnalow
	register_signal(handler, "update config");
	register_signal(handler, "notify show message");
	register_signal(handler, "docklet set icon");	

	ggadu_repo_watch_add(NULL, REPO_ACTION_VALUE_CHANGE, REPO_VALUE_CONTACT, notify_callback);

	GGaduMenu *root = ggadu_menu_create();
	GGaduMenu *item_tl = ggadu_menu_add_item(root, "_Notify", NULL, NULL);

	ggadu_menu_add_submenu(item_tl, ggadu_menu_new_item(_("_Preferences"), user_preferences_action, NULL));

	signal_emit(GGadu_PLUGIN_NAME, "gui register menu", root, "main-gui");

// pusty gosc oznaczajacy ze nalezy pokazac wsie ukryte okienka
	user = g_new0(struct nContact, 1);
	user_list = g_slist_append(user_list,user);
}

/* Initialize notify plugin. Return plugin handler */
GGaduPlugin *initialize_plugin(gpointer conf_ptr)
{
	gchar *path = NULL;
	print_debug("%s : initialize\n", GGadu_PLUGIN_NAME);

	gtk_init(NULL, NULL);
	GGadu_PLUGIN_ACTIVATE(conf_ptr);	/* It must be here */
	handler = (GGaduPlugin *) register_plugin(GGadu_PLUGIN_NAME, _("Notify"));
	register_signal_receiver((GGaduPlugin *) handler, (signal_func_ptr) my_signal_receive);

	if (g_getenv("HOME_ETC"))
		this_configdir = g_build_filename(g_getenv("HOME_ETC"), "gg2", NULL);
	else
		this_configdir = g_build_filename(g_get_home_dir(), ".gg2", NULL);

	path = g_build_filename(this_configdir, "notify", NULL);
	ggadu_config_set_filename((GGaduPlugin *) handler, path);
	g_free(path);

	ggadu_config_var_add_with_default(handler, "userfont", VAR_STR, "Sans 10");
	ggadu_config_var_add_with_default(handler, "fontcolor", VAR_STR, "#0B0B0B");
	ggadu_config_var_add_with_default(handler, "backcolor", VAR_STR, "#FFFFFF");
	ggadu_config_var_add_with_default(handler, "timeout", VAR_INT, (gpointer) 5);	
	
	if (!ggadu_config_read(handler))
		g_warning(_("Unable to read configuration file for plugin %s"), GGadu_PLUGIN_NAME);

	memset( notify_windows, 0 , sizeof( notify_windows ));

	return handler;
}
