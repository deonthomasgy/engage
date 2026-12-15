#include "e_mod_main.h"

#define TEXT_DIST       45
#define SIDE_OFFSET     30

static void _ngi_mouse_in(void *data, Evas *e, Evas_Object *obj, void *event);
static void _ngi_mouse_out(void *data, Evas *e, Evas_Object *obj, void *event);
static void _ngi_mouse_down(void *data, Evas *e, Evas_Object *obj, void *event);
static void _ngi_mouse_up(void *data, Evas *e, Evas_Object *obj, void *event);
static void _ngi_mouse_move(void *data, Evas *e, Evas_Object *obj, void *event);
static Eina_Bool _ngi_cb_autohide(void *data, int type, void *event);
static void _ngi_autohide_check(Ng *ng);
static double _ngi_zoom_function(Ng *ng, double to, double pos);
static Eina_Bool _ngi_animator(void *data);
static void _ngi_redraw(Ng *ng);
static void _ngi_label_pos_set(Ng *ng);

int engage_log;
E_Config_DD *ngi_conf_edd = NULL;
E_Config_DD *ngi_conf_item_edd = NULL;
E_Config_DD *ngi_conf_box_edd = NULL;
E_Config_DD *ngi_conf_gadcon_edd = NULL;

Config *ngi_config = NULL;

/* Layout and animation use zone-local coordinates. Only Evas and DND
 * geometry is in the compositor's coordinate system. */
static void
_ngi_zone_geometry_set(Ng *ng)
{
   E_Zone *zone = ng->zone;

   evas_object_move(ng->clip, zone->x, zone->y);
   evas_object_resize(ng->clip, zone->w, zone->h);
   evas_object_move(ng->bg_clip, zone->x, zone->y);
   evas_object_resize(ng->bg_clip, zone->w, zone->h);
}

static Evas_Object *
_ngi_theme_object_add(Ng *ng, const char *part, const char *edge)
{
   char group[128];
   Evas_Object *obj = edje_object_add(ng->evas);

   snprintf(group, sizeof(group), "e/modules/engage/%s_%s", part, edge);
   ngi_object_theme_set(obj, group);
   evas_object_pass_events_set(obj, EINA_TRUE);
   evas_object_layer_set(obj, ng->layer);
   evas_object_clip_set(obj, ng->clip);
   return obj;
}

Ng *
ngi_new(Config_Item *cfg)
{
   Ng *ng;
   E_Zone *zone;
   Config_Box *cfg_box;
   Eina_List *l;
   const char *edge;

   zone = e_comp_zone_number_get(cfg->zone);
   if (!zone || e_object_is_del(E_OBJECT(zone))) return NULL;
   if (cfg->ng) return cfg->ng;

   ng = E_NEW(Ng, 1);
   if (!ng) return NULL;
   cfg->ng = ng;
   ng->cfg = cfg;
   ng->zone = zone;
   ng->evas = e_comp->evas;
   ng->show_bar = !!cfg->config_dialog;

   switch (cfg->orient)
     {
      case E_GADCON_ORIENT_LEFT: edge = "left"; break;
      case E_GADCON_ORIENT_RIGHT: edge = "right"; break;
      case E_GADCON_ORIENT_TOP: edge = "top"; break;
      default:
        cfg->orient = E_GADCON_ORIENT_BOTTOM;
        edge = "bottom";
     }
   ng->horizontal = (cfg->orient == E_GADCON_ORIENT_BOTTOM) ||
                    (cfg->orient == E_GADCON_ORIENT_TOP);

   switch (cfg->stacking)
     {
      case ENGAGE_ON_DESKTOP: ng->layer = E_LAYER_DESKTOP_TOP; break;
      case ENGAGE_ABOVE_ALL: ng->layer = E_LAYER_CLIENT_EDGE_FULLSCREEN; break;
      default: ng->layer = E_LAYER_CLIENT_EDGE;
     }

   ng->zoom = 1.0;
   ng->size = cfg->size;
   ng->state = unzoomed;
   ng->hide_state = show;

   ng->clip = evas_object_rectangle_add(ng->evas);
   ng->bg_clip = evas_object_rectangle_add(ng->evas);
   evas_object_pass_events_set(ng->clip, EINA_TRUE);
   evas_object_pass_events_set(ng->bg_clip, EINA_TRUE);
   evas_object_color_set(ng->bg_clip, cfg->alpha, cfg->alpha, cfg->alpha, cfg->alpha);
   evas_object_clip_set(ng->bg_clip, ng->clip);
   _ngi_zone_geometry_set(ng);
   evas_object_show(ng->clip);

   ng->o_bg = _ngi_theme_object_add(ng, "bg", edge);
   ng->o_frame = _ngi_theme_object_add(ng, "frame", edge);
   ng->o_label = _ngi_theme_object_add(ng, "label", edge);

   const char *data = edje_object_data_get(ng->o_frame, "clip_separator");
   if (data) ng->opt.clip_separator = atoi(data);

   data = edje_object_data_get(ng->o_frame, "icon_spacing");
   if (data) ng->opt.item_spacing = atoi(data);

   data = edje_object_data_get(ng->o_frame, "edge_offset");
   if (data) ng->opt.edge_offset = atoi(data);

   data = edje_object_data_get(ng->o_frame, "separator_width");
   if (data) ng->opt.separator_width = atoi(data);

   data = edje_object_data_get(ng->o_frame, "bg_offset");
   if (data) ng->opt.bg_offset = atoi(data);

   ng->opt.fade_duration = 0.25;
   evas_object_clip_set(ng->o_bg, ng->bg_clip);
   evas_object_show(ng->o_frame);
   evas_object_show(ng->o_bg);
   if (cfg->show_background) evas_object_show(ng->bg_clip);

   /* The input rectangle is the only part of the dock that intercepts
    * clicks over a client. Keep it below interactive gadgets. */
   ng->input = evas_object_rectangle_add(ng->evas);
   evas_object_name_set(ng->input, "Engage");
   evas_object_color_set(ng->input, 0, 0, 0, 0);
   evas_object_layer_set(ng->input, ng->layer);
   evas_object_clip_set(ng->input, ng->clip);
   evas_object_event_callback_add(ng->input, EVAS_CALLBACK_MOUSE_IN, _ngi_mouse_in, ng);
   evas_object_event_callback_add(ng->input, EVAS_CALLBACK_MOUSE_OUT, _ngi_mouse_out, ng);
   evas_object_event_callback_add(ng->input, EVAS_CALLBACK_MOUSE_DOWN, _ngi_mouse_down, ng);
   evas_object_event_callback_add(ng->input, EVAS_CALLBACK_MOUSE_UP, _ngi_mouse_up, ng);
   evas_object_event_callback_add(ng->input, EVAS_CALLBACK_MOUSE_MOVE, _ngi_mouse_move, ng);

   EINA_LIST_FOREACH (cfg->boxes, l, cfg_box)
   {
      switch (cfg_box->type)
        {
         case launcher:
            ngi_launcher_new(ng, cfg_box);
            break;

         case taskbar:
            ngi_taskbar_new(ng, cfg_box);
            break;

         case gadcon:
            ngi_gadcon_new(ng, cfg_box);
            break;
        }
   }
   if (cfg->autohide == AUTOHIDE_OVERLAP || cfg->autohide == AUTOHIDE_FULLSCREEN)
     {
        const int events[] = {
           E_EVENT_DESK_SHOW, E_EVENT_CLIENT_ADD, E_EVENT_CLIENT_REMOVE,
           E_EVENT_CLIENT_DESK_SET, E_EVENT_CLIENT_ZONE_SET,
           E_EVENT_CLIENT_SHOW, E_EVENT_CLIENT_HIDE,
           E_EVENT_CLIENT_ICONIFY, E_EVENT_CLIENT_UNICONIFY,
           E_EVENT_CLIENT_FULLSCREEN, E_EVENT_CLIENT_UNFULLSCREEN,
           E_EVENT_CLIENT_MOVE, E_EVENT_CLIENT_RESIZE, E_EVENT_CLIENT_PROPERTY
        };
        for (unsigned int i = 0; i < EINA_C_ARRAY_LENGTH(events); i++)
          E_LIST_HANDLER_APPEND(ng->handlers, events[i], _ngi_cb_autohide, ng);
     }

   ngi_thaw(ng);
   if (ng->hide && !ng->show_bar)
     {
        ng->hide_step = ng->size + ng->opt.edge_offset + ng->opt.bg_offset;
        ng->hide_state = hidden;
        ngi_input_extents_calc(ng);
     }
   evas_object_show(ng->input);
   return ng;
}

