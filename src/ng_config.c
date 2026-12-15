#include "e_mod_main.h"

struct _E_Config_Dialog_Data
{
   int              show_label;
   int              show_background;
   int              orient;
   int              size;
   double           zoomfactor;
   int              autohide;
   int              autohide_show_urgent;
   int              lock_deskswitch;

   double           hide_timeout;
   double           zoom_duration;
   double           zoom_range;

   int              hide_below_windows;
   int              hide_mode;
   int              alpha;
   int              stacking;
   int              mouse_over_anim;

   Evas_Object     *ilist;

   Evas_Object     *tlist_box;
   Config_Box      *cfg_box;
   Config_Item     *cfg;
   E_Object        *prompt;
   const char      *app_dir;
};

static void *           _create_data(E_Config_Dialog *cfd);
static void             _free_data(E_Config_Dialog *cfd, E_Config_Dialog_Data *cfdata);
static Evas_Object *    _basic_create_widgets(E_Config_Dialog *cfd, Evas *evas, E_Config_Dialog_Data *cfdata);
static int              _basic_apply_data(E_Config_Dialog *cfd, E_Config_Dialog_Data *cfdata);

static void             _cb_add(void *data, void *data2);
static void             _cb_del(void *data, void *data2);
static void             _cb_config(void *data, void *data2);
static void             _cb_entry_ok(void *data, char *text);
static void             _cb_confirm_dialog_yes(void *data);
static void             _load_ilist(E_Config_Dialog_Data *cfdata);
static void             _cb_slider_change(void *data, Evas_Object *obj);

static void             _cb_box_add_launcher(void *data, void *data2);
static void             _cb_box_add_taskbar(void *data, void *data2);
static void             _cb_box_add_gadcon(void *data, void *data2);
static void             _cb_box_del(void *data, void *data2);
static void             _cb_box_config(void *data, void *data2);
static void             _cb_box_up(void *data, void *data2);
static void             _cb_box_down(void *data, void *data2);
static void             _load_box_tlist(E_Config_Dialog_Data *cfdata);


E_Config_Dialog *
ngi_configure_one(Evas_Object *parent, const char *params)
{
   Config_Item *ci = eina_list_data_get(ngi_config->items);

   if (!ci || !ci->ng || params) return ngi_instances_config(parent, params);
   ngi_configure_module(ci);
   return ci->config_dialog;
}

void
ngi_configure_module(Config_Item *ci)
{
   E_Config_Dialog *cfd;
   E_Config_Dialog_View *v;
   Eina_List *l;
   char buf[4096];
   char path[128];
   Config_Item *ci2;
   int i = 0;

   if (!ci->ng)
     return;
   
   if (ci->config_dialog)
      return;

   EINA_LIST_FOREACH(ngi_config->items, l, ci2)
   if (ci == ci2)
      break;
   else i++;

   snprintf(path, sizeof(path), "applications/engage::%d", i);
   if (e_config_dialog_find("E", path))
      return;

   v = E_NEW(E_Config_Dialog_View, 1);

   /* Dialog Methods */
   v->create_cfdata = _create_data;
   v->free_cfdata = _free_data;
   v->basic.apply_cfdata = _basic_apply_data;
   v->basic.create_widgets = _basic_create_widgets;
   v->advanced.apply_cfdata = NULL;
   v->advanced.create_widgets = NULL;

   /* Create The Dialog */
   snprintf(buf, sizeof(buf), "%s/e-module-ng.edj", e_module_dir_get(ngi_config->module));
   cfd = e_config_dialog_new(NULL,
                             D_("Engage Configuration"),
                             "E", path, buf, 0, v, ci);

   ci->config_dialog = cfd;
   ngi_bar_lock(ci->ng, 1);
}

static void
_fill_data(Config_Item *ci, E_Config_Dialog_Data *cfdata)
{
#define C(_name) cfdata->_name = ci->_name;
   C(show_background);
   C(show_label);
   C(orient);
   C(size);
   C(zoomfactor);
   C(autohide);
   C(autohide_show_urgent);
   C(hide_below_windows);
   C(hide_timeout);
   C(zoom_duration);
   C(zoom_range);
   C(alpha);
   C(stacking);
   C(mouse_over_anim);
   C(lock_deskswitch);
#undef C

   cfdata->cfg = ci;


   cfdata->ilist = NULL;
   cfdata->tlist_box = NULL;
}

