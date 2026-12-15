#ifndef E_MOD_MAIN_H
#define E_MOD_MAIN_H

#include <e.h>

#ifdef ENGAGE_NLS
# include <libintl.h>
# define D_(string) dgettext("engage", string)
#else
# define D_(string) (string)
#endif

#define MOD_CONFIG_FILE_EPOCH 0x0001
#define MOD_CONFIG_FILE_GENERATION 0x0001
#define MOD_CONFIG_FILE_VERSION					\
  ((MOD_CONFIG_FILE_EPOCH << 16) | MOD_CONFIG_FILE_GENERATION)

#define AUTOHIDE_NONE		0
#define AUTOHIDE_NORMAL		1
#define AUTOHIDE_FULLSCREEN	2
#define AUTOHIDE_OVERLAP	3

#undef DBG
#undef INF
#undef WRN
#undef ERR
#undef CRI
#define DBG(...)            EINA_LOG_DOM_DBG(engage_log, __VA_ARGS__)
#define INF(...)            EINA_LOG_DOM_INFO(engage_log, __VA_ARGS__)
#define WRN(...)            EINA_LOG_DOM_WARN(engage_log, __VA_ARGS__)
#define ERR(...)            EINA_LOG_DOM_ERR(engage_log, __VA_ARGS__)
#define CRI(...)            EINA_LOG_DOM_CRIT(engage_log, __VA_ARGS__)
extern int engage_log;


typedef struct _Config             Config;
typedef struct _Config_Item        Config_Item;
typedef struct _Config_Box         Config_Box;
typedef struct _Config_Gadcon      Config_Gadcon;
typedef struct _Ng                 Ng;
typedef struct _Ngi_Item           Ngi_Item;
typedef struct _Ngi_Item_Launcher  Ngi_Item_Launcher;
typedef struct _Ngi_Item_Taskbar   Ngi_Item_Taskbar;
typedef struct _Ngi_Item_Gadcon    Ngi_Item_Gadcon;
typedef struct _Ngi_Box            Ngi_Box;

struct _Config
{
  int            version;

  E_Module      *module;
  Eina_List     *items;
  char          *theme_path;

  Ecore_Idler    *init_idler;
  E_Config_Dialog *cfd;
  Eina_List       *handlers;
};

struct _Config_Item
{
  Ng            *ng;

  int            show_label;
  int            show_background;
  int            zone;
  int            orient;
  int            size;
  int	         autohide;
  int	         autohide_show_urgent;
  int            hide_below_windows;
  float          zoomfactor;
  float          zoom_range;
  float	         hide_timeout;
  float	         zoom_duration;
  int            alpha;
  int            mouse_over_anim;
  enum
    {
       ENGAGE_ABOVE_ALL,
       ENGAGE_BELOW_FULLSCREEN,
       ENGAGE_ON_DESKTOP
    } stacking;


  int            lock_deskswitch;

  Eina_List     *boxes;

  E_Config_Dialog *config_dialog;
};

struct _Config_Box
{
  enum { launcher, taskbar, gadcon } type;

  int            taskbar_skip_dialogs;
  int            taskbar_adv_bordermenu;
  int            taskbar_show_iconified;
  int            taskbar_show_desktop;
  int            taskbar_append_right;
  int            taskbar_group_apps;

  const char    *launcher_app_dir;
  int            launcher_lock_dnd;

  Eina_List     *gadcon_items;

  Ngi_Box       *box;
  E_Config_Dialog *config_dialog;
};

struct _Config_Gadcon
{
  const char    *name;
};



struct _Ng
{
  Evas_Object     *input;
  E_Layer          layer;
  Evas            *evas;
  Eina_List       *boxes;

  Config_Item     *cfg;

  E_Zone          *zone;
  E_Zone_Obstacle *obstacle;

  Evas_Object     *o_bg;
  Evas_Object     *o_frame;
  Evas_Object     *o_label;

  Evas_Object     *clip;
  Evas_Object     *bg_clip;
  unsigned char    changed : 1;

  int              pos;  /* mouse position    */
  double           size; /* current icon size */

  enum { unzoomed, zooming, zoomed, unzooming } state;
  enum { hidden, hiding, showing, show } hide_state;
  int              hide;

  double           zoom;
  double           start_zoom;
  double           start_hide;

  Eina_List       *items_show;
  Eina_List       *items_remove;

  Ngi_Item        *item_active;

  int              hide_step;

  /*w = width of the bar when it is NOT zoomed*/
  int              w, start;
  Eina_Bool        horizontal;
  int              mouse_in;
  int              show_bar;

  int              dnd;
  Ngi_Item        *item_drag;

  Eina_List       *handlers;

  Ecore_Animator  *animator;
  Ecore_Timer     *mouse_in_timer;
  Ecore_Timer     *menu_wait_timer;
  E_Menu          *menu;
  E_Drag          *drag;

  struct
  {
    int clip_separator;
    int separator_width;
    int item_spacing;
    int edge_offset;
    int bg_offset;
    double fade_duration;
  } opt;
};

struct _Ngi_Item
{
  Ngi_Box        *box;

  Evas_Object    *obj;
  Evas_Object    *over;