void
ngi_free(Ng *ng)
{
   Ngi_Box *box;

   ng->cfg->ng = NULL;
   E_FREE_LIST(ng->handlers, ecore_event_handler_del);
   if (ng->menu) e_menu_deactivate(ng->menu);
   if (ng->drag) e_object_del(E_OBJECT(ng->drag));
   evas_object_del(ng->input);
   while (ng->boxes)
     {
        box = ng->boxes->data;
        switch (box->cfg->type)
          {
           case taskbar: ngi_taskbar_remove(box); break;
           case launcher: ngi_launcher_remove(box); break;
           case gadcon: ngi_gadcon_remove(box); break;
          }
     }

   ngi_freeze(ng);
   if (ng->menu_wait_timer) ecore_timer_del(ng->menu_wait_timer);
   if (ng->mouse_in_timer) ecore_timer_del(ng->mouse_in_timer);
   if (ng->obstacle) e_object_del(E_OBJECT(ng->obstacle));

   evas_object_del(ng->o_label);
   evas_object_del(ng->o_bg);
   evas_object_del(ng->o_frame);
   evas_object_del(ng->bg_clip);
   evas_object_del(ng->clip);
   e_comp_shape_queue();
   free(ng);
}

Eina_Bool
ngi_object_theme_set(Evas_Object *obj, const char *part)
{
   if (e_theme_edje_object_set(obj, "base/theme/modules/engage", part))
     return 1;
   else
     return edje_object_file_set(obj, ngi_config->theme_path, part);
}

static Eina_Bool
_ngi_cb_zone_change(void *data EINA_UNUSED, int type EINA_UNUSED, void *event EINA_UNUSED)
{
   Config_Item *ci;
   Eina_List *l;

   EINA_LIST_FOREACH(ngi_config->items, l, ci)
     {
        E_Zone *zone = e_comp_zone_number_get(ci->zone);
        if (ci->ng && (ci->ng->zone != zone || e_object_is_del(E_OBJECT(zone))))
          {
             if (ci->config_dialog) e_object_del(E_OBJECT(ci->config_dialog));
             if (ci->ng) ngi_free(ci->ng);
          }
        if (!ci->ng)
          ngi_new(ci);
        else
          {
             _ngi_zone_geometry_set(ci->ng);
             ngi_thaw(ci->ng);
          }
     }
   return ECORE_CALLBACK_PASS_ON;
}

static Eina_Rectangle
_ngi_bar_geometry(Ng *ng, int depth)
{
   E_Zone *zone = ng->zone;
   Eina_Rectangle r;

   if (ng->horizontal)
     {
        r = (Eina_Rectangle){zone->x + ng->start, zone->y, ng->w, depth};
        if (ng->cfg->orient == E_GADCON_ORIENT_BOTTOM) r.y += zone->h - depth;
     }
   else
     {
        r = (Eina_Rectangle){zone->x, zone->y + ng->start, depth, ng->w};
        if (ng->cfg->orient == E_GADCON_ORIENT_RIGHT) r.x += zone->w - depth;
     }
   return r;
}

