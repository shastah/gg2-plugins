/* $Id: tlen2_plugin.c,v 1.5 2004/01/29 06:48:53 maticompxp Exp $ */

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

#include "tlen2_plugin.h"

static gchar *this_configdir = NULL;

gchar *login;
gchar *password;

GGaduPlugin *handler;
GGaduProtocol *p;
TlenConnection *tconn;

int loginstatus;

extern GGaduConfig *config;

GGadu_PLUGIN_INIT ("tlen2", GGADU_PLUGIN_TYPE_PROTOCOL);

/* ACTIONS */

gpointer user_preferences_action (gpointer user_data)
{
  GGaduDialog *d = ggadu_dialog_new ();
  GSList *statuslist_names = NULL;
  GSList *tmplist = p->statuslist;

  while (tmplist)
  {
    GGaduStatusPrototype *sp = tmplist->data;
    if ((!sp->receive_only) && (sp->status != TLEN_PRESENCE_UNAVAILABLE) && (sp->status != TLEN_PRESENCE_DESC))
      statuslist_names = g_slist_append (statuslist_names, sp->description);
    if (sp->status == (gint) ggadu_config_var_get (handler, "autoconnect_status"))
      statuslist_names = g_slist_prepend (statuslist_names, sp->description);

    tmplist = tmplist->next;
  }

  ggadu_dialog_set_title (d, _("Tlen2 plugin configuration"));
  ggadu_dialog_callback_signal (d, "update config");
  ggadu_dialog_set_type (d, GGADU_DIALOG_CONFIG);

  ggadu_dialog_add_entry (&(d->optlist), GGADU_TLEN_UIN, _("Tlen login"), VAR_STR, ggadu_config_var_get(handler, "login"), VAR_FLAG_NONE);
  ggadu_dialog_add_entry (&(d->optlist), GGADU_TLEN_PASSWORD, _("Password"), VAR_STR, ggadu_config_var_get(handler, "password"), VAR_FLAG_PASSWORD);
  ggadu_dialog_add_entry (&(d->optlist), GGADU_TLEN_AUTOCONNECT, _("Autoconnect on startup"), VAR_BOOL, ggadu_config_var_get(handler, "autoconnect"), VAR_FLAG_NONE);
  ggadu_dialog_add_entry (&(d->optlist), GGADU_TLEN_AUTOCONNECT_STATUS, _("Autoconnect status"), VAR_LIST, statuslist_names, VAR_FLAG_NONE);

  signal_emit (GGadu_PLUGIN_NAME, "gui show dialog", d, "main-gui");

  return NULL;
}

/* EVENT HANDLER */