  const char     *label;

  unsigned int    mouse_down;
  int             pos;
  double          scale;

  struct
  {
    int            x, y;
  } drag;

  void (*cb_free)       (Ngi_Item *it);
  void (*cb_mouse_down) (Ngi_Item *it, Evas_Event_Mouse_Down *ev);
  void (*cb_mouse_up)   (Ngi_Item *it, Evas_Event_Mouse_Up *ev);
  void (*cb_drag_start) (Ngi_Item *it);

  double start_time;

  int delete_me;
};

struct _Ngi_Item_Launcher
{
  Ngi_Item base;

  Evas_Object    *o_icon;
  Evas_Object    *o_proxy;

  Efreet_Desktop *app;
};


struct _Ngi_Item_Taskbar
{
  Ngi_Item base;

  Evas_Object    *o_icon;
  Evas_Object    *o_proxy;

  E_Client       *client;

  unsigned int urgent;
  const char  *class; /* store icccm.class...*/
};

struct _Ngi_Item_Gadcon
{
  Ngi_Item base;

  Evas_Object    *o_proxy;

  E_Gadcon       *gadcon;
  Config_Gadcon  *cfg_gadcon;

};


struct _Ngi_Box
{
  Ng              *ng;
  Config_Box      *cfg;
  Eina_List       *handlers;
  Eina_List       *items;
  Ecore_Timer     *dnd_timer;
  E_Drop_Handler  *drop_handler;
  Ngi_Item        *item_drop;
  Evas_Object     *separator;
  Evas_Coord       pos, w;

  E_Order         *apps;

  E_Config_Dialog *cfd;
};

E_API extern E_Module_Api e_modapi;
E_API void *e_modapi_init     (E_Module *m);
E_API int   e_modapi_shutdown (E_Module *m);
E_API int   e_modapi_save     (E_Module *m);
E_Config_Dialog *ngi_instances_config(Evas_Object *parent, const char *params);

Ng          *ngi_new                          (Config_Item *ci);
void         ngi_free                         (Ng *ng);
void         ngi_reposition                   (Ng *ng);
void         ngi_input_extents_calc           (Ng *ng);
void         ngi_freeze                       (Ng *ng);
void         ngi_thaw                         (Ng *ng);
void         ngi_animate                      (Ng *ng);
void         ngi_mouse_in                     (Ng *ng);
void         ngi_mouse_out                    (Ng *ng);
Ngi_Item *   ngi_item_at_position_get         (Ng *ng);
void         ngi_bar_lock                     (Ng *ng, int lock);
Config_Item *ngi_bar_config_new               (int zone_num);

void         ngi_config_item_free             (Config_Item *ci);
void         ngi_config_box_free              (Config_Box *box);
Eina_Bool    ngi_drag_start                   (Ng *ng, E_Drag *drag, Evas_Object *icon, int w, int h);

Ngi_Box     *ngi_box_new                      (Ng *ng);
void         ngi_box_free                     (Ngi_Box *box);

void         ngi_configure_module             (Config_Item *ci);
void         ngi_configure_box                (Ngi_Box *box);

void         ngi_item_init_defaults           (Ngi_Item *it);
void         ngi_item_label_set(Ngi_Item *it, const char *label);


void         ngi_item_free                    (Ngi_Item *it);
void         ngi_item_show                    (Ngi_Item *it, int instant);
void         ngi_item_remove                  (Ngi_Item *it);
void         ngi_item_mouse_down              (Ngi_Item *it, Evas_Event_Mouse_Down *ev);
void         ngi_item_mouse_up                (Ngi_Item *it, Evas_Event_Mouse_Up *ev);
void         ngi_item_mouse_in                (Ngi_Item *it);
void         ngi_item_mouse_out               (Ngi_Item *it);
void         ngi_item_signal_emit             (Ngi_Item *it, char *sig);
void         ngi_item_activate                (Ng *ng);

const char  *ngi_launcher_default_get          (void);
void         ngi_launcher_new                 (Ng *ng, Config_Box *cfg_box);
void         ngi_launcher_remove              (Ngi_Box *box);

void         ngi_taskbar_new                  (Ng *ng, Config_Box *cfg_box);
void         ngi_taskbar_remove               (Ngi_Box *box);

void         ngi_gadcon_init                  (void);
void         ngi_gadcon_shutdown              (void);
void         ngi_gadcon_new                   (Ng *ng, Config_Box *cfg_box);
void         ngi_gadcon_remove                (Ngi_Box *box);
void         ngi_gadcon_config                (Ngi_Box *box);

void         ngi_border_menu_show             (Ngi_Box *box, E_Client *ec,
                                               Evas_Coord x, Evas_Coord y,
                                               int dir, unsigned int timestamp);

Eina_Bool    ngi_object_theme_set(Evas_Object *obj, const char *part);
E_Config_Dialog *ngi_configure_one(Evas_Object *parent, const char *params);

extern Config *ngi_config;
extern E_Config_DD *ngi_conf_edd;
extern E_Config_DD *ngi_conf_item_edd;
extern E_Config_DD *ngi_conf_box_edd;
extern E_Config_DD *ngi_conf_gadcon_edd;
#endif