static void *
_create_data(E_Config_Dialog *cfd)
{
   E_Config_Dialog_Data *cfdata;
   Config_Item *ci;

   ci = (Config_Item *)cfd->data;
   cfdata = E_NEW(E_Config_Dialog_Data, 1);
   _fill_data(ci, cfdata);
   return cfdata;
}

static void
_free_data(E_Config_Dialog *cfd EINA_UNUSED, E_Config_Dialog_Data *cfdata)
{
   cfdata->cfg->config_dialog = NULL;

   if (cfdata->cfg->ng)
     ngi_bar_lock(cfdata->cfg->ng, 0);

   free(cfdata);
}

static Evas_Object *
_basic_create_widgets(E_Config_Dialog *cfd EINA_UNUSED, Evas *evas, E_Config_Dialog_Data *cfdata)
{
   E_Radio_Group *rg;
   Evas_Object *ol, *of, *ob, *ot, *otb;

   otb = e_widget_toolbook_add(evas, 16 * e_scale, 16 * e_scale);
   
   /* _______ first column __________________________________________________*/
   ol = e_widget_list_add(evas, 0, 0); 
   of = e_widget_framelist_add(evas, D_("Appearance"), 0);
   ob = e_widget_label_add (evas, D_("Icon Size:"));
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_slider_add (evas, 1, 0, D_("%1.0f px"), 8.0, 92,
                             1.0, 0, NULL, &(cfdata->size), 100);
   e_widget_on_change_hook_set(ob, _cb_slider_change, cfdata);
   e_widget_framelist_object_append (of, ob);

   /* ob = e_widget_label_add (evas, D_("Reflection Opacity:"));
    * e_widget_framelist_object_append (of, ob);
    * ob = e_widget_slider_add (evas, 1, 0, D_("%1.0f"), 0, 255,
    *                           1.0, 0, NULL, &(cfdata->rflxn_alpha), 100);
    * e_widget_on_change_hook_set(ob, _cb_slider_change, cfdata);
    * e_widget_framelist_object_append (of, ob); */

   ob = e_widget_label_add (evas, D_("Background Opacity:"));
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_slider_add (evas, 1, 0, D_("%1.0f %%"), 0, 255,
                             1.0, 0, NULL, &(cfdata->alpha), 100);
   e_widget_on_change_hook_set(ob, _cb_slider_change, cfdata);
   e_widget_framelist_object_append (of, ob);

   ob = e_widget_check_add(evas, D_("Show Background Box"), &(cfdata->show_background));
   e_widget_framelist_object_append(of, ob);

   ob = e_widget_check_add(evas, D_("Show Mouse-Over Animation"), &(cfdata->mouse_over_anim));
   e_widget_framelist_object_append(of, ob);

   e_widget_list_object_append(ol, of, 1, 0, 0.0);
   
   of = e_widget_framelist_add(evas, D_("Orientation"), 0); 
   rg = e_widget_radio_group_new(&(cfdata->orient));
   ob = e_widget_radio_add(evas, D_("Bottom Edge"), E_GADCON_ORIENT_BOTTOM, rg);
   e_widget_framelist_object_append(of, ob); 
   ob = e_widget_radio_add(evas, D_("Top Edge"), E_GADCON_ORIENT_TOP, rg);
   e_widget_framelist_object_append(of, ob); 
   ob = e_widget_radio_add(evas, D_("Left Edge"), E_GADCON_ORIENT_LEFT, rg);
   e_widget_framelist_object_append(of, ob); 
   ob = e_widget_radio_add(evas, D_("Right Edge"), E_GADCON_ORIENT_RIGHT, rg); 
   e_widget_framelist_object_append(of, ob);

   /* of = e_widget_frametable_add(evas, D_("Orientation"), 1);
    * ob = e_widget_radio_icon_add(evas, NULL, "enlightenment/shelf_position_left",
    * 				24, 24, E_GADCON_ORIENT_LEFT, rg);
    * e_widget_frametable_object_append(of, ob, 0, 1, 1, 1, 1, 1, 1, 0);
    * ob = e_widget_radio_icon_add(evas, NULL, "enlightenment/shelf_position_right",
    * 				24, 24, E_GADCON_ORIENT_RIGHT, rg);
    * e_widget_frametable_object_append(of, ob, 2, 1, 1, 1, 1, 1, 1, 0);
    * ob = e_widget_radio_icon_add(evas, NULL, "enlightenment/shelf_position_top",
    * 				24, 24, E_GADCON_ORIENT_TOP, rg);
    * e_widget_frametable_object_append(of, ob, 1, 0, 1, 1, 1, 1, 1, 0);
    * ob = e_widget_radio_icon_add(evas, NULL, "enlightenment/shelf_position_bottom",
    * 				24, 24, E_GADCON_ORIENT_BOTTOM, rg);
    * e_widget_frametable_object_append(of, ob, 1, 2, 1, 1, 1, 1, 1, 0); */

   e_widget_list_object_append(ol, of, 1, 0, 0.0); 
   ob = e_icon_add(evas);
   e_util_icon_theme_set(ob, "shelf");
   e_widget_toolbook_page_append(otb, ob, D_("Appearance"), ol, 1, 1, 1, 1, 0.5, 0.5);

   
   of = e_widget_framelist_add(evas, D_("Zoom"), 0);
   ob = e_widget_label_add (evas, D_("Factor:"));
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_slider_add (evas, 1, 0, "%1.2f", 1.0, 5.0,
                             0.01, 0, &(cfdata->zoomfactor), NULL, 100);
   e_widget_on_change_hook_set(ob, _cb_slider_change, cfdata);
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_label_add (evas, D_("Range:"));
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_slider_add (evas, 1, 0, "%1.2f", 1.0, 4.0,
                             0.01, 0, &(cfdata->zoom_range), NULL, 100);
   e_widget_on_change_hook_set(ob, _cb_slider_change, cfdata);
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_label_add (evas, D_("Duration:"));
   e_widget_framelist_object_append (of, ob);
   ob = e_widget_slider_add (evas, 1, 0, "%1.2f", 0.1, 0.5,
                             0.01, 0, &(cfdata->zoom_duration), NULL, 100);
   e_widget_on_change_hook_set(ob, _cb_slider_change, cfdata);
   e_widget_framelist_object_append (of, ob);
   ob = e_icon_add(evas);
   e_util_icon_theme_set(ob, "zoom-in");
   e_widget_toolbook_page_append(otb, ob, D_("Zoom"), of, 1, 0, 1, 0, 0.5, 0.0);


   of = e_widget_frametable_add(evas, D_("Bar Items"), 0);
   ol = e_widget_ilist_add(evas, 0, 0, NULL);
   cfdata->ilist = ol;
   _load_box_tlist(cfdata);
   e_widget_size_min_set(ol, 300, 80);
   e_widget_frametable_object_append(of, ol, 0, 0, 1, 1, 1, 1, 1, 1);

   ot = e_widget_table_add(e_win_evas_win_get(evas), 0);
   ob = e_widget_button_add(evas, D_("Delete"), "widget/del", _cb_box_del, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 0, 1, 1, 1, 1, 1, 1, 0);
   ob = e_widget_button_add(evas, D_("Configure"), "widget/config", _cb_box_config, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 0, 0, 1, 1, 1, 1, 1, 0);
   ob = e_widget_button_add(evas, D_("Up"), "widget/up_arrow", _cb_box_up, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 1, 0, 1, 1, 1, 1, 1, 0);
   ob = e_widget_button_add(evas, D_("Down"), "widget/down_arrow", _cb_box_down, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 1, 1, 1, 1, 1, 1, 1, 0);
   e_widget_frametable_object_append(of, ot, 0, 1, 1, 1, 1, 1, 1, 0);

   ot = e_widget_table_add(e_win_evas_win_get(evas), 0);
   ob = e_widget_label_add(evas, D_("Add"));
   e_widget_table_object_append(ot, ob, 0, 0, 1, 1, 1, 1, 1, 0);
   ob = e_widget_button_add(evas, D_("Taskbar"), "widget/add", _cb_box_add_taskbar, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 0, 1, 1, 1, 1, 1, 1, 0);
   ob = e_widget_button_add(evas, D_("Launcher"), "widget/add", _cb_box_add_launcher, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 1, 1, 1, 1, 1, 1, 1, 0);
   ob = e_widget_button_add(evas, D_("Gadcon"), "widget/add", _cb_box_add_gadcon, cfdata, NULL);
   e_widget_table_object_append(ot, ob, 0, 2, 1, 1, 1, 1, 1, 0);
   e_widget_frametable_object_append(of, ot, 0, 2, 1, 1, 1, 1, 1, 0);
   ob = e_icon_add(evas);
   e_util_icon_theme_set(ob, "list-icons");
   e_widget_toolbook_page_append(otb, ob, D_("Bar Items"), of, 1, 1, 1, 1, 0.5, 0.5);


   of = e_widget_framelist_add(evas, D_("Auto Hide"), 0);
   cfdata->hide_mode = cfdata->autohide;

   rg = e_widget_radio_group_new(&cfdata->hide_mode);
   ob = e_widget_radio_add(evas, "None",
                           AUTOHIDE_NONE, rg);
   e_widget_framelist_object_append(of, ob);
   ob = e_widget_radio_add(evas, "Autohide",
                           AUTOHIDE_NORMAL, rg);
   e_widget_framelist_object_append(of, ob);
   ob = e_widget_radio_add(evas, "Hide when Window overlaps",
                           AUTOHIDE_OVERLAP, rg);
   e_widget_framelist_object_append(of, ob);
   ob = e_widget_radio_add(evas, "Hide on Fullscreen",
                           AUTOHIDE_FULLSCREEN, rg);
   e_widget_framelist_object_append(of, ob);

   ob = e_widget_check_add(evas, D_("Show Bar when Urgent"), &(cfdata->autohide_show_urgent));
   e_widget_framelist_object_append(of, ob);
   ob = e_icon_add(evas);
   e_util_icon_theme_set(ob, "view-hidden-files");
   e_widget_toolbook_page_append(otb, ob, D_("Auto Hide"), of, 1, 0, 1, 0, 0.5, 0.0);

   
   /* e_widget_toolbook_page_append(otb, NULL, D_("Orientation"), of, 1, 1, 1, 0, 0.5, 0.0); */

   ol = e_widget_list_add(evas, 0, 0); 
   of = e_widget_framelist_add(evas, D_("Stacking"), 0);
   rg = e_widget_radio_group_new(&cfdata->stacking);
   ob = e_widget_radio_add(evas, D_("Above All"), ENGAGE_ABOVE_ALL, rg);
   e_widget_framelist_object_append(of, ob);
   ob = e_widget_radio_add(evas, D_("Below Fullscreen"), ENGAGE_BELOW_FULLSCREEN, rg);
   e_widget_framelist_object_append(of, ob);
   ob = e_widget_radio_add(evas, D_("On Desktop"), ENGAGE_ON_DESKTOP, rg);
   e_widget_framelist_object_append(of, ob);
   e_widget_list_object_append(ol, of, 1, 0, 0.0); 
   
   of = e_widget_framelist_add(evas, D_("Other"), 0);
   ob = e_widget_check_add(evas, D_("Show Icon Label"), &(cfdata->show_label));
   e_widget_framelist_object_append(of, ob);
   e_widget_list_object_append(ol, of, 1, 0, 0.0);
   
   ob = e_icon_add(evas);
   e_util_icon_theme_set(ob, "tools");
   e_widget_toolbook_page_append(otb, ob, D_("Other"), ol, 1, 0, 1, 0, 0.5, 0.0);

   e_widget_toolbook_page_show(otb, 0); 


   return otb;
}

