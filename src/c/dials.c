#include <pebble.h>

static Window* s_window = NULL;
static BitmapLayer* s_face_layer = NULL;
static GBitmap* s_face_bitmap = NULL;

static Layer* s_overlay_layer = NULL;
static int32_t s_weekday = 0;
static int32_t s_monthday = 0;
static int32_t s_battery_hand_trig = 0;
static int32_t s_notification_hand_trig = 0;
static int32_t s_step_hand_trig = 0;
static int32_t s_hour_hand_trig = 0;
static int32_t s_minute_hand_trig = 0;

static const GRect s_bounds = GRect(0, 0, 260, 260);

static void init(void);
static void load(Window* window);
static void unload(Window* window);
static void deinit(void);
static void draw_date(GContext* ctx, int32_t weekday);
static void draw_number(GContext* ctx, int32_t number, int16_t x, int16_t y);
static void draw_hand(GContext* ctx, int32_t trig, int32_t pivot_x, int32_t pivot_y, int32_t width,
                      int32_t start, int32_t end);

static void battery_handler(BatteryChargeState state) {
    s_battery_hand_trig = (state.charge_percent - 50) * TRIG_MAX_ANGLE / 120;
}

static void tick_handler(struct tm* tick_time, TimeUnits units_changed) {
    s_weekday = tick_time->tm_wday;
    s_monthday = tick_time->tm_mday;

    int32_t steps = health_service_sum_today(HealthMetricStepCount);

    if (steps > 10000) {
        steps = 10000;
    }

    s_step_hand_trig = (steps - 5000) * TRIG_MAX_ANGLE / 12000;

    s_minute_hand_trig = tick_time->tm_min * TRIG_MAX_ANGLE / 60;
    s_hour_hand_trig = ((tick_time->tm_hour % 12 * TRIG_MAX_ANGLE) + s_minute_hand_trig) / 12;

    layer_mark_dirty(s_overlay_layer);
}

static void overlay_update(Layer* layer, GContext* ctx) {
    graphics_context_set_fill_color(ctx, GColorPastelYellow);
    draw_date(ctx, s_weekday);
    draw_number(ctx, s_monthday / 10, 136, 82);
    draw_number(ctx, s_monthday % 10, 142, 82);
    draw_hand(ctx, s_battery_hand_trig, 180, 130, 2, 0, 16);
    draw_hand(ctx, s_notification_hand_trig, 130, 180, 2, 0, 16);
    draw_hand(ctx, s_step_hand_trig, 80, 130, 2, 0, 16);

    draw_hand(ctx, s_hour_hand_trig, 130, 130, 6, 54, 66);
    graphics_context_set_fill_color(ctx, GColorWhite);
    draw_hand(ctx, s_hour_hand_trig, 130, 130, 6, -12, 54);
    draw_hand(ctx, s_minute_hand_trig, 130, 130, 4, 18, 114);
    graphics_context_set_fill_color(ctx, GColorPastelYellow);
    draw_hand(ctx, s_minute_hand_trig, 130, 130, 4, -18, 18);

    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_rect(ctx, GRect(128, 124, 4, 12), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(124, 128, 12, 4), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(125, 126, 10, 8), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(126, 125, 8, 10), 0, GCornerNone);
    graphics_context_set_fill_color(ctx, GColorPastelYellow);
    graphics_fill_rect(ctx, GRect(128, 125, 4, 10), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(126, 126, 8, 8), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(125, 128, 10, 4), 0, GCornerNone);
    graphics_context_set_fill_color(ctx, GColorBlack);
    graphics_fill_rect(ctx, GRect(129, 128, 2, 4), 0, GCornerNone);
    graphics_fill_rect(ctx, GRect(128, 129, 4, 2), 0, GCornerNone);
}

int main(void) {
    init();
    app_event_loop();
    deinit();
}

