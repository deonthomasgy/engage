#include "e_mod_main.h"

static int            _client_check          (Ngi_Box *box, E_Client *ec);
static Ngi_Item_Taskbar *_client_find        (Ngi_Box *box, E_Client *ec);

static Eina_Bool      _cb_client_event       (void *data, int type, void *event);
static Eina_Bool      _cb_desk_show          (void *data, int type, void *event);

static void           _item_new              (Ngi_Box *box, E_Client *ec);
static void           _item_cb_free          (Ngi_Item *it);
static void           _item_set_icon         (Ngi_Item_Taskbar *it);
static void           _item_set_label        (Ngi_Item_Taskbar *it);

static void           _item_cb_mouse_down    (Ngi_Item *it, Evas_Event_Mouse_Down *ev);
static void           _item_cb_mouse_up      (Ngi_Item *it, Evas_Event_Mouse_Up *ev);
static void           _item_cb_drag_start    (Ngi_Item *it);
static void           _item_cb_drag_end      (E_Drag *drag, int dropped);

static Eina_Bool      _cb_show_window        (void *data);
static void           _cb_drop_enter         (void *data, const char *type, void *event_info);
static void           _cb_drop_move          (void *data, const char *type, void *event_info);
static void           _cb_drop_leave         (void *data, const char *type, void *event_info);


void
ngi_taskbar_new(Ng *ng, Config_Box *cfg)
{
   Ngi_Box *box = ngi_box_new(ng);
   E_Client *ec;
   Eina_List *l;
   
   if (!box) return;

   box->cfg = cfg;
   cfg->box = box;

   const char *drop[] = {"text/uri-list","text/x-moz-url", "enlightenment/x-file"};
   box->drop_handler = e_drop_handler_add(E_OBJECT(ng->zone), NULL, box,
                                          _cb_drop_enter, _cb_drop_move,
                                          _cb_drop_leave, _cb_drop_leave,
                                          drop, 3, 0, 0, 0, 0);

   if (box->drop_handler) box->drop_handler->base = ng->input;

   const int events[] = {
      E_EVENT_CLIENT_ADD, E_EVENT_CLIENT_REMOVE, E_EVENT_CLIENT_ICONIFY,
      E_EVENT_CLIENT_UNICONIFY, E_EVENT_CLIENT_PROPERTY, E_EVENT_CLIENT_ZONE_SET,
      E_EVENT_CLIENT_DESK_SET, E_EVENT_CLIENT_FOCUS_IN, E_EVENT_CLIENT_FOCUS_OUT
   };
   for (unsigned int i = 0; i < EINA_C_ARRAY_LENGTH(events); i++)
     E_LIST_HANDLER_APPEND(box->handlers, events[i], _cb_client_event, box);
   E_LIST_HANDLER_APPEND(box->handlers, E_EVENT_DESK_SHOW, _cb_desk_show, box);

   EINA_LIST_FOREACH(e_comp->clients, l, ec)
     _item_new(box, ec);
}

void
ngi_taskbar_remove(Ngi_Box *box)
{
   Ecore_Event_Handler *h;
   
   if (box->drop_handler) e_drop_handler_del(box->drop_handler);

   EINA_LIST_FREE(box->handlers, h)
     ecore_event_handler_del(h);

   ngi_box_free(box);
}

static int
_client_check(Ngi_Box *box, E_Client *ec)
{
   if (e_client_util_ignored_get(ec) || e_client_util_is_popup(ec) ||
       e_object_is_del(E_OBJECT(ec)) || ec->zone != box->ng->zone ||
       ec->netwm.type == E_WINDOW_TYPE_DESKTOP || ec->netwm.type == E_WINDOW_TYPE_DOCK)
      return 0;

   if (box->cfg->taskbar_show_desktop &&
       !e_client_util_desk_visible(ec, e_desk_current_get(ec->zone)))
      return 0;
   
   if (box->cfg->taskbar_show_iconified == 0 && ec->iconic)
      return 0;

   if (box->cfg->taskbar_show_iconified == 2 && !ec->iconic)
      return 0;

   if ((box->cfg->taskbar_skip_dialogs && ec->netwm.type == E_WINDOW_TYPE_DIALOG)
       || (ec->user_skip_winlist)
       || (ec->netwm.state.skip_taskbar))
      return 0;

   /* XXX Xitk menu windows act like normal windows... */
   if (ec->icccm.transient_for &&
       ec->icccm.class &&
       !strcmp(ec->icccm.class, "Xitk"))
      return 0;

   return 1;
}