static int
_basic_apply_data(E_Config_Dialog *cfd, E_Config_Dialog_Data *cfdata)
{
   Config_Item *ci;
   Ng *ng;

   ci = cfd->data;
   ng = ci->ng;

   ci->size = cfdata->size;
   ci->zoomfactor = cfdata->zoomfactor;
   ci->hide_timeout = cfdata->hide_timeout;
   ci->zoom_duration = cfdata->zoom_duration;
   ci->zoom_range = cfdata->zoom_range;
   ci->alpha = cfdata->alpha;
   ci->mouse_over_anim = cfdata->mouse_over_anim;
   ci->autohide = cfdata->hide_mode;
   ci->lock_deskswitch = cfdata->lock_deskswitch;
   ci->show_background = cfdata->show_background;
   ci->show_label = cfdata->show_label;
   ci->stacking = cfdata->stacking;
   ci->autohide_show_urgent = cfdata->autohide_show_urgent;
   
   ci->orient = cfdata->orient;
   /* Layers, edge-specific theme groups and autohide event subscriptions
    * belong to the instance. Recreate them together on Apply. */
   if (ng)
     {
        ngi_free(ng);
        ngi_new(ci);
     }
   e_config_save_queue();

   return 1;
}

static void
_update_boxes(Ng *ng)
{
   Config_Item *ci = ng->cfg;

   ngi_free(ng);
   ngi_new(ci);
   e_config_save_queue();
}