void event_cb (TlenConnection * tc)
{
  TlenEvent *ev;
  GGaduMsg *msg;
  GSList *roster;
  GGaduContact *k;
  TlenRosterItem *item;

  if (tc)
  {
    while ((ev = tlen_event_get (tc)))
    {
      switch (ev->type)
      {
        case TLEN_EVENT_LOGGED:
          tlen_roster_get (tc);
          break;
        case TLEN_EVENT_CONNECTION_FAILED:
          print_debug ("%s : Event connection failed\n", GGadu_PLUGIN_NAME);
          signal_emit (GGadu_PLUGIN_NAME, "gui show warning", g_strdup(_("Connection failed")), "main-gui");
          tlen_connection_close (tc);
          break;
        case TLEN_EVENT_DISCONNECTED:
          print_debug ("%s : Event disconnected\n", GGadu_PLUGIN_NAME);
          tlen_connection_delete (tc);
          tconn = NULL;
          break;
        case TLEN_EVENT_UNAUTHORIZED:
          print_debug ("%s : Event unauthorized\n", GGadu_PLUGIN_NAME);
          signal_emit (GGadu_PLUGIN_NAME, "gui show warning", g_strdup(_("Unauthorized")), "main-gui");
          tlen_connection_close (tc);
          break;        
        case TLEN_EVENT_MESSAGE:
          msg = g_new0 (GGaduMsg, 1);
          msg->id = g_strdup_printf ("%s", TLEN_EVENT_MESSAGE (ev)->from);
          msg->class = TLEN_EVENT_MESSAGE (ev)->type;
          msg->message = to_utf8 ("ISO-8859-2", TLEN_EVENT_MESSAGE (ev)->body);
          signal_emit (GGadu_PLUGIN_NAME, "gui msg receive", msg, "main-gui");

          if (ggadu_config_var_get (handler, "log"))
          {
            gchar *line = g_strdup_printf ("\n:: %s (%s) ::\n%s\n", msg->id, get_timestamp(msg->time), msg->message);
            ggadu_tlen_save_history (msg->id, line);
            g_free (line);
          }

          break;
        case TLEN_EVENT_PRESENCE:
          if ((k = ggadu_repo_find_value ("tlen2", ggadu_repo_key_from_string (TLEN_EVENT_PRESENCE (ev)->from))))
          {
            k->status = TLEN_EVENT_PRESENCE (ev)->status;;
            k->status_descr = ggadu_convert ("ISO-8859-2", "UTF-8", TLEN_EVENT_PRESENCE (ev)->description);
            ggadu_repo_change_value ("tlen2", ggadu_repo_key_from_string (k->id), k, REPO_VALUE_DC);              
            print_debug ("%s : status for %s changed\n", GGadu_PLUGIN_NAME, k->id);            
          }
          break;
        case TLEN_EVENT_ROSTER:
          roster = TLEN_EVENT_ROSTER (ev)->list;

          while (roster)
          {
            item = (TlenRosterItem *) roster->data;

            if (item)
            {
              k = g_new0 (GGaduContact, 1);
              k->id = g_strdup (item->jid);
              k->nick = to_utf8 ("ISO-8859-2", item->name);
              k->status = TLEN_PRESENCE_UNAVAILABLE;
              ggadu_repo_add_value ("tlen2", ggadu_repo_key_from_string (k->id), k, REPO_VALUE_CONTACT);
            }
            roster = roster->next;
          }

          tlen_presence (tc, loginstatus ? loginstatus : TLEN_PRESENCE_AVAILABLE, NULL);
          signal_emit (GGadu_PLUGIN_NAME, "gui status changed", (gpointer)loginstatus ? (gpointer)loginstatus : (gpointer)TLEN_PRESENCE_AVAILABLE, "main-gui");
          signal_emit (GGadu_PLUGIN_NAME, "gui send userlist", NULL, "main-gui");
          break;
        default:
          print_debug ("Some libtlen2 event, which is not yet parsed\n", GGadu_PLUGIN_NAME);
          break;
      }
      tlen_event_free (ev);
    }
  }
  
}

/* CONNECTION OPEN */
void my_tlen_connection_open ()
{
  if (!tconn)
  {
    print_debug ("%s : connecting...", GGadu_PLUGIN_NAME);
    tconn = tlen_connection_new (login, password);
    tlen_connection_open (tconn, event_cb);
  }
}

/* USER VIEW HISTORY ACTION */

gpointer user_view_history_action (gpointer user_data)
{
  gsize length, terminator;
  GIOChannel *ch = NULL;
  gchar *line = NULL;
  gchar *path = NULL;
  GString *hist_buf = g_string_new (NULL);
  GSList *users = (GSList *) user_data;
  GGaduContact *k = (users) ? (GGaduContact *) users->data : NULL;

  if (!k)
    return NULL;

  path = g_build_filename (this_configdir, "history", k->id, NULL);
  ch = g_io_channel_new_file (path, "r", NULL);
  g_free (path);

  if (!ch)
    return NULL;

  g_io_channel_set_encoding (ch, "ISO-8859-2", NULL);

  while (g_io_channel_read_line (ch, &line, &length, &terminator, NULL) != G_IO_STATUS_EOF)
  {
    if (line != NULL)
      g_string_append (hist_buf, line);
  }

  g_io_channel_shutdown (ch, TRUE, NULL);

  signal_emit (GGadu_PLUGIN_NAME, "gui show window with text", hist_buf->str, "main-gui");

  g_string_free (hist_buf, TRUE);

  return NULL;
}

/* GGADU TLEN SAVE HISTORY */
void ggadu_tlen_save_history (gchar *to, gchar *txt)
{
  gchar *dir = g_build_filename (this_configdir, "history", NULL);
  gchar *path = g_build_filename  (this_configdir, "history", (to ? to : "UNKOWN"), NULL);

  if (!g_file_test  (dir, G_FILE_TEST_IS_DIR))
    mkdir (dir, 0700);

  write_line_to_file  (path, txt, "ISO-8859-2");

  g_free  (path);
  g_free  (dir);
}