static Ngi_Item_Taskbar *
_client_find(Ngi_Box *box, E_Client *ec)
{
   Eina_List *l;
   Ngi_Item_Taskbar *it;

   EINA_LIST_FOREACH(box->items, l, it)
   if (it->client == ec) return it;

   return NULL;
}

/* Dragging a file over a task makes its window available as a drop target. */
static Eina_Bool
_cb_show_window(void *data)
{
   Ngi_Box *box = data;
   Ngi_Item_Taskbar *it = (Ngi_Item_Taskbar *)box->ng->item_active;

   box->dnd_timer = NULL;
   if (it && it->base.box == box && !it->base.delete_me &&
       !e_object_is_del(E_OBJECT(it->client)))
     e_client_activate(it->client, EINA_TRUE);
   return ECORE_CALLBACK_CANCEL;
}

static void
_drop_move(Ngi_Box *box, int x, int y)
{
   Ng *ng = box->ng;
   Ngi_Item *prev = ng->item_active;

   ng->pos = ng->horizontal ? x - ng->zone->x : y - ng->zone->y;
   ngi_item_activate(ng);
   if (prev != ng->item_active || !ng->dnd)
     {
        E_FREE_FUNC(box->dnd_timer, ecore_timer_del);
        if (ng->item_active && ng->item_active->box == box)
          box->dnd_timer = ecore_timer_add(0.5, _cb_show_window, box);
     }
   ng->dnd = 1;
   ngi_animate(ng);
}

static void
_cb_drop_enter(void *data, const char *type EINA_UNUSED, void *event_info)
{
   E_Event_Dnd_Enter *ev = event_info;
   Ngi_Box *box = data;

   ngi_mouse_in(box->ng);
   _drop_move(box, ev->x, ev->y);
}

static void
_cb_drop_leave(void *data, const char *type EINA_UNUSED, void *event_info EINA_UNUSED)
{
   Ngi_Box *box = data;

   E_FREE_FUNC(box->dnd_timer, ecore_timer_del);
   box->ng->dnd = 0;
   ngi_mouse_out(box->ng);
}

static void
_cb_drop_move(void *data, const char *type EINA_UNUSED, void *event_info)
{
   E_Event_Dnd_Move *ev = event_info;
   _drop_move(data, ev->x, ev->y);
}

static void
_item_urgent_set(Ngi_Item_Taskbar *it, Eina_Bool urgent)
{
   Ng *ng = it->base.box->ng;

   if (it->urgent == urgent) return;
   it->urgent = urgent;
   ngi_item_signal_emit(&it->base, urgent ? "e,state,taskbar,urgent,on" :
                                             "e,state,taskbar,urgent,off");
   if (ng->cfg->autohide_show_urgent) ngi_bar_lock(ng, urgent);
}

static void
_client_update(Ngi_Box *box, E_Client *ec, int type, unsigned int property)
{
   Ngi_Item_Taskbar *it = _client_find(box, ec);

   if (type == E_EVENT_CLIENT_REMOVE || !_client_check(box, ec))
     {
        if (it && !it->base.delete_me) ngi_item_remove(&it->base);
        return;
     }
   if (!it)
     {
        _item_new(box, ec);
        return;
     }
   if (it->base.delete_me)
     {
        /* A quick desk change can reverse an in-progress removal. */
        ngi_item_show(&it->base, 1);
        ngi_thaw(box->ng);
        property |= E_CLIENT_PROPERTY_ICON | E_CLIENT_PROPERTY_TITLE;
     }

   if (property & E_CLIENT_PROPERTY_TITLE) _item_set_label(it);
   if (property & E_CLIENT_PROPERTY_ICON) _item_set_icon(it);
   _item_urgent_set(it, ec->urgent);
   if (type == E_EVENT_CLIENT_FOCUS_IN || type == E_EVENT_CLIENT_FOCUS_OUT)
     ngi_item_signal_emit(&it->base, ec->focused ? "e,state,taskbar,focus,on" :
                                                   "e,state,taskbar,focus,off");
   if (type == E_EVENT_CLIENT_ICONIFY || type == E_EVENT_CLIENT_UNICONIFY)
     ngi_item_signal_emit(&it->base, ec->iconic ? "e,state,taskbar,iconic,on" :
                                                  "e,state,taskbar,iconic,off");
}