/***************************************************************************************/

static void
_cb_box_add_taskbar(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   Config_Box *cfg_box;

   cfg_box = E_NEW(Config_Box, 1);
   cfg_box->type = taskbar;
   cfg_box->taskbar_adv_bordermenu = 0;
   cfg_box->taskbar_skip_dialogs = 1;
   cfg_box->taskbar_show_iconified = 1;
   cfg_box->taskbar_show_desktop = 0;

   cfdata->cfg->boxes = eina_list_append(cfdata->cfg->boxes, cfg_box);

   _update_boxes(cfdata->cfg->ng);

   _load_box_tlist(cfdata);
}

static void
_cb_box_add_launcher(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   Config_Box *cfg_box;

   cfg_box = E_NEW(Config_Box, 1);
   cfg_box->type = launcher;
   cfg_box->launcher_app_dir = ngi_launcher_default_get();
   cfdata->cfg->boxes = eina_list_append(cfdata->cfg->boxes, cfg_box);

   _update_boxes(cfdata->cfg->ng);

   _load_box_tlist(cfdata);
}

static void
_cb_box_add_gadcon(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   Config_Box *cfg_box;

   cfg_box = E_NEW(Config_Box, 1);
   cfg_box->type = gadcon;
   //cfg_box->gadcon_items = eina_stringshare_add("ng_gadcon-tmp");
   cfdata->cfg->boxes = eina_list_append(cfdata->cfg->boxes, cfg_box);

   _update_boxes(cfdata->cfg->ng);

   _load_box_tlist(cfdata);
}