/* USER CHAT ACTION */
gpointer user_chat_action (gpointer user_data)
{
  GSList *users = (GSList *) user_data;

  while (users)
  {
    GGaduContact *k = (GGaduContact *) users->data;
    GGaduMsg *msg = g_new0 (GGaduMsg, 1);

    msg->id = k->id;
    msg->message = NULL;
    msg->class = TLEN_MESSAGE_TYPE_CHAT;

    signal_emit (GGadu_PLUGIN_NAME, "gui msg receive", msg, "main-gui");

    users = users->next;
  }

  return NULL;
}

/* SIGNALS HANDLER */
void my_signal_receive (gpointer name, gpointer signal_ptr)
{
  GGaduSignal *signal = (GGaduSignal *) signal_ptr;

  print_debug ("%s : receive signal %d\n", GGadu_PLUGIN_NAME, signal->name);

  if (signal->name == g_quark_from_static_string("get user menu"))
  {
    GGaduMenu *umenu = ggadu_menu_create();

    ggadu_menu_add_submenu(umenu, ggadu_menu_new_item(_("Chat"), user_chat_action, NULL));
    ggadu_menu_add_submenu(umenu, ggadu_menu_new_item(_("View History"), user_view_history_action, NULL));

    ggadu_menu_print(umenu, NULL);

    signal->data_return = umenu;
  }

  if (signal->name == g_quark_from_static_string ("change status"))
  {
    GGaduStatusPrototype *sp = signal->data;

    if (!tconn)
    {
      my_tlen_connection_open ();
    }
    else
    {
      if (sp->status == TLEN_PRESENCE_UNAVAILABLE)
      {
        print_debug ("%s : closing connection...");
        tlen_connection_close (tconn);
        signal_emit (GGadu_PLUGIN_NAME, "gui disconnected", NULL, "main-gui");
      }
      else if (sp->status == TLEN_PRESENCE_DESC)
      {
        GGaduDialog *d = ggadu_dialog_new();
        GGaduKeyValue *kv = NULL;
        GGaduStatusPrototype *_sp;
        GSList *tmp = NULL;

        tmp = handler->protocol->statuslist;

        if (tmp != NULL)
        {
          while (tmp)
          {
            GGaduStatusPrototype *sp = tmp->data;

            if ((sp) && (sp->status == tconn->status))
            {
              _sp = sp;
              break;
            }

            tmp = tmp->next;
          }
        }
        else
        {
          print_debug ("Something went wrong, statuslist is NULL!!!\n");
        }

        ggadu_dialog_set_title (d, _("Enter status description"));
        ggadu_dialog_callback_signal (d, "change status descr");

        kv = g_new0 (GGaduKeyValue, 1);
        kv->description = g_strdup (_("Description:"));
        kv->type = VAR_STR;
        kv->value = to_utf8 ("ISO-8859-2", tconn->description);

        d->optlist = g_slist_append (d->optlist, kv);
        d->user_data = _sp;
        signal_emit (GGadu_PLUGIN_NAME, "gui show dialog", d, "main-gui");
        signal_emit (GGadu_PLUGIN_NAME, "gui status changed", (gpointer) _sp->status, "main-gui");
      }
      else
      {
        print_debug ("%s : changing presence...");
        tlen_presence (tconn, sp->status, tconn->description ? tconn->description : NULL);
      }
    }

    signal_emit (GGadu_PLUGIN_NAME, "gui status changed", (gpointer) sp->status, "main-gui");
  }

  if (signal->name == g_quark_from_static_string ("change status descr"))
  {
    GGaduDialog *d = signal->data;
    GGaduStatusPrototype *sp = d->user_data;

    if (d->response == GGADU_OK)
    {
      if (!tconn)
      {
        my_tlen_connection_open ();
      }
      else
      {
        GGaduKeyValue *kv = NULL;
        if (d->optlist)
        {
          gchar *desc_utf = NULL, *desc_iso = NULL;

          kv = (GGaduKeyValue *) d->optlist->data;
          desc_utf = kv->value;
          desc_iso = from_utf8 ("ISO-8859-2", desc_utf);

          tlen_presence (tconn, sp->status, desc_iso);

          g_free(desc_iso);
        }
      }
    }
    signal_emit (GGadu_PLUGIN_NAME, "gui status changed", (gpointer) sp->status, "main-gui");
    GGaduDialog_free (d);
    return;
  }

  if (signal->name == g_quark_from_static_string ("send message"))
  {
    GGaduMsg *msg = signal->data;
    int class;
    gchar *message;

    if (tconn && msg)
    {
      if (msg->class == GGADU_CLASS_CHAT) 
        class = TLEN_MESSAGE_TYPE_CHAT; 
      else 
        class = TLEN_MESSAGE_TYPE_NORMAL;

      message = from_utf8 ("ISO-8859-2", msg->message);

      tlen_message (tconn, msg->id, message, class);

      if (ggadu_config_var_get (handler, "log"))
      {
        gchar *line = g_strdup_printf (_("\n:: Me (%s) ::\n%s\n"), get_timestamp(0), msg->message);
        ggadu_tlen_save_history (msg->id, line);
        g_free (line);
      }

      g_free (message);
    }
  }

  if (signal->name == g_quark_from_static_string ("update config"))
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
          case GGADU_TLEN_UIN:
            print_debug ("changing var setting uin to %s\n", kv->value);
            ggadu_config_var_set (handler, "login", kv->value);
            break;
          case GGADU_TLEN_PASSWORD:
            print_debug ("changing var setting password to %s\n", kv->value);
            ggadu_config_var_set (handler, "password", kv->value);
            break;
          case GGADU_TLEN_LOG:
            print_debug ("changing var setting log to %d\n", kv->value);
            ggadu_config_var_set (handler, "log", kv->value);
            break;
          case GGADU_TLEN_AUTOCONNECT:
            print_debug ("changing var setting autoconnect to %d\n", kv->value);
            ggadu_config_var_set (handler, "autoconnect", kv->value);
            break;
          case GGADU_TLEN_AUTOCONNECT_STATUS:
          {
            gint val = -1;
            GSList *slisttmp = p->statuslist;

            while (slisttmp)
            {
              GGaduStatusPrototype *sp = (GGaduStatusPrototype *) slisttmp->data;
              if (!ggadu_strcasecmp (sp->description, kv->value))
              {
                val = sp->status;
              }
              slisttmp = slisttmp->next;
            }
  
            print_debug ("changing var setting autoconnect_status to %d\n", val);
            ggadu_config_var_set (handler, "autoconnect_status", (gpointer) val);
            break;
          }
        }
        tmplist = tmplist->next;
      }
      ggadu_config_save (handler);
    }
    GGaduDialog_free (d);
    return;
  }

  if (signal->name == g_quark_from_static_string ("get current status"))
  {
    if (tconn)
    {
      signal->data_return = (gpointer) tconn->status;
    }
    else
    {
      signal->data_return = (gpointer) TLEN_PRESENCE_UNAVAILABLE;
    }
  }
}