void
ngi_input_extents_calc(Ng *ng)
{
   Ngi_Box *box;
   Eina_List *l;
   int depth = ng->size + ng->opt.edge_offset + ng->opt.bg_offset;
   Eina_Rectangle r;

   if (ng->mouse_in)
     depth += ng->size * (ng->cfg->zoomfactor - 1.0);
   else if (ng->hide_state == hidden)
     depth = 2;

   r = _ngi_bar_geometry(ng, depth);
   evas_object_move(ng->input, r.x, r.y);
   evas_object_resize(ng->input, r.w, r.h);
   e_comp_shape_queue();

   EINA_LIST_FOREACH(ng->boxes, l, box)
     {
        if (!box->drop_handler) continue;
        if (ng->horizontal)
          e_drop_handler_geometry_set(box->drop_handler, ng->zone->x + box->pos,
                                      r.y, MAX(box->w, 10), r.h);
        else
          e_drop_handler_geometry_set(box->drop_handler, r.x,
                                      ng->zone->y + box->pos, r.w, MAX(box->w, 10));
     }
   _ngi_autohide_check(ng);
}

static Eina_Bool
_ngi_mouse_in_timer(void *data)
{
   Ng *ng = data;

   ng->mouse_in_timer = NULL;
   ng->mouse_in = 1;

   ngi_input_extents_calc(ng);
   ngi_item_activate(ng);
   ngi_animate(ng);

   return EINA_FALSE;
}

void
ngi_mouse_in(Ng *ng)
{
   if (ng->mouse_in_timer)
     ecore_timer_del(ng->mouse_in_timer);

   if (ng->hide_state == hidden)
     ng->mouse_in_timer = ecore_timer_add(ng->cfg->hide_timeout, _ngi_mouse_in_timer, ng);
   else
     _ngi_mouse_in_timer(ng);
}

static void
_ngi_mouse_in(void *data, Evas *e EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event)
{
   Evas_Event_Mouse_In *ev = event;
   Ng *ng = data;

   ng->pos = ng->horizontal ? ev->canvas.x - ng->zone->x : ev->canvas.y - ng->zone->y;
   ngi_mouse_in(ng);
}

void
ngi_mouse_out(Ng *ng)
{
   ng->mouse_in = 0;

   E_FREE_FUNC(ng->mouse_in_timer, ecore_timer_del);

   ngi_item_mouse_out(ng->item_active);
   ng->item_active = NULL;
   edje_object_signal_emit(ng->o_label, "e,state,label,hide", "e");

   ngi_animate(ng);
}

static void
_ngi_mouse_out(void *data, Evas *e EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event EINA_UNUSED)
{
   ngi_mouse_out(data);
}

static Eina_Bool
_ngi_menu_wait_after_timer_cb(void *data)
{
   Ng *ng = data;

   ng->menu_wait_timer = NULL;
   ngi_animate(ng);

   return EINA_FALSE;
}

static Eina_Bool
_ngi_menu_wait_timer_cb(void *data)
{
   Ng *ng = data;

   if (e_menu_active_get())
     {
        edje_object_signal_emit(ng->o_label, "e,state,label,hide", "e");
	return EINA_TRUE;
     }

   ng->menu_wait_timer =
      ecore_timer_add(1.0, _ngi_menu_wait_after_timer_cb, ng);

   return EINA_FALSE;
}

static void
_ngi_mouse_down(void *data, Evas *e EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event)
{
   Evas_Event_Mouse_Down *ev = event;
   Ng *ng = data;
   Ngi_Item *it = ng->item_active;

   if (ev->button == 2)
     {
        ngi_configure_module(ng->cfg);
        return;
     }
   if (it && ev->button == 1 && it->cb_drag_start)
     {
        it->drag.x = ev->canvas.x;
        it->drag.y = ev->canvas.y;
        ng->item_drag = it;
     }
   ngi_item_mouse_down(it, ev);
   if (ng->menu_wait_timer) ecore_timer_del(ng->menu_wait_timer);
   ng->menu_wait_timer = ecore_timer_add(0.1, _ngi_menu_wait_timer_cb, ng);
}

static void
_ngi_mouse_up(void *data, Evas *e EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event)
{
   Ng *ng = data;

   if (ng->item_drag && ng->item_drag != ng->item_active)
     ng->item_drag->mouse_down = 0;
   ng->item_drag = NULL;
   ngi_item_mouse_up(ng->item_active, event);
}

static void
_ngi_mouse_move(void *data, Evas *e EINA_UNUSED, Evas_Object *obj EINA_UNUSED, void *event)
{
   Evas_Event_Mouse_Move *ev = event;
   Ng *ng = data;
   int x = ev->cur.canvas.x, y = ev->cur.canvas.y;

   ng->pos = ng->horizontal ? x - ng->zone->x : y - ng->zone->y;
   if (!ng->mouse_in) return;
   ngi_item_activate(ng);

   if (ng->item_drag)
     {
        Ngi_Item *it = ng->item_drag;
        int dx = x - it->drag.x, dy = y - it->drag.y;

        if (dx * dx + dy * dy > e_config->drag_resist * e_config->drag_resist)
          {
             ng->item_drag = NULL;
             it->mouse_down = 0;
             it->cb_drag_start(it);
             if (ng->drag) ngi_mouse_out(ng);
          }
     }
   ngi_animate(ng);
}

static void
_ngi_drag_del(void *data)
{
   Ng *ng = e_object_data_get(E_OBJECT(data));

   ng->drag = NULL;
   ngi_bar_lock(ng, 0);
}