static void
_cb_box_del(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   int selected = e_widget_ilist_selected_get(cfdata->ilist);

   if (selected < 0)
      return;

   Eina_List *boxes = cfdata->cfg->boxes;

   Config_Box *cfg_box = eina_list_nth(boxes, selected);

   if (!cfg_box)
      return;

   cfdata->cfg->boxes = eina_list_remove(boxes, cfg_box);

   if (cfg_box->config_dialog) e_object_del(E_OBJECT(cfg_box->config_dialog));
   switch(cfg_box->type)
     {
      case launcher:
         ngi_launcher_remove(cfg_box->box);
         break;

      case taskbar:
         ngi_taskbar_remove(cfg_box->box);
         break;

      case gadcon:
         ngi_gadcon_remove(cfg_box->box);
     } /* switch */

   ngi_config_box_free(cfg_box);
   ngi_thaw(cfdata->cfg->ng);
   e_config_save_queue();

   _load_box_tlist(cfdata);
}

static Evas_Object *
_basic_create_box_widgets(E_Config_Dialog *cfd EINA_UNUSED, Evas *evas, E_Config_Dialog_Data *cfdata)
{
   Evas_Object *o, *ol, *of, *ob, *ot;
   E_Radio_Group *rg;

   o = e_widget_list_add(evas, 0, 0);
   if (cfdata->cfg_box->type == launcher)
     {
        cfdata->app_dir = eina_stringshare_add(cfdata->cfg_box->launcher_app_dir);

        of = e_widget_frametable_add(evas, D_("Launcher Settings"), 0);
        ol = e_widget_ilist_add(evas, 0, 0, &cfdata->app_dir);
        cfdata->tlist_box = ol;
        _load_ilist(cfdata);
        e_widget_size_min_set(ol, 140, 140);
        e_widget_frametable_object_append(of, ol, 0, 0, 1, 2, 1, 1, 1, 1);

        ot = e_widget_table_add(e_win_evas_win_get(evas), 0);
        ob = e_widget_button_add(evas, D_("Add"), "widget/add", _cb_add, cfdata, NULL);
        e_widget_table_object_append(ot, ob, 0, 0, 1, 1, 1, 1, 1, 0);
        ob = e_widget_button_add(evas, D_("Delete"), "widget/del", _cb_del, cfdata, NULL);
        e_widget_table_object_append(ot, ob, 0, 1, 1, 1, 1, 1, 1, 0);
        ob = e_widget_button_add(evas, D_("Configure"), "widget/config", _cb_config, cfdata, NULL);
        e_widget_table_object_append(ot, ob, 0, 2, 1, 1, 1, 1, 1, 0);

        e_widget_frametable_object_append(of, ot, 2, 0, 1, 1, 1, 1, 1, 0);
        e_widget_list_object_append(o, of, 0, 1, 0.5);
     }
   else if (cfdata->cfg_box->type == taskbar)
     {
        of = e_widget_framelist_add(evas, D_("Taskbar Settings"), 0);

        ob = e_widget_check_add(evas, D_("Dont Show Dialogs"),
				&(cfdata->cfg_box->taskbar_skip_dialogs));
        e_widget_framelist_object_append(of, ob);
        ob = e_widget_check_add(evas, D_("Advanced Window Menu"),
				&(cfdata->cfg_box->taskbar_adv_bordermenu));
        e_widget_framelist_object_append(of, ob);
        ob = e_widget_check_add(evas, D_("Only Show Current Desk"),
				&(cfdata->cfg_box->taskbar_show_desktop));
        e_widget_framelist_object_append(of, ob);
        ob = e_widget_check_add(evas, D_("Group Applications by Window Class"),
				&(cfdata->cfg_box->taskbar_group_apps));
        e_widget_framelist_object_append(of, ob);
        ob = e_widget_check_add(evas, D_("Append new Applications on the right Side"),
				&(cfdata->cfg_box->taskbar_append_right));
        e_widget_framelist_object_append(of, ob);

        e_widget_list_object_append(o, of, 1, 1, 0.5);

        of = e_widget_framelist_add(evas, D_("Iconified Applications"), 0);
        rg = e_widget_radio_group_new(&cfdata->cfg_box->taskbar_show_iconified);
        ob = e_widget_radio_add(evas, "Not Shown", 0, rg);
        e_widget_framelist_object_append(of, ob);
        ob = e_widget_radio_add(evas, "Show", 1, rg);
        e_widget_framelist_object_append(of, ob);
        ob = e_widget_radio_add(evas, "Only Iconified", 2, rg);
        e_widget_framelist_object_append(of, ob);

        e_widget_list_object_append(o, of, 1, 1, 0.5);
     }

   return o;
}