static Eina_Bool
_cb_client_event(void *data, int type, void *event)
{
   E_Event_Client *ev = event;
   unsigned int property = 0;

   if (type == E_EVENT_CLIENT_PROPERTY)
     property = ((E_Event_Client_Property *)event)->property;
   _client_update(data, ev->ec, type, property);
   return ECORE_CALLBACK_PASS_ON;
}

static Eina_Bool
_cb_desk_show(void *data, int type, void *event)
{
   E_Event_Desk_Show *ev = event;
   Ngi_Box *box = data;
   E_Client *ec;
   Eina_List *l;

   if (ev->desk->zone == box->ng->zone && box->cfg->taskbar_show_desktop)
     EINA_LIST_FOREACH(e_comp->clients, l, ec)
       _client_update(box, ec, type, 0);

   return ECORE_CALLBACK_PASS_ON;
}

/* ***************************  TASKBAR  ITEM  *************************** */

static void
_item_new(Ngi_Box *box, E_Client *ec)
{
   Ngi_Item_Taskbar *it, *l_it = NULL, *ll_it = NULL;
   Ngi_Item *item;
   Eina_List *l;

   if (!_client_check(box, ec))
      return;

   if (_client_find(box, ec))
      return;

   it = E_NEW(Ngi_Item_Taskbar, 1);
   it->base.box = box;
   item = (Ngi_Item*) it;
   ngi_item_init_defaults(item);

   e_object_ref(E_OBJECT(ec));
   it->client = ec;

   it->base.cb_free       = _item_cb_free;
   it->base.cb_mouse_down = _item_cb_mouse_down;
   it->base.cb_mouse_up   = _item_cb_mouse_up;
   it->base.cb_drag_start = _item_cb_drag_start;

   _item_set_icon(it);
   _item_set_label(it);

   if ((box->cfg->taskbar_group_apps) &&
       (ec->icccm.class && ec->icccm.class[0]))
     {
	it->class = eina_stringshare_ref(ec->icccm.class);

	EINA_LIST_FOREACH(box->items, l, l_it)
	  {
	     if (!l_it->class)
	       {
		  continue;
	       }
	     else if (l_it->class == it->class)
	       {
		  ll_it = l_it;
	       }
	     else if ((ll_it) && (l_it->class != it->class))
	       {
		  break;
	       }
	  }
     }

   if (ll_it)
     box->items = eina_list_append_relative(box->items, it, ll_it);
   else if (box->cfg->taskbar_append_right)
     box->items = eina_list_append(box->items, it);
   else
     box->items = eina_list_prepend(box->items, it);

   ngi_item_show(item, 0);
   if (ec->focused) ngi_item_signal_emit(item, "e,state,taskbar,focus,on");
   _item_urgent_set(it, ec->urgent);
}

static void
_item_cb_free(Ngi_Item *item)
{
   Ngi_Item_Taskbar *it = (Ngi_Item_Taskbar *) item;

   if (it->urgent && item->box->ng->cfg->autohide_show_urgent)
     ngi_bar_lock(item->box->ng, 0);
   e_object_unref(E_OBJECT(it->client));
   eina_stringshare_del(it->class);
   if (it->o_proxy) evas_object_del(it->o_proxy);
   if (it->o_icon) evas_object_del(it->o_icon);
}

static void
_item_set_icon(Ngi_Item_Taskbar *it)
{
   Evas_Object *o, *oo;
   Evas *e = it->base.box->ng->evas;

   if (it->o_icon)
     {
	edje_object_part_unswallow(it->base.obj, it->o_icon);
	evas_object_del(it->o_icon);
     }
   if (it->o_proxy)
     {
	edje_object_part_unswallow(it->base.over, it->o_proxy);
	evas_object_del(it->o_proxy);
     }

   it->o_icon = it->o_proxy = NULL;
   o = e_client_icon_add(it->client, e);
   if (!o) return;
   edje_object_part_swallow(it->base.obj, "e.swallow.content", o);
   evas_object_show(o);
   it->o_icon = o;

   oo = evas_object_image_filled_add(e);
   evas_object_image_fill_set(oo, 0, 0, 1, 1);
   evas_object_image_source_set(oo, it->base.obj);
   edje_object_part_swallow(it->base.over, "e.swallow.content", oo);
   evas_object_show(oo);
   it->o_proxy = oo;

   if (it->client->iconic)
      ngi_item_signal_emit((Ngi_Item*)it, "e,state,taskbar,iconic,on");
   if (it->urgent)
     ngi_item_signal_emit((Ngi_Item*)it, "e,state,taskbar,urgent,on");
}