Eina_Bool
ngi_drag_start(Ng *ng, E_Drag *drag, Evas_Object *icon, int w, int h)
{
   int x, y;

   if (icon) e_drag_object_set(drag, icon);
   e_drag_resize(drag, w, h);
   evas_pointer_canvas_xy_get(ng->evas, &x, &y);
   if (!e_drag_start(drag, x, y))
     {
        e_object_del(E_OBJECT(drag));
        return EINA_FALSE;
     }

   ng->drag = drag;
   e_object_data_set(E_OBJECT(drag), ng);
   e_object_del_attach_func_set(E_OBJECT(drag), _ngi_drag_del);
   ngi_bar_lock(ng, 1);
   return EINA_TRUE;
}

Ngi_Item *
ngi_item_at_position_get(Ng *ng)
{
   Eina_List *l, *ll;
   Ngi_Item *it;
   Ngi_Box *box;
   int pos = ng->pos;

   EINA_LIST_FOREACH (ng->boxes, ll, box)
     {
	if (pos < box->pos)
	  continue;

	EINA_LIST_FOREACH (box->items, l, it)
	  {
	     if (it->delete_me)
	       continue;

	     if (it->scale == 0.0)
	       continue;

	     if (pos <= it->pos + ng->size + ng->opt.item_spacing)
	       {
		  if (pos + ng->opt.item_spacing < it->pos - ng->size)
		    return NULL;

		  return it;
	       }
	  }
     }
   return NULL;
}

void
ngi_item_activate(Ng *ng)
{
   Ngi_Item *it;

   if (!ng->mouse_in)
     {
	ng->item_active = NULL;
	evas_object_hide(ng->o_label);
	return;
     }

   if ((it = ngi_item_at_position_get(ng)))
     {
	if (it != ng->item_active)
	  {
	     ngi_item_mouse_out(ng->item_active);
	     ngi_item_mouse_in(it);
	     ng->item_active = it;
	     _ngi_label_pos_set(ng);

             if(ng->cfg->show_label)
               {
                  if (it->label)
                    {                  
                       evas_object_show(ng->o_label);
                       edje_object_signal_emit(ng->o_label, "e,state,label,show", "e");
                       edje_object_part_text_set(ng->o_label, "e.text.label", it->label);
                    }
                  else
                    {
                       evas_object_hide(ng->o_label);
                    }
               }
	  }
     }
   else
     {
        ngi_item_mouse_out(ng->item_active);
        ng->item_active = NULL;
	evas_object_hide(ng->o_label);
     }
}

/**************************************************************************/

static void
_ngi_item_appear(Ng *ng, Ngi_Item *it)
{
   it->scale = (ecore_time_get() - it->start_time) / ng->opt.fade_duration;

   if (it->scale < 1.0)
     {
        ngi_reposition(ng);
	return;
     }

   it->scale = 1.0;
   ng->items_show = eina_list_remove(ng->items_show, it);

   ngi_reposition(ng);
   ngi_input_extents_calc(ng);
   /* ngi_item_activate(ng); */
}

static void
_ngi_item_disappear(Ng *ng, Ngi_Item *it)
{
   it->scale = 1.0 - (ecore_time_get() - it->start_time) / ng->opt.fade_duration;

   if (it->scale > 0.0)
     {
        ngi_reposition(ng);
	return;
     }

   ng->items_remove = eina_list_remove(ng->items_remove, it);

   ngi_item_free(it);

   ng->size = ng->cfg->size;
   ngi_reposition(ng);
   ngi_input_extents_calc(ng);
   ngi_animate(ng);
   /* ngi_item_activate(ng); */
}

static double
_ngi_anim_advance_in(double start, double duration)
{
   double z = (ecore_time_get() - start) / duration;

   if (z > 1.0)
     return 1.0;

   if (z < 0.0)
     return 0.0;

   z = log(10) * z;

   return 1.0 - (1.0 / exp(z*z));
}

static double
_ngi_anim_advance_out(double start, double duration)
{
   double z = (ecore_time_get() - start) / duration;

   if (z > 1.0)
     return 0.0;

   if (z < 0.0)
     return 1.0;

   z = 1.0 - z;
   z = log(10) * z;

   return 1.0 - (1.0 / exp(z*z));
}

static void
_ngi_zoom_in(Ng *ng)
{
   double z;

   if (ng->state != zooming)
     {
	double now = ecore_time_get();

	if (ng->state == unzooming)
	  ng->start_zoom = now - (ng->cfg->zoom_duration - (now - ng->start_zoom));
	else
	  ng->start_zoom = now;

	ng->state = zooming;
     }

   z = _ngi_anim_advance_in(ng->start_zoom, ng->cfg->zoom_duration);

   ng->zoom = 1.0 + (ng->cfg->zoomfactor - 1.0) * z;

   if (z == 1.0)
     {
        ng->zoom = ng->cfg->zoomfactor;
        ng->state = zoomed;
     }
}

static void
_ngi_zoom_out(Ng *ng)
{
   double z;

   if (ng->state != unzooming)
     {
	double now = ecore_time_get();

	if (ng->state == zooming)
	  ng->start_zoom = now - (ng->cfg->zoom_duration - (now - ng->start_zoom));
	else
	  ng->start_zoom = now;

	ng->state = unzooming;
     }

   z = _ngi_anim_advance_out(ng->start_zoom, ng->cfg->zoom_duration);

   ng->zoom = 1.0 + (ng->cfg->zoomfactor - 1.0) * z;

   if (z == 0.0)
     {
        ng->zoom = 1.0;
        ng->state = unzoomed;

	ngi_input_extents_calc(ng);

        if (ng->item_active)
          {
             ngi_item_mouse_out(ng->item_active);
             ng->item_active = NULL;
          }
     }
}

