#include "e_mod_main.h"

static void      _ng_border_cb_border_menu_end(void *data, E_Menu *m);
static void      _ng_border_menu_cb_close(void *data, E_Menu *m, E_Menu_Item *mi);
static void      _ng_border_menu_cb_iconify(void *data, E_Menu *m, E_Menu_Item *mi);
static void      _ng_border_menu_cb_maximize(void *data, E_Menu *m, E_Menu_Item *mi);
static void      _ng_border_menu_cb_unmaximize(void *data, E_Menu *m, E_Menu_Item *mi);
static void      _ng_border_menu_cb_fullscreen(void *data, E_Menu *m, E_Menu_Item *mi);

void
ngi_border_menu_show(Ngi_Box *box, E_Client *ec, Evas_Coord x, Evas_Coord y, int dir, unsigned int timestamp)
{
   E_Menu *m;
   E_Menu_Item *mi;
   Ng *ng = box->ng;

   if (ec->border_menu)
      return;

   if (box->cfg->taskbar_adv_bordermenu)
     {
        e_int_client_menu_create(ec);
        e_menu_activate_mouse(ec->border_menu, ng->zone, x, y, 1, 1, dir, timestamp);
        return;
     }

   m = e_menu_new();
   e_menu_category_set(m,"border");
   e_menu_category_data_set("border",ec);
   e_object_data_set(E_OBJECT(m), ec);
   ec->border_menu = m;
   e_menu_post_deactivate_callback_set(m, _ng_border_cb_border_menu_end, NULL);

   if ((!ec->lock_user_fullscreen) && (!ec->shaded))
     {
        mi = e_menu_item_new(m);
        e_menu_item_label_set(mi, D_("Fullscreen"));
        e_menu_item_check_set(mi, 1);
        e_menu_item_toggle_set(mi, ec->fullscreen);
        e_menu_item_callback_set(mi, _ng_border_menu_cb_fullscreen, ec);
        e_menu_item_icon_edje_set(mi,
                                  e_theme_edje_file_get("base/theme/borders",
                                                        "e/widgets/border/default/fullscreen"),
                                  "e/widgets/border/default/fullscreen");
     }

   mi = e_menu_item_new(m);
   e_menu_item_separator_set(mi, 1);
   if (!ec->lock_close)
     {
        mi = e_menu_item_new(m);
        e_menu_item_label_set(mi, D_("Close"));
        e_menu_item_callback_set(mi, _ng_border_menu_cb_close, ec);
        e_menu_item_icon_edje_set(mi,
                                  e_theme_edje_file_get("base/theme/borders",
                                                        "e/widgets/border/default/close"),
                                  "e/widgets/border/default/close");
     }

   if (!ec->internal)
     {
        mi = e_menu_item_new(m);
        e_menu_item_separator_set(mi, 1);

        if (!(((ec->icccm.min_w == ec->icccm.max_w) &&
               (ec->icccm.min_h == ec->icccm.max_h)) ||
              (ec->lock_user_maximize)))
          {
             if ((!ec->lock_user_maximize) && (!ec->shaded) &&
                 ((ec->layer == E_LAYER_CLIENT_BELOW) || (ec->layer == E_LAYER_CLIENT_NORMAL) ||
                  (ec->layer == E_LAYER_CLIENT_ABOVE)))
               {
                  mi = e_menu_item_new(m);
                  e_menu_item_label_set(mi, D_("Maximized"));
                  e_menu_item_check_set(mi, 1);
                  e_menu_item_toggle_set(mi, (ec->maximized & E_MAXIMIZE_DIRECTION) == E_MAXIMIZE_BOTH);
                  if((ec->maximized & E_MAXIMIZE_DIRECTION) == E_MAXIMIZE_BOTH)
                     e_menu_item_callback_set(mi, _ng_border_menu_cb_unmaximize, ec);
                  else
                     e_menu_item_callback_set(mi, _ng_border_menu_cb_maximize, ec);

                  e_menu_item_icon_edje_set(mi,
                                            e_theme_edje_file_get("base/theme/borders",
                                                                  "e/widgets/border/default/maximize"),
                                            "e/widgets/border/default/maximize");
               }
          }
     }

   if (!ec->lock_user_iconify)
     {
        mi = e_menu_item_new(m);
        if(ec->iconic)
           e_menu_item_label_set(mi, D_("Uniconify"));
        else
           e_menu_item_label_set(mi, D_("Iconify"));

        e_menu_item_callback_set(mi, _ng_border_menu_cb_iconify, ec);
        e_menu_item_icon_edje_set(mi,
                                  e_theme_edje_file_get("base/theme/borders",
                                                        "e/widgets/border/default/minimize"),
                                  "e/widgets/border/default/minimize");
     }

   e_menu_activate_mouse(m, ng->zone, x, y, 1, 1,
                         dir, timestamp);
}

static void
_ng_border_cb_border_menu_end(void *data EINA_UNUSED, E_Menu *m)
{
   E_Client *ec;

   ec = (E_Client *)e_object_data_get(E_OBJECT(m));
   if (ec)
     {
        /* If the border exists, delete all associated menus */
        e_int_client_menu_del(ec);
     }
   else
     {
        /* Just delete this menu */
        e_object_del(E_OBJECT(m));
     }

}

static void
_ng_border_menu_cb_close(void *data, E_Menu *m EINA_UNUSED, E_Menu_Item *mi EINA_UNUSED)
{
   E_Client *ec = (E_Client *)data;
   if (!ec->lock_close)
      e_client_act_close_begin(ec);
}

static void
_ng_border_menu_cb_iconify(void *data, E_Menu *m EINA_UNUSED, E_Menu_Item *mi EINA_UNUSED)
{
   E_Client *ec = (E_Client *)data;
   if (!ec->lock_user_iconify)
     {
        if (ec->iconic)
           e_client_uniconify(ec);
        else
           e_client_iconify(ec);
     }
}

static void
_ng_border_menu_cb_maximize(void *data, E_Menu *m EINA_UNUSED, E_Menu_Item *mi EINA_UNUSED)
{
   E_Client *ec = (E_Client *)data;
   if (!ec->lock_user_maximize)
      e_client_maximize(ec, (e_config->maximize_policy & E_MAXIMIZE_TYPE) |
                        E_MAXIMIZE_BOTH);
}

static void
_ng_border_menu_cb_unmaximize(void *data, E_Menu *m EINA_UNUSED, E_Menu_Item *mi EINA_UNUSED)
{
   E_Client *ec = (E_Client *)data;
   e_client_unmaximize(ec, E_MAXIMIZE_BOTH);
}

static void
_ng_border_menu_cb_fullscreen(void *data, E_Menu *m EINA_UNUSED, E_Menu_Item *mi)
{
   E_Client *ec = (E_Client *)data;
   int toggle;

   if (!ec)
      return;

   if (!ec->lock_user_fullscreen)
     {
        toggle = e_menu_item_toggle_get(mi);
        if (toggle)
           e_client_fullscreen(ec, (E_Fullscreen)e_config->fullscreen_policy);
        else
           e_client_unfullscreen(ec);
     }
}

