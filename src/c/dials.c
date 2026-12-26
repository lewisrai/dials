#include <pebble.h>

static Window* s_window = NULL;
static GRect s_bounds = GRect(0, 0, 260, 260);
static BitmapLayer* s_face_layer = NULL;
static GBitmap* s_face_bitmap = NULL;

#define QUARTER_TRIG_MAX_ANGLE (TRIG_MAX_ANGLE / 4)
#define OCTANT_TRIG_MAX_ANGLE (TRIG_MAX_ANGLE / 8)

enum {
    LETTER_T,
    LETTER_U,
    LETTER_E,
    LETTER_N,
    LETTER_S,
    LETTER_A,
    LETTER_D,
    LETTER_F,
    LETTER_H,
    LETTER_I,
    LETTER_M,
    LETTER_O,
    LETTER_R,
    LETTER_W,
};

static const int32_t s_weekday_glyphs[7][3] = {
    {LETTER_S, LETTER_U, LETTER_N}, {LETTER_M, LETTER_O, LETTER_N}, {LETTER_T, LETTER_U, LETTER_E},
    {LETTER_W, LETTER_E, LETTER_D}, {LETTER_T, LETTER_H, LETTER_U}, {LETTER_F, LETTER_R, LETTER_I},
    {LETTER_S, LETTER_A, LETTER_T},
};

static Layer* s_overlay_layer = NULL;
static const int32_t* s_weekday = s_weekday_glyphs[0];
static int32_t s_monthday = 0;
static int32_t s_battery_hand_trigangle = 0;
static int32_t s_notification_hand_trigangle = 0;
static int32_t s_step_hand_trigangle = 0;
static int32_t s_hour_hand_trigangle = 0;
static int32_t s_minute_hand_trigangle = 0;

static const GPoint s_east_dial = GPoint(180, 130);
static const GPoint s_south_dial = GPoint(130, 180);
static const GPoint s_west_dial = GPoint(80, 130);
static const GPoint s_center = GPoint(130, 130);

static void draw_letter(GContext* ctx, int32_t letter_enum, int16_t x, int16_t y) {
    switch (letter_enum) {
    case LETTER_T:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 1, 1, 10), 0, GCornerNone);
        break;
    case LETTER_U:
        graphics_fill_rect(ctx, GRect(x, y, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case LETTER_E:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 5, 1), 0, GCornerNone);
        break;
    case LETTER_N:
        graphics_fill_rect(ctx, GRect(x, y, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 6), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 2, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 3, 1, 8), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 3, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 6, 2, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 8, 1, 3), 0, GCornerNone);
        break;
    case LETTER_S:
        graphics_fill_rect(ctx, GRect(x + 1, y, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 4, 1), 0, GCornerNone);
        break;
    case LETTER_A:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 5), 0, GCornerNone);
        break;
    case LETTER_D:
        graphics_fill_rect(ctx, GRect(x, y, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 4, 1), 0, GCornerNone);
        break;
    case LETTER_F:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 5), 0, GCornerNone);
        break;
    case LETTER_H:
        graphics_fill_rect(ctx, GRect(x, y, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 5), 0, GCornerNone);
        break;
    case LETTER_I:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 5, 1), 0, GCornerNone);
        break;
    case LETTER_M:
        graphics_fill_rect(ctx, GRect(x, y, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 1, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 2, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 2, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 2, 1, 9), 0, GCornerNone);
        break;
    case LETTER_O:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case LETTER_R:
        graphics_fill_rect(ctx, GRect(x, y, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 6, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 7, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 9, 1, 2), 0, GCornerNone);
        break;
    case LETTER_W:
        graphics_fill_rect(ctx, GRect(x, y, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 6, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 9, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 9, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 10, 1, 1), 0, GCornerNone);
        break;
    }
}

static void draw_number(GContext* ctx, int32_t number, int16_t x, int16_t y) {
    switch (number) {
    case 0:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 1:
        graphics_fill_rect(ctx, GRect(x + 2, y, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 1, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 2, 1, 8), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 2:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 5, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 6, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 7, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 8, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 5, 1), 0, GCornerNone);
        break;
    case 3:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 5, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 9, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 4:
        graphics_fill_rect(ctx, GRect(x + 3, y, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 1, 2, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 2, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 2, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 3, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 7, 1, 4), 0, GCornerNone);
        break;
    case 5:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 9, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 6:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 7:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 3, y + 3, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 2, y + 5, 1, 6), 0, GCornerNone);
        break;
    case 8:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 9:
        graphics_fill_rect(ctx, GRect(x + 1, y, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 9, 1, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    default:
        break;
    }
}

static void init(void);
static void window_load(Window* window);
static void window_unload(Window* window);
static void deinit(void);

static void battery_handler(BatteryChargeState state) {
    s_battery_hand_trigangle = DEG_TO_TRIGANGLE((state.charge_percent * 3) - 150);
}

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
    s_weekday = s_weekday_glyphs[tick_time->tm_wday % 7];
    s_monthday = tick_time->tm_mday;

    int32_t steps = health_service_sum_today(HealthMetricStepCount);
    steps = steps > 10000 ? 10000 : steps;

    s_step_hand_trigangle = DEG_TO_TRIGANGLE((steps * 3 / 100) - 150);

    int32_t minutes = tick_time->tm_min;

    s_hour_hand_trigangle = DEG_TO_TRIGANGLE((tick_time->tm_hour % 12) * 30 + minutes * 0.5);
    s_minute_hand_trigangle = DEG_TO_TRIGANGLE(minutes * 6);

    layer_mark_dirty(s_overlay_layer);
}

static void overlay_update(Layer* layer, GContext* ctx) {
    graphics_context_set_fill_color(ctx, GColorPastelYellow);

    draw_letter(ctx, s_weekday[0], 113, 82);
    draw_letter(ctx, s_weekday[1], 119, 82);
    draw_letter(ctx, s_weekday[2], 125, 82);
    draw_number(ctx, s_monthday / 10, 136, 82);
    draw_number(ctx, s_monthday % 10, 142, 82);

    draw_hand(ctx, s_east_dial, s_battery_hand_trigangle, 2, 16, 0);
    draw_hand(ctx, s_south_dial, s_notification_hand_trigangle, 2, 16, 0);
    draw_hand(ctx, s_west_dial, s_step_hand_trigangle, 2, 16, 0);
    draw_hand(ctx, s_center, s_hour_hand_trigangle, 3, 60, 12);
    draw_hand(ctx, s_center, s_minute_hand_trigangle, 3, 96, 12);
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

    s_face_layer = bitmap_layer_create(s_bounds);
    s_face_bitmap = gbitmap_create_with_resource(RESOURCE_ID_FACE);
    bitmap_layer_set_bitmap(s_face_layer, s_face_bitmap);
    layer_add_child(root, bitmap_layer_get_layer(s_face_layer));

    s_overlay_layer = layer_create(s_bounds);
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