static int
_ngi_autohide(Ng *ng, int hide)
{
   double duration = ng->cfg->zoom_duration;
   double step = ng->hide_step;
   double hide_max = ng->size + ng->opt.edge_offset + ng->opt.bg_offset;

   if (hide)
     {
	if (ng->hide_state != hiding)
	  {
	     double now = ecore_time_get();

	     if (ng->hide_state == showing)
	       ng->start_hide = now - (step / hide_max) * duration;
	     else
	       ng->start_hide = now;

	     if (ng->start_hide < now - duration)
	       ng->start_hide = now - duration;

	     ng->hide_state = hiding;
	  }

	step = hide_max * (1.0 - _ngi_anim_advance_out(ng->start_hide, duration));

	if (step >= hide_max)
	  {
	     ng->hide_state = hidden;
	     ng->hide_step = hide_max;
	     ngi_input_extents_calc(ng);

	     return 0;
	  }
     }
   else
     {
	if (ng->hide_state != showing)
	  {
	     double now = ecore_time_get();

	     if (ng->hide_state == hiding)
	       ng->start_hide = now - (duration - (step / hide_max) * duration);
	     else
	       ng->start_hide = now;

	     ng->hide_state = showing;
	  }

	step = hide_max * (1.0 - _ngi_anim_advance_in(ng->start_hide, duration));

	if (step <= 0)
	  {
	     ng->hide_state = show;
	     ng->hide_step = 0;
	     ngi_input_extents_calc(ng);
	     return 0;
	  }
     }

   if (step > hide_max)
     step = hide_max;
   else if (step < 0)
     step = 0;

   ng->hide_step = step;

   return 1;
}

void
ngi_animate(Ng *ng)
{
   ng->changed = 1;
   if (ng->animator)
      return;

   ng->animator = ecore_animator_add(_ngi_animator, ng);
}

static Eina_Bool
_ngi_animator(void *data)
{
   Ng *ng = data;
   Eina_Bool cont = 0;
   Eina_List *l, *ll;
   Ngi_Item *it;

   if (ng->items_remove || ng->items_show)
     cont = 1;

   EINA_LIST_FOREACH_SAFE(ng->items_show, l, ll, it)
     _ngi_item_appear(ng, it);

   EINA_LIST_FOREACH_SAFE(ng->items_remove, l, ll, it)
     _ngi_item_disappear(ng, it);

   if (ng->cfg->zoomfactor > 1.0)
     {
        if (ng->mouse_in && (ng->state != zoomed))
          {
	     _ngi_zoom_in(ng);
	     cont = 1;
          }
        else if (!ng->mouse_in && (ng->state != unzoomed))
          {
	     _ngi_zoom_out(ng);
	     cont = 1;
          }
     }

   if (ng->cfg->autohide)
     {
        if (ng->mouse_in || ng->show_bar || ng->menu_wait_timer || (!ng->hide))
          {
             if (ng->hide_state != show)
               {
		  _ngi_autohide(ng, 0);
                  cont = 1;
               }
          }
        else
          {
             if ((ng->hide_state != hidden) &&
		 ((ng->zoom - 1.0) <= (ng->cfg->zoomfactor - 1.0) / 2.0))
               {
		  _ngi_autohide(ng, 1);
		  cont = 1;
               }
          }
     }

   if (cont || ng->changed)
     {
	_ngi_redraw(ng);
	return EINA_TRUE;
     }

   ng->animator = NULL;
   return EINA_FALSE;
}

void
ngi_reposition(Ng *ng)
{
   Ngi_Box *box;
   double pos;
   Eina_List *l, *ll;
   Ngi_Item *item;
   int size = ng->size;
   int cnt = 0, end;
   int width = ng->horizontal ? ng->zone->w : ng->zone->h;

   for (;;)
     {
	cnt = 0;
	ng->w = 0;

	EINA_LIST_FOREACH (ng->boxes, l, box)
	  {
	     box->w = 0;

	     EINA_LIST_FOREACH (box->items, ll, item)
	       {
		  if (item->scale == 0.0) continue;
		  box->w += (size * item->scale) + ng->opt.item_spacing;
	       }

	     ng->w += box->w;

	     if (cnt++ > 0) ng->w += ng->opt.separator_width;
	  }

	ng->start = (width - ng->w) / 2;

	/* distance = ng->start - SIDE_OFFSET - width/2; */

	end = _ngi_zoom_function(ng, width/2, ng->start - SIDE_OFFSET);

	if ((end > 0) || (size <= 16))
	  break;

	/* shrink bar when it becomes larger than screen height/width  */
	ng->size = size = size - 1;
     }

   cnt = 0;
   pos = ng->start;

   EINA_LIST_FOREACH (ng->boxes, l, box)
   {
      box->pos = pos;

      if (cnt++ > 0)
         pos += (ng->opt.separator_width);

      EINA_LIST_FOREACH (box->items, ll, item)
      {
         if (item->scale == 0.0)
            continue;

         item->pos = pos;

         pos += item->scale * size + ng->opt.item_spacing;
      }
   }

}

static double
_ngi_zoom_function(Ng *ng, double to, double pos)
{
   double range = ng->cfg->zoom_range * ng->size;
   double d = pos - to;

   if (ng->zoom <= 1.0)
     {
	return pos;
     }

   if (d >= range)
     {
	return pos + range * (ng->zoom - 1.0);
     }
   else if (d <= -range)
     {
	return pos + -range * (ng->zoom - 1.0);
     }
   else
     {
	/* erf(distance / range) * range * (ng->cfg->zoomfactor - 1.0); */

	return pos + sin(M_PI/2.0 * d/range) * range * (ng->zoom - 1.0);
     }

   return pos;
}