static int
_basic_apply_box_data(E_Config_Dialog *cfd EINA_UNUSED, E_Config_Dialog_Data *cfdata)
{
   if (cfdata->cfg_box->type == launcher && cfdata->app_dir)
     eina_stringshare_replace(&cfdata->cfg_box->launcher_app_dir, cfdata->app_dir);

   if (cfdata->cfg->ng) _update_boxes(cfdata->cfg->ng);
   return 1;
}

static void
_free_box_data(E_Config_Dialog *cfd EINA_UNUSED, E_Config_Dialog_Data *cfdata)
{
   cfdata->cfg_box->config_dialog = NULL;
   if (cfdata->prompt) e_object_del(cfdata->prompt);
   eina_stringshare_del(cfdata->app_dir);
   free(cfdata);
}

static void
_cb_box_config(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = data;
   int selected = e_widget_ilist_selected_get(cfdata->ilist);
   Config_Box *cfg;

   if (selected < 0) return;
   cfg = eina_list_nth(cfdata->cfg->boxes, selected);
   if (!cfg || !cfg->box) return;

   if (cfg->type == gadcon)
     ngi_gadcon_config(cfg->box);
   else
     ngi_configure_box(cfg->box);
}

static void *
_create_box_data(E_Config_Dialog *cfd)
{
   E_Config_Dialog_Data *cfdata;
   Config_Item *ci;

   Ngi_Box *box = cfd->data;

   ci = (Config_Item *)box->ng->cfg;

   cfdata = E_NEW(E_Config_Dialog_Data, 1);
   _fill_data(ci, cfdata);
   cfdata->cfg_box = box->cfg;

   return cfdata;
}