/* STATUSY */

GSList *status_init ()
{
  GSList *list = NULL;
  GGaduStatusPrototype *sp;

  sp = g_new0 (GGaduStatusPrototype, 8);

  sp->status = TLEN_PRESENCE_AVAILABLE;
  sp->description = g_strdup (_("Available"));
  sp->image = g_strdup ("tlen-online.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_AWAY;
  sp->description = g_strdup (_("Away"));
  sp->image = g_strdup ("tlen-away.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_CHATTY;
  sp->description = g_strdup (_("Chatty"));
  sp->image = g_strdup ("tlen-chat.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_EXT_AWAY;
  sp->description = g_strdup (_("Very busy"));
  sp->image = g_strdup ("tlen-beback.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_DND;
  sp->description = g_strdup (_("DND"));
  sp->image = g_strdup ("tlen-occupied.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_INVISIBLE;
  sp->description = g_strdup (_("Invisible"));
  sp->image = g_strdup ("tlen-invisible.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_UNAVAILABLE;
  sp->description = g_strdup (_("Unavailable"));
  sp->image = g_strdup ("tlen-offline.png");
  list = g_slist_append (list, sp);
  sp++;

  sp->status = TLEN_PRESENCE_DESC;
  sp->description = g_strdup (_("Set description ..."));
  sp->image = g_strdup ("tlen-desc.png");
  list = g_slist_append (list, sp);
  sp++;

  return list;
}

/* MENU */

GGaduMenu *build_tlen_menu()
{
  GGaduMenu *root = ggadu_menu_create ();
  GGaduMenu *item_tl = ggadu_menu_add_item (root, "_Tlen2", NULL, NULL);

  ggadu_menu_add_submenu (item_tl, ggadu_menu_new_item(_("Preferences"), user_preferences_action, NULL));

  signal_emit(GGadu_PLUGIN_NAME, "gui register menu", root, "main-gui");

  return root;
}

/* MAIN */

void start_plugin ()
{
  p = g_new0 (GGaduProtocol, 1);
  p->display_name = g_strdup ("Tlen2");
  p->img_filename = g_strdup ("tlen.png");
  p->statuslist = status_init ();
  p->offline_status = g_slist_append (p->offline_status, (gint *) TLEN_PRESENCE_UNAVAILABLE);
  p->away_status = g_slist_append (p->away_status, (gint *) TLEN_PRESENCE_AWAY);
  p->online_status = g_slist_append (p->online_status, (gint *) TLEN_PRESENCE_AVAILABLE);

  handler->protocol = p;

  ggadu_repo_add_value ("_protocols_", p->display_name, p, REPO_VALUE_PROTOCOL);

  signal_emit (GGadu_PLUGIN_NAME, "gui register protocol", p, "main-gui");

  register_signal (handler, "change status");
  register_signal (handler, "send message");
  register_signal (handler, "change status descr");
  register_signal (handler, "update config");
  register_signal (handler, "get current status");

  tlen_debug_set (TLEN_DEBUG_HIGH);
  
  build_tlen_menu();

  login = ggadu_config_var_get (handler, "login");
  password = ggadu_config_var_get (handler, "password");
  loginstatus = (int)ggadu_config_var_get (handler, "autoconnect_status");

  if (ggadu_config_var_get (handler, "autoconnect"))
  {
    my_tlen_connection_open();
  }
}

/* PLUGIN INITIALISATION */
GGaduPlugin *initialize_plugin (gpointer conf_ptr)
{
  print_debug ("%s : initialize\n", GGadu_PLUGIN_NAME);

  GGadu_PLUGIN_ACTIVATE (conf_ptr);

  handler = (GGaduPlugin *) register_plugin (GGadu_PLUGIN_NAME, _("tlen2 plugin"));

  tlen_init ();

  register_signal_receiver ((GGaduPlugin *) handler, (signal_func_ptr) my_signal_receive);

  if (g_getenv("CONFIG_DIR") || g_getenv("HOME_ETC"))
    this_configdir = g_build_filename (g_get_home_dir(), g_getenv("CONFIG_DIR") ? g_getenv("CONFIG_DIR") : g_getenv("HOME_ETC"), "tlen", NULL);
  else
    this_configdir = g_build_filename (g_get_home_dir(), ".tlen", NULL);

  mkdir(this_configdir, 0700);

  ggadu_config_set_filename ((GGaduPlugin *) handler, g_build_filename(this_configdir, "config", NULL));

  ggadu_config_var_add (handler, "login", VAR_STR);
  ggadu_config_var_add (handler, "password", VAR_STR);
  ggadu_config_var_add (handler, "log", VAR_BOOL);
  ggadu_config_var_add (handler, "autoconnect", VAR_BOOL);
  ggadu_config_var_add (handler, "autoconnect_status", VAR_INT);

  ggadu_config_read (handler); 

  ggadu_repo_add ("tlen2");

  return handler;
}

void destroy_plugin ()
{
  print_debug ("destroy_plugin %s\n", GGadu_PLUGIN_NAME);
  ggadu_repo_del("tlen2");
  ggadu_repo_del_value("_protocols_", p->display_name);
  signal_emit(GGadu_PLUGIN_NAME, "gui unregister protocol", p, "main-gui");  
  if (tconn) tlen_connection_close (tconn);
  g_free(this_configdir);
}