static void
_ngi_label_pos_set(Ng *ng)
{
   int off, pos, x, y;

   if (!ng->item_active) return;
   off = ng->size * ng->zoom + ng->opt.edge_offset + TEXT_DIST - ng->hide_step;
   pos = ng->item_active->pos + ng->size / 2;
   x = ng->horizontal ? pos : off;
   y = ng->horizontal ? off : pos;
   if (ng->cfg->orient == E_GADCON_ORIENT_BOTTOM) y = ng->zone->h - off;
   if (ng->cfg->orient == E_GADCON_ORIENT_RIGHT) x = ng->zone->w - off;
   evas_object_move(ng->o_label, ng->zone->x + x, ng->zone->y + y);
}

static void
_ngi_move(Ng *ng, Evas_Object *obj, int x, int y)
{
   evas_object_move(obj, ng->zone->x + x, ng->zone->y + y);
}

static void
_ngi_redraw(Ng *ng)
{
   Ngi_Item *it;
   Ngi_Box *box;
   Eina_List *l, *ll;

   double pos, pos2;
   int end1, end2, size_spacing, hide_step;
   int bw = 0, bh = 0, bx = 0, by = 0;
   int w = ng->zone->w, h = ng->zone->h;

   Config_Item *cfg = ng->cfg;

   int edge_offset = ng->opt.edge_offset;
   int separator_width = ng->opt.separator_width;

   int cnt = 0;

   if (cfg->autohide)
     hide_step = ng->hide_step;
   else
     hide_step = ng->hide_step = 0;

   size_spacing = ng->size + edge_offset;

   _ngi_label_pos_set(ng);

   if (cfg->show_background)
     {
        end1 = _ngi_zoom_function(ng, ng->pos, ng->start);
        end2 = _ngi_zoom_function(ng, ng->pos, ng->start + ng->w);

        switch (cfg->orient)
          {
           case E_GADCON_ORIENT_BOTTOM:
	      bx = end1;
	      by = h + hide_step - size_spacing;
	      bw = end2 - end1;
	      bh = size_spacing;
              break;

           case E_GADCON_ORIENT_TOP:
	      bx = end1;
	      by = - hide_step;
	      bw = end2 - end1;
	      bh = size_spacing;
              break;

           case  E_GADCON_ORIENT_LEFT:
	      bx = - hide_step;
	      by = end1;
	      bw = size_spacing;
	      bh = end2 - end1;
              break;

           case E_GADCON_ORIENT_RIGHT:
	      bx = w + hide_step - size_spacing;
	      by = end1;
	      bw = size_spacing;
	      bh = end2 - end1;
          }

	_ngi_move(ng, ng->o_bg, bx, by);
	evas_object_resize(ng->o_bg, bw, bh);
	_ngi_move(ng, ng->o_frame, bx, by);
	evas_object_resize(ng->o_frame, bw, bh);
     }

   EINA_LIST_FOREACH (ng->boxes, ll, box)
   {
      if (cnt++ > 0)
        {
           pos = _ngi_zoom_function(ng, ng->pos, box->pos);

           switch (cfg->orient)
             {
              case E_GADCON_ORIENT_BOTTOM:
                 _ngi_move(ng, box->separator, pos, h + hide_step - size_spacing);
                 evas_object_resize(box->separator, separator_width, size_spacing);
                 break;

              case E_GADCON_ORIENT_TOP:
                 _ngi_move(ng, box->separator, pos, -hide_step);
                 evas_object_resize(box->separator, separator_width, size_spacing);
                 break;

              case E_GADCON_ORIENT_LEFT:
                 _ngi_move(ng, box->separator, -hide_step, pos);
                 evas_object_resize(box->separator, size_spacing, separator_width);
                 break;

              case E_GADCON_ORIENT_RIGHT:
                 _ngi_move(ng, box->separator, w + hide_step - size_spacing, pos);
                 evas_object_resize(box->separator, size_spacing, separator_width);
             }
           evas_object_show(box->separator);
        }
      else
         evas_object_hide(box->separator);

      pos2 = 0;

      EINA_LIST_FOREACH (box->items, l, it)
	{
	   double size;
	   int off;

	   if (!it->obj || it->scale == 0.0)
	     continue;

	   if (pos2 == 0)
	     pos = _ngi_zoom_function(ng, ng->pos, it->pos);
	   else
	     pos = pos2 + (double)ng->opt.item_spacing;

	   pos2 = _ngi_zoom_function(ng, ng->pos, it->pos + (ng->size * it->scale));

	   size = (int)pos2 - (int)pos;

	   off = edge_offset + (1.0 - it->scale) * (ng->size)/2.0;

	   switch (cfg->orient)
	     {
	      case E_GADCON_ORIENT_BOTTOM:
		 bx = pos;
		 by = h + hide_step - (off + size);
		 break;

	      case E_GADCON_ORIENT_TOP:
		 bx = pos;
		 by = off - hide_step;
		 break;

	      case E_GADCON_ORIENT_LEFT:
		 bx = off - hide_step;
		 by = pos;
		 break;

	      case E_GADCON_ORIENT_RIGHT:
		 bx = w + hide_step - (off + size);
		 by = pos;
		 break;
	     }

	   _ngi_move(ng, it->obj,  bx, by);
	   evas_object_resize(it->obj, size, size);

	   _ngi_move(ng, it->over, bx, by);
	   evas_object_resize(it->over, size, size);
	}
   }

   ng->changed = 0;
}

void
ngi_bar_lock(Ng *ng, int display)
{
   if (!ng) return;

   if (display)
     {
	ng->show_bar++;
     }
   else if (ng->show_bar > 0)
     {
	ng->show_bar--;
     }
   ngi_animate(ng);
}

void
ngi_freeze(Ng *ng)
{
   if (ng->animator)
     {
        ecore_animator_del(ng->animator);
        ng->animator = NULL;
     }
}

void
ngi_thaw(Ng *ng)
{
   ng->size = ng->cfg->size;
   ngi_reposition(ng);
   ngi_input_extents_calc(ng);
   ngi_animate(ng);
}