void
ngi_configure_box(Ngi_Box *box)
{
   E_Config_Dialog_View *v;
   char buf[4096];

   if (box->cfg->config_dialog) return;
   v = E_NEW(E_Config_Dialog_View, 1);

   v->create_cfdata = _create_box_data;
   v->free_cfdata = _free_box_data;
   v->basic.apply_cfdata = _basic_apply_box_data;
   v->basic.create_widgets = _basic_create_box_widgets;
   v->advanced.apply_cfdata = NULL;
   v->advanced.create_widgets = NULL;

   snprintf(buf, sizeof(buf), "%s/e-module-ng.edj", e_module_dir_get(ngi_config->module));
   box->cfg->config_dialog = e_config_dialog_new(NULL,
                       D_("Engage Bar Configuration"),
                       "e", "_e_mod_ngi_config_dialog_add_box", buf, 0, v, box);
}

static void
_cb_box_up(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   int selected = e_widget_ilist_selected_get(cfdata->ilist);

   if (selected < 0)
      return;

   Eina_List *boxes = cfdata->cfg->boxes;

   Eina_List *l = eina_list_nth_list(boxes, selected);

   if (!l || !l->prev)
      return;

   Config_Box *cfg_box = l->data;

   l->data = l->prev->data;
   l->prev->data = cfg_box;

   _update_boxes(cfdata->cfg->ng);

   _load_box_tlist(cfdata);

   e_widget_ilist_selected_set(cfdata->ilist, selected - 1);
}

static void
_cb_box_down(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   int selected = e_widget_ilist_selected_get(cfdata->ilist);

   if (selected < 0)
      return;

   Eina_List *boxes = cfdata->cfg->boxes;

   Eina_List *l = eina_list_nth_list(boxes, selected);

   if (!l || !l->next)
      return;

   Config_Box *cfg_box = l->data;

   l->data = l->next->data;
   l->next->data = cfg_box;

   _update_boxes(cfdata->cfg->ng);

   _load_box_tlist(cfdata);

   e_widget_ilist_selected_set(cfdata->ilist, selected + 1);
}

static void
_load_box_tlist(E_Config_Dialog_Data *cfdata)
{
   char buf[4096];

   e_widget_ilist_clear(cfdata->ilist);

   int cnt = 1;
   Eina_List *l;
   Config_Box *cfg_box;

   for(l = cfdata->cfg->boxes; l; l = l->next)
     {
        cfg_box = l->data;
        switch (cfg_box->type)
          {
           case launcher:
              snprintf(buf, sizeof(buf), "%i Launcher", cnt);

              e_widget_ilist_append(cfdata->ilist, NULL, buf, NULL, cfg_box, buf);
              break;

           case taskbar:
              snprintf(buf, sizeof(buf), "%i Taskbar", cnt);
              e_widget_ilist_append(cfdata->ilist, NULL, buf, NULL, cfg_box, buf);
              break;

           case gadcon:
              snprintf(buf, sizeof(buf), "%i Gadcon", cnt);
              e_widget_ilist_append(cfdata->ilist, NULL, buf, NULL, cfg_box, buf);
              break;
          } /* switch */
        cnt++;
     }
   e_widget_ilist_go(cfdata->ilist);
}

static void
_prompt_del(void *data, void *obj EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = data;
   cfdata->prompt = NULL;
}

static void
_cb_add(void *data, void *data2 EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   if (cfdata->prompt) return;
   cfdata->prompt = E_OBJECT(e_entry_dialog_show(NULL, D_("Create new source"), "enlightenment/e",
                       D_("Enter a name for this new Application Launcher:"), "", NULL, NULL,
                       _cb_entry_ok, NULL, cfdata));
   if (cfdata->prompt) e_object_delfn_add(cfdata->prompt, _prompt_del, cfdata);
}