static void init(void) {
    s_window = window_create();

    window_set_window_handlers(s_window, (WindowHandlers){.load = load, .unload = unload});

    window_stack_push(s_window, false);

    battery_state_service_subscribe(battery_handler);
    battery_handler(battery_state_service_peek());

    tick_timer_service_subscribe(MINUTE_UNIT, tick_handler);
};

static void load(Window* window) {
    Layer* root = window_get_root_layer(window);

    s_face_layer = bitmap_layer_create(s_bounds);
    s_face_bitmap = gbitmap_create_with_resource(RESOURCE_ID_FACE);
    bitmap_layer_set_bitmap(s_face_layer, s_face_bitmap);
    layer_add_child(root, bitmap_layer_get_layer(s_face_layer));

    s_overlay_layer = layer_create(s_bounds);
    layer_set_update_proc(s_overlay_layer, overlay_update);
    layer_add_child(root, s_overlay_layer);
};

static void unload(Window* window) {
    layer_destroy(s_overlay_layer);

    bitmap_layer_destroy(s_face_layer);
    gbitmap_destroy(s_face_bitmap);
};

static void deinit(void) {
    battery_state_service_unsubscribe();

    tick_timer_service_unsubscribe();

    window_destroy(s_window);
};

static void draw_date(GContext* ctx, int32_t weekday) {
    switch (weekday) {
    case 0:
        graphics_fill_rect(ctx, GRect(113, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(113, 83, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(114, 87, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(117, 88, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(113, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 82, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 84, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(127, 86, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(128, 89, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(129, 82, 1, 11), 0, GCornerNone);
        break;
    case 1:
        graphics_fill_rect(ctx, GRect(113, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(114, 84, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(115, 86, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(116, 84, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(117, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 83, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 83, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 84, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(127, 86, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(128, 89, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(129, 82, 1, 11), 0, GCornerNone);
        break;
    case 2:
        graphics_fill_rect(ctx, GRect(113, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(115, 83, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 82, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 82, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 87, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 92, 4, 1), 0, GCornerNone);
        break;
    case 3:
        graphics_fill_rect(ctx, GRect(113, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(114, 89, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(115, 86, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(116, 89, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(117, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 82, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 87, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 82, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(129, 83, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 92, 3, 1), 0, GCornerNone);
        break;
    case 4:
        graphics_fill_rect(ctx, GRect(113, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(113, 83, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 87, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(126, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(129, 82, 1, 10), 0, GCornerNone);
        break;
    case 5:
        graphics_fill_rect(ctx, GRect(113, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(114, 82, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(114, 87, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 82, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 83, 1, 4), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 87, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(122, 88, 1, 2), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 90, 1, 3), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(127, 83, 1, 9), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 92, 5, 1), 0, GCornerNone);
        break;
    case 6:
        graphics_fill_rect(ctx, GRect(113, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(113, 83, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(114, 87, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(117, 88, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(113, 92, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(119, 82, 1, 11), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 82, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(123, 83, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(120, 87, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(125, 82, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(127, 83, 1, 10), 0, GCornerNone);
        break;
    }
}

static void draw_number(GContext* ctx, int32_t number, int16_t x, int16_t y) {
    switch (number) {
    case 0:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 9), 0, GCornerNone);
        break;
    case 1:
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 11), 0, GCornerNone);
        break;
    case 2:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 6, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 4, 1), 0, GCornerNone);
        break;
    case 3:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 4, 1), 0, GCornerNone);
        break;
    case 4:
        graphics_fill_rect(ctx, GRect(x, y, 1, 6), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y, 1, 11), 0, GCornerNone);
        break;
    case 5:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 6, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 4, 1), 0, GCornerNone);
        break;
    case 6:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 4, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 5, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 3, 1), 0, GCornerNone);
        break;
    case 7:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 10), 0, GCornerNone);
        break;
    case 8:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 10, 3, 1), 0, GCornerNone);
        break;
    case 9:
        graphics_fill_rect(ctx, GRect(x, y, 5, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 1, 1, 5), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 1, y + 5, 3, 1), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x + 4, y + 1, 1, 10), 0, GCornerNone);
        graphics_fill_rect(ctx, GRect(x, y + 10, 4, 1), 0, GCornerNone);
        break;
    }
}

static void draw_hand(GContext* ctx, int32_t trig, int32_t pivot_x, int32_t pivot_y, int32_t width,
                      int32_t start, int32_t end) {
    int32_t dir_x_p16 = sin_lookup(trig);
    int32_t dir_y_p16 = -cos_lookup(trig);

    bool scan_x_dir = abs(dir_x_p16) > abs(dir_y_p16);

    int32_t dir_minor_p16 = scan_x_dir ? dir_y_p16 : dir_x_p16;
    int32_t dir_major_p16 = scan_x_dir ? dir_x_p16 : dir_y_p16;
    int32_t per_minor_p16 = scan_x_dir ? dir_x_p16 : -dir_y_p16;
    int32_t per_major_p16 = scan_x_dir ? -dir_y_p16 : dir_x_p16;
    int32_t piv_minor = scan_x_dir ? pivot_y : pivot_x;
    int32_t piv_major = scan_x_dir ? pivot_x : pivot_y;

    int32_t pad = width + 2;
    int32_t trace_from = dir_major_p16 < 0 ? end + pad : start - pad;
    int32_t trace_to = dir_major_p16 < 0 ? start - pad : end + pad;

    int32_t minor_start = piv_minor + ((dir_minor_p16 * trace_from) >> 16);
    int32_t major_start = piv_major + ((dir_major_p16 * trace_from) >> 16);
    int32_t minor_end = piv_minor + ((dir_minor_p16 * trace_to) >> 16);
    int32_t major_end = piv_major + ((dir_major_p16 * trace_to) >> 16);

    int32_t cen_minor_p16 = minor_start << 16;
    int32_t minor_step_p16 = ((minor_end - minor_start) << 16) / (major_end - major_start);
    int32_t half_width_p16 = width << 15;
    int32_t start_p16 = start << 16;
    int32_t end_p16 = end << 16;
    int32_t cen_along_p16 = (dir_x_p16 + dir_y_p16) >> 1;
    int32_t cen_across_p16 = (dir_x_p16 - dir_y_p16) >> 1;

    for (int32_t major = major_start; major <= major_end; major++) {
        int32_t minor_low = (cen_minor_p16 >> 16) - pad;
        int32_t minor_high = (cen_minor_p16 >> 16) + pad;
        int32_t rel_minor = minor_low - piv_minor;
        int32_t rel_major = major - piv_major;
        int32_t along_p16 = rel_minor * dir_minor_p16 + rel_major * dir_major_p16 + cen_along_p16;
        int32_t across_p16 = rel_minor * per_minor_p16 + rel_major * per_major_p16 + cen_across_p16;
        int32_t span_start = 0;
        int32_t span_end = -1;

        for (int32_t minor = minor_low; minor <= minor_high; minor++) {
            if (along_p16 >= start_p16 && along_p16 < end_p16 && across_p16 >= -half_width_p16 &&
                across_p16 < half_width_p16) {
                if (span_end < span_start) {
                    span_start = minor;
                }

                span_end = minor;
            }

            along_p16 += dir_minor_p16;
            across_p16 += per_minor_p16;
        }

        cen_minor_p16 += minor_step_p16;

        if (span_end < span_start) {
            continue;
        }

        if (scan_x_dir) {
            graphics_fill_rect(ctx, GRect(major, span_start, 1, span_end - span_start + 1), 0,
                               GCornerNone);
        } else {
            graphics_fill_rect(ctx, GRect(span_start, major, span_end - span_start + 1, 1), 0,
                               GCornerNone);
        }
    }
}
