#include <pebble.h>

static Window* s_window = nullptr;
static BitmapLayer* s_face_layer = nullptr;
static GBitmap* s_face_bitmap = nullptr;

static void init(void);
static void window_load(Window* window);
static void window_unload(Window* window);
static void deinit(void);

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
};

static void window_load(Window* window) {
    Layer* root = window_get_root_layer(window);
    GRect bounds = layer_get_bounds(root);

    s_face_layer = bitmap_layer_create(bounds);
    s_face_bitmap = gbitmap_create_with_resource(RESOURCE_ID_FACE);
    bitmap_layer_set_bitmap(s_face_layer, s_face_bitmap);
    layer_add_child(root, bitmap_layer_get_layer(s_face_layer));
};

static void window_unload(Window* window) {
    bitmap_layer_destroy(s_face_layer);
    gbitmap_destroy(s_face_bitmap);
};

static void deinit(void) { window_destroy(s_window); };