static void
_cb_del(void *data, void *data2 EINA_UNUSED)
{
   char buf[4096];
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   if (cfdata->prompt || !cfdata->app_dir || !cfdata->app_dir[0] ||
       cfdata->app_dir[0] == '.' || strchr(cfdata->app_dir, '/')) return;
   snprintf(buf, sizeof(buf), D_("You requested to delete \"%s\".<br><br>"
                                 "Are you sure you want to delete this source?"),
            cfdata->app_dir);

   cfdata->prompt = E_OBJECT(e_confirm_dialog_show(D_("Are you sure you want to delete this source?"),
                         "enlightenment/exit", buf, NULL, NULL,
                         _cb_confirm_dialog_yes, NULL, cfdata, NULL, NULL, NULL));
   if (cfdata->prompt) e_object_delfn_add(cfdata->prompt, _prompt_del, cfdata);
}

static void
_cb_config(void *data, void *data2 EINA_UNUSED)
{
   char path[4096];
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   if (!cfdata->app_dir) return;
   snprintf(path, sizeof(path), "%s/applications/bar/%s/.order",
            e_user_dir_get(), cfdata->app_dir);

   e_configure_registry_call("internal/ibar_other",
                             NULL,
                             path);
}

static void
_cb_entry_ok(void *data, char *text)
{
   char buf[4096];
   char tmp[4096];
   FILE *f;

   if (!text || !text[0] || text[0] == '.' || strchr(text, '/')) return;
   snprintf(buf, sizeof(buf), "%s/applications/bar/%s",
            e_user_dir_get(), text);

   if (!ecore_file_exists(buf))
     {
        ecore_file_mkdir(buf);

        snprintf(buf, sizeof(buf), "%s/applications/bar/%s/.order",
                 e_user_dir_get(), text);

        f = fopen(buf, "w");
        if (f)
          {
             // Populate this .order file with some defaults
             snprintf(tmp, sizeof(tmp), "xterm.desktop\n"
                                        "firefox.desktop\n"
                                        "gimp.desktop\n" "xmms.desktop\n");
             fwrite(tmp, sizeof(char), strlen(tmp), f);
             fclose(f);
          }
     }

   _load_ilist((E_Config_Dialog_Data *)data);
}

static void
_cb_confirm_dialog_yes(void *data)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   char buf[4096];

   if (!cfdata->app_dir || !cfdata->app_dir[0] ||
       cfdata->app_dir[0] == '.' || strchr(cfdata->app_dir, '/')) return;
   snprintf(buf, sizeof(buf), "%s/applications/bar/%s", e_user_dir_get(), cfdata->app_dir);

   if (ecore_file_is_dir(buf))
     ecore_file_recursive_rm(buf);

   _load_ilist(cfdata);
}

static void
_load_ilist(E_Config_Dialog_Data *cfdata)
{
   Eina_List *dirs, *l;
   char buf[4096], *file;
   int selnum = -1;
   int i = 0;
   e_widget_ilist_clear(cfdata->tlist_box);

   snprintf(buf, sizeof(buf), "%s/applications/bar", e_user_dir_get());
   dirs = ecore_file_ls(buf);

   EINA_LIST_FOREACH(dirs, l, file)
   {
      if (file[0] == '.')
         continue;

      snprintf(buf, sizeof(buf), "%s/applications/bar/%s", e_user_dir_get(), file);
      if (ecore_file_is_dir(buf))
        {
           e_widget_ilist_append(cfdata->tlist_box, NULL, file, NULL, NULL, file);
           if ((cfdata->app_dir) && (!strcmp(cfdata->app_dir, file)))
              selnum = i;

           i++;
        }
   }

   E_FREE_LIST(dirs, free);
   e_widget_ilist_go(cfdata->tlist_box);
   if (selnum >= 0)
      e_widget_ilist_selected_set(cfdata->tlist_box, selnum);
}

static void
_cb_slider_change(void *data, Evas_Object *obj EINA_UNUSED)
{
   E_Config_Dialog_Data *cfdata = (E_Config_Dialog_Data *)data;
   Ng *ng = cfdata->cfg->ng;
   int a;

   ng->cfg->size = (int)cfdata->size;
   ng->size = ng->cfg->size;

   ng->cfg->zoomfactor = cfdata->zoomfactor;
   ng->cfg->zoom_duration = cfdata->zoom_duration;
   ng->cfg->zoom_range = cfdata->zoom_range;
   ng->cfg->hide_timeout = cfdata->hide_timeout;
   ng->cfg->alpha = cfdata->alpha;

   a = ng->cfg->alpha;
   evas_object_color_set(ng->bg_clip, a, a, a, a);
   
   ngi_thaw(ng);
}