static Eina_Bool
_ngi_client_intersects(Ng *ng, E_Desk *desk)
{
   Eina_Rectangle r = _ngi_bar_geometry(ng, ng->size + ng->opt.bg_offset + ng->opt.edge_offset);
   Eina_List *l;
   E_Client *ec;

   EINA_LIST_FOREACH(e_comp->clients, l, ec)
     {
        if (ec->zone != ng->zone || ec->iconic || !ec->visible ||
            e_client_util_ignored_get(ec) || e_client_util_is_popup(ec) ||
            e_object_is_del(E_OBJECT(ec)) || ec->netwm.type == E_WINDOW_TYPE_DESKTOP ||
            !e_client_util_desk_visible(ec, desk))
          continue;
        if (E_INTERSECTS(r.x, r.y, r.w, r.h, ec->x, ec->y, ec->w, ec->h))
          return EINA_TRUE;
     }
   return EINA_FALSE;
}

static void
_ngi_autohide_check(Ng *ng)
{
   E_Desk *desk = e_desk_current_get(ng->zone);
   Eina_Bool hide = EINA_FALSE;

   if (!desk) return;
   switch (ng->cfg->autohide)
     {
      case AUTOHIDE_NORMAL:
        hide = EINA_TRUE;
        break;
      case AUTOHIDE_FULLSCREEN:
        hide = ng->zone->fullscreen || desk->fullscreen_clients;
        break;
      case AUTOHIDE_OVERLAP:
        hide = _ngi_client_intersects(ng, desk);
        break;
      case AUTOHIDE_NONE:
        {
           Eina_Rectangle r = _ngi_bar_geometry(ng, ng->size + ng->opt.edge_offset);
           if (ng->obstacle)
             e_zone_obstacle_modify(ng->obstacle, &r, !ng->horizontal);
           else
             ng->obstacle = e_zone_obstacle_add(ng->zone, NULL, &r, !ng->horizontal);
        }
        break;
     }
   if (ng->hide == hide) return;
   ng->hide = hide;
   ngi_animate(ng);
}

static Eina_Bool
_ngi_cb_autohide(void *data, int type EINA_UNUSED, void *event EINA_UNUSED)
{
   _ngi_autohide_check(data);
   return ECORE_CALLBACK_PASS_ON;
}

E_API E_Module_Api e_modapi = { E_MODULE_API_VERSION, "Engage" };

static Eina_Bool
_ngi_init_idler(void *data EINA_UNUSED)
{
   Eina_List *l;
   Config_Item *ci;

   ngi_config->init_idler = NULL;
   EINA_LIST_FOREACH(ngi_config->items, l, ci)
     ngi_new(ci);

   return ECORE_CALLBACK_CANCEL;
}

void
ngi_config_box_free(Config_Box *box)
{
   Config_Gadcon *cg;

   if (box->config_dialog) e_object_del(E_OBJECT(box->config_dialog));
   eina_stringshare_del(box->launcher_app_dir);
   EINA_LIST_FREE(box->gadcon_items, cg)
     {
        eina_stringshare_del(cg->name);
        free(cg);
     }
   free(box);
}

void
ngi_config_item_free(Config_Item *ci)
{
   Config_Box *box;

   if (ci->config_dialog) e_object_del(E_OBJECT(ci->config_dialog));
   if (ci->ng) ngi_free(ci->ng);
   EINA_LIST_FREE(ci->boxes, box)
     ngi_config_box_free(box);
   free(ci);
}

static void
_ngi_config_free(void)
{
   Config_Item *ci;

   EINA_LIST_FREE(ngi_config->items, ci)
     ngi_config_item_free(ci);
   free(ngi_config->theme_path);
   free(ngi_config);
   ngi_config = NULL;
}

static int
_ngi_free_edge(int zone)
{
   const int edges[] = { E_GADCON_ORIENT_BOTTOM, E_GADCON_ORIENT_TOP,
                         E_GADCON_ORIENT_LEFT, E_GADCON_ORIENT_RIGHT };
   E_Config_Shelf *shelf;
   Config_Item *ci;
   Eina_List *l;

   for (unsigned int i = 0; i < EINA_C_ARRAY_LENGTH(edges); i++)
     {
        EINA_LIST_FOREACH(e_config->shelves, l, shelf)
          if (shelf->zone == zone && shelf->orient == edges[i]) break;
        if (l) continue;
        EINA_LIST_FOREACH(ngi_config->items, l, ci)
          if (ci->zone == zone && ci->orient == edges[i]) break;
        if (!l) return edges[i];
     }
   return E_GADCON_ORIENT_BOTTOM;
}

Config_Item *
ngi_bar_config_new(int zone_num)
{
   Config_Item *cfg;
   Config_Box *cfg_box;

   cfg = E_NEW(Config_Item, 1);
   cfg->show_label = 1;
   cfg->show_background = 0;
   cfg->zone = zone_num;
   cfg->orient = _ngi_free_edge(zone_num);
   cfg->size = 36;
   cfg->autohide = AUTOHIDE_OVERLAP;
   cfg->autohide_show_urgent = 0;
   cfg->hide_below_windows = 1;
   cfg->zoom_duration = 0.4;
   cfg->zoom_range = 2.1;
   cfg->hide_timeout = 0.1;
   cfg->zoomfactor = 2.5;
   cfg->alpha = 255;
   cfg->stacking = ENGAGE_BELOW_FULLSCREEN;
   cfg->mouse_over_anim = 1;
   cfg->lock_deskswitch = 1;
   cfg->boxes = NULL;

   cfg_box = E_NEW(Config_Box, 1);
   cfg_box->type = launcher;
   cfg_box->launcher_app_dir = ngi_launcher_default_get();
   cfg_box->launcher_lock_dnd = 1;
   cfg->boxes = eina_list_append(cfg->boxes, cfg_box);

   cfg_box = E_NEW(Config_Box, 1);
   cfg_box->type = taskbar;
   cfg_box->taskbar_adv_bordermenu = 1;
   cfg_box->taskbar_skip_dialogs = 1;
   cfg_box->taskbar_show_iconified = 1;
   cfg_box->taskbar_show_desktop = 0;
   cfg_box->taskbar_append_right = 1;
   cfg_box->taskbar_group_apps = 1;
   cfg->boxes = eina_list_append(cfg->boxes, cfg_box);

   ngi_config->items = eina_list_append(ngi_config->items, cfg);

   return cfg;
}

