#include <pebble.h>

static Window* s_window = NULL;
static BitmapLayer* s_face_layer = NULL;
static GBitmap* s_face_bitmap = NULL;

static Layer* s_overlay_layer = NULL;
static GFont s_font = 0;
static char s_date_buffer[8] = {0};
static int32_t s_battery_hand_trigangle = 0;
static int32_t s_notification_hand_trigangle = 0;
static int32_t s_step_hand_trigangle = 0;
static int32_t s_hour_hand_trigangle = 0;
static int32_t s_minute_hand_trigangle = 0;

static void init(void);
static void window_load(Window* window);
static void window_unload(Window* window);
static void deinit(void);

static void battery_handler(BatteryChargeState state) {
    s_battery_hand_trigangle = DEG_TO_TRIGANGLE((state.charge_percent * 3) - 150);
}

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
    int32_t hours = tick_time->tm_hour % 12;
    int32_t minutes = tick_time->tm_min;

    s_hour_hand_trigangle = DEG_TO_TRIGANGLE(hours * 30 + minutes * 0.5);
    s_minute_hand_trigangle = DEG_TO_TRIGANGLE(minutes * 6);

    strftime(s_date_buffer, 8, "%a %d", tick_time);

    int32_t steps = health_service_sum_today(HealthMetricStepCount);
    steps = steps > 10000 ? 10000 : steps;

    s_step_hand_trigangle = DEG_TO_TRIGANGLE((steps * 3 / 100) - 150);

    layer_mark_dirty(s_overlay_layer);
}

static void overlay_update(Layer* layer, GContext* ctx) {
    graphics_context_set_antialiased(ctx, false);
    graphics_context_set_text_color(ctx, GColorPastelYellow);

    graphics_draw_text(ctx, s_date_buffer, s_font, GRect(111, 80, 38, 1), GTextOverflowModeFill,
                       GTextAlignmentCenter, NULL);
}

int main(void) {
    init();
    app_event_loop();
    deinit();
}

static void init(void) {
    s_window = window_create();

    window_set_window_handlers(s_window,
                               (WindowHandlers){.load = window_load, .unload = window_unload});

    window_stack_push(s_window, false);

    battery_state_service_subscribe(battery_handler);
    battery_handler(battery_state_service_peek());

    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
};

static void window_load(Window* window) {
    Layer* root = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(root);

    s_face_layer = bitmap_layer_create(bounds);
    s_face_bitmap = gbitmap_create_with_resource(RESOURCE_ID_FACE);
    bitmap_layer_set_bitmap(s_face_layer, s_face_bitmap);
    layer_add_child(root, bitmap_layer_get_layer(s_face_layer));

    s_font = fonts_get_system_font(FONT_KEY_GOTHIC_18);

    s_overlay_layer = layer_create(bounds);
    layer_set_update_proc(s_overlay_layer, overlay_update);
    layer_add_child(root, s_overlay_layer);
};

static void window_unload(Window* window) {
    layer_destroy(s_overlay_layer);

    bitmap_layer_destroy(s_face_layer);
    gbitmap_destroy(s_face_bitmap);
};

static void deinit(void) {
    battery_state_service_unsubscribe();

    tick_timer_service_unsubscribe();

    window_destroy(s_window);
};