static void
_item_set_label(Ngi_Item_Taskbar *it)
{
   const char *title = e_client_util_name_get(it->client);

   if (!title || !title[0]) title = D_("No name!");
   if (eina_unicode_utf8_get_len(title) > 36)
     {
        int left = 0, right = strlen(title);
        const char *label;

        for (int i = 0; i < 18; i++)
          {
             eina_unicode_utf8_next_get(title, &left);
             eina_unicode_utf8_get_prev(title, &right);
          }
        label = eina_stringshare_printf("%.*s...%s", left, title, title + right);
        ngi_item_label_set(&it->base, label);
        eina_stringshare_del(label);
     }
   else
     ngi_item_label_set(&it->base, title);
}

/* **************************  ITEM  CALLBACKS  ************************** */

static void
_item_cb_mouse_down(Ngi_Item *item, Evas_Event_Mouse_Down *ev)
{
   Ngi_Item_Taskbar *it = (Ngi_Item_Taskbar *) item;
   Evas_Coord x, y, w, h;
   E_Client *ec;
   Ng *ng;

   ng = item->box->ng;
   ec = it->client;

   if (ev->button == 3 && ec)
     {
        int dir = E_MENU_POP_DIRECTION_AUTO;
        evas_object_geometry_get(item->obj, &x, &y, &w, &h);

        switch(ng->cfg->orient)
          {
           case E_GADCON_ORIENT_TOP:
              dir = E_MENU_POP_DIRECTION_DOWN;
              y += h;
              break;

           case E_GADCON_ORIENT_BOTTOM:
              dir = E_MENU_POP_DIRECTION_UP;
              break;

           case E_GADCON_ORIENT_LEFT:
              dir = E_MENU_POP_DIRECTION_RIGHT;
              x += w;
              break;

           case E_GADCON_ORIENT_RIGHT:
              dir = E_MENU_POP_DIRECTION_LEFT;
              break;
          } /* switch */
        ngi_border_menu_show(item->box, it->client, x, y, dir, ev->timestamp);
     }
   else if (ev->button == 1 && (ev->flags & EVAS_BUTTON_DOUBLE_CLICK) && !it->client->iconic)
     {
        if (!ec->lock_user_iconify) e_client_iconify(ec);
     }
   else
      item->mouse_down = 1;
}

static void
_item_cb_mouse_up(Ngi_Item *item, Evas_Event_Mouse_Up *ev)
{
   Ngi_Item_Taskbar *it = (Ngi_Item_Taskbar *) item;
   E_Client *ec = it->client;

   if (!item->mouse_down)
      return;

   item->mouse_down = 0;

   if (ev->button != 1 || e_object_is_del(E_OBJECT(ec))) return;

   _item_urgent_set(it, EINA_FALSE);
   e_client_activate(ec, EINA_TRUE);
}

static void
_item_cb_drag_start(Ngi_Item *item)
{
   Ngi_Item_Taskbar *it = (Ngi_Item_Taskbar *)item;
   E_Client *ec = it->client;
   E_Drag *drag;
   Evas_Coord x, y, w, h;
   const char *types[] = { "enlightenment/border" };

   if (e_object_is_del(E_OBJECT(ec))) return;
   evas_object_geometry_get(item->obj, &x, &y, &w, &h);
   drag = e_drag_new(x, y, types, 1, ec, -1, NULL, _item_cb_drag_end);
   if (!drag) return;
   if (ngi_drag_start(item->box->ng, drag, e_client_icon_add(ec, drag->evas), w, h))
     e_object_ref(E_OBJECT(ec));
}

static void
_item_cb_drag_end(E_Drag *drag, int dropped)
{
   E_Client *ec = drag->data;
   E_Zone *zone = ec->zone;

   if (!dropped && zone && !e_object_is_del(E_OBJECT(ec)))
     {
        E_Desk *desk = e_desk_current_get(zone);
        int x = drag->x + drag->dx - ec->w / 2;
        int y = drag->y + drag->dy - ec->h / 2;

        if (!ec->sticky && desk != ec->desk) e_client_desk_set(ec, desk);
        if (!ec->lock_user_location && !ec->fullscreen && !ec->maximized)
          {
             x = MAX(zone->x, MIN(x, zone->x + zone->w - ec->w));
             y = MAX(zone->y, MIN(y, zone->y + zone->h - ec->h));
             evas_object_move(ec->frame, x, y);
          }
        e_client_activate(ec, EINA_TRUE);
     }
   e_object_unref(E_OBJECT(ec));
}