E_API void *
e_modapi_init(E_Module *m)
{
   char buf[PATH_MAX];
   ngi_config = NULL;

   engage_log = eina_log_domain_register("MOD:ENGAGE", EINA_COLOR_LIGHTBLUE);
   INF("Initialized Engage Module");

#ifdef ENGAGE_NLS
   snprintf(buf, sizeof(buf), "%s/locale", e_module_dir_get(m));
   bindtextdomain("engage", buf);
   bind_textdomain_codeset("engage", "UTF-8");
#endif

   ngi_conf_gadcon_edd = E_CONFIG_DD_NEW("Ngi_Config_Gadcon", Config_Gadcon);
   E_CONFIG_VAL(ngi_conf_gadcon_edd, Config_Gadcon, name, STR);

   ngi_conf_box_edd = E_CONFIG_DD_NEW("Ngi_Config_Item_Box", Config_Box);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, type, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, launcher_app_dir, STR);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, launcher_lock_dnd, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, taskbar_skip_dialogs, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, taskbar_adv_bordermenu, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, taskbar_show_iconified, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, taskbar_show_desktop, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, taskbar_append_right, INT);
   E_CONFIG_VAL(ngi_conf_box_edd, Config_Box, taskbar_group_apps, INT);
   E_CONFIG_LIST(ngi_conf_box_edd, Config_Box, gadcon_items, ngi_conf_gadcon_edd);

   ngi_conf_item_edd = E_CONFIG_DD_NEW("Ngi_Config_Item", Config_Item);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, show_label, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, show_background, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, zone, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, orient, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, size, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, autohide, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, autohide_show_urgent, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, hide_timeout, FLOAT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, zoom_duration, FLOAT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, zoomfactor, FLOAT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, zoom_range, FLOAT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, hide_below_windows, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, alpha, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, stacking, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, mouse_over_anim, INT);
   E_CONFIG_VAL(ngi_conf_item_edd, Config_Item, lock_deskswitch, INT);
   E_CONFIG_LIST(ngi_conf_item_edd, Config_Item, boxes, ngi_conf_box_edd);

   ngi_conf_edd = E_CONFIG_DD_NEW("Ngi_Config", Config);
   E_CONFIG_VAL(ngi_conf_edd, Config, version, INT);
   E_CONFIG_LIST(ngi_conf_edd, Config, items, ngi_conf_item_edd);

   ngi_config = (Config *)e_config_domain_load("module.engage", ngi_conf_edd);

   if (ngi_config && !e_util_module_config_check(D_("Engage"),
						 ngi_config->version,
						 MOD_CONFIG_FILE_VERSION))
     _ngi_config_free();

   if (!ngi_config)
     {
	ngi_config = E_NEW(Config, 1);
	ngi_config->version = MOD_CONFIG_FILE_VERSION;

        E_Zone *zone = e_zone_current_get();
        ngi_bar_config_new(zone ? zone->num : 0);
     }

   ngi_config->module = m;

   snprintf(buf, sizeof(buf), "%s/engage.edj", e_module_dir_get(m));
   ngi_config->theme_path = strdup(buf);

   e_configure_registry_category_add("applications", 20, D_("Apps"), NULL, "preferences-applications");
   e_configure_registry_item_add("applications/engage", 40,
                                 D_("Engage"), NULL,
                                 "preferences-desktop-shelf",
                                 ngi_configure_one);

   e_configure_registry_item_add("extensions/engage", 40, D_("Engage Instances"),
                                 NULL, "preferences-desktop-shelf", ngi_instances_config);
   E_LIST_HANDLER_APPEND(ngi_config->handlers, E_EVENT_ZONE_ADD, _ngi_cb_zone_change, NULL);
   E_LIST_HANDLER_APPEND(ngi_config->handlers, E_EVENT_ZONE_DEL, _ngi_cb_zone_change, NULL);
   E_LIST_HANDLER_APPEND(ngi_config->handlers, E_EVENT_ZONE_MOVE_RESIZE, _ngi_cb_zone_change, NULL);

   ngi_gadcon_init();
   ngi_config->init_idler = ecore_idler_add(_ngi_init_idler, NULL);
   return m;
}

E_API int
e_modapi_shutdown(E_Module *m EINA_UNUSED)
{
   if (ngi_config->init_idler) ecore_idler_del(ngi_config->init_idler);
   E_FREE_LIST(ngi_config->handlers, ecore_event_handler_del);
   if (ngi_config->cfd) e_object_del(E_OBJECT(ngi_config->cfd));
   _ngi_config_free();
   ngi_gadcon_shutdown();

   E_CONFIG_DD_FREE(ngi_conf_gadcon_edd);
   E_CONFIG_DD_FREE(ngi_conf_box_edd);
   E_CONFIG_DD_FREE(ngi_conf_item_edd);
   E_CONFIG_DD_FREE(ngi_conf_edd);

   e_configure_registry_item_del("applications/engage");
   e_configure_registry_category_del("applications");
   e_configure_registry_item_del("extensions/engage");
   eina_log_domain_unregister(engage_log);

   return 1;
}

E_API int
e_modapi_save(E_Module *m EINA_UNUSED)
{
   e_config_domain_save("module.engage", ngi_conf_edd, ngi_config);

   return 1;
}
