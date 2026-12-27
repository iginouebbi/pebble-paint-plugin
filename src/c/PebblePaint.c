#include <pebble.h>

static Window *s_window;
static Layer *s_canvas_layer;
static TextLayer *s_hint_layer;
static GRect s_draw_bounds;
static GBitmap *s_drawing_bitmap;
static uint8_t *s_bitmap_data;
static uint16_t s_bitmap_row_size;
static bool s_break_before_next = true;
static bool s_has_previous_point;
static GPoint s_previous_point;
static GColor s_previous_color = GColorWhite;
static uint8_t s_previous_width = 3;
static GColor s_drawing_color = GColorWhite;
static uint8_t s_drawing_width = 3;
static GColor s_canvas_background = GColorBlack;

static GPoint prv_map_point(uint8_t x, uint8_t y) {
  int16_t width = s_draw_bounds.size.w - 1;
  int16_t height = s_draw_bounds.size.h - 1;
  return GPoint(
  (int16_t)(x * width / 254),
  (int16_t)(y * height / 254));
}

static void prv_set_pixel(int16_t x, int16_t y, GColor color) {
  if (!s_bitmap_data || x < 0 || y < 0 || x >= s_draw_bounds.size.w || y >= s_draw_bounds.size.h) {
    return;
  }
  s_bitmap_data[(size_t)y * s_bitmap_row_size + x] = color.argb;
}

static void prv_clear_bitmap(void) {
  if (!s_bitmap_data) {
    return;
  }
  for (int16_t y = 0; y < s_draw_bounds.size.h; y++) {
    for (int16_t x = 0; x < s_draw_bounds.size.w; x++) {
      prv_set_pixel(x, y, s_canvas_background);
    }
  }
  s_has_previous_point = false;
  s_break_before_next = true;
}

static void prv_draw_brush(GPoint center, uint8_t width, GColor color) {
  int16_t radius = width / 2;
  int16_t radius_squared = radius * radius;
  for (int16_t y = -radius; y <= radius; y++) {
    for (int16_t x = -radius; x <= radius; x++) {
      if (x * x + y * y <= radius_squared) {
        prv_set_pixel(center.x + x, center.y + y, color);
      }
    }
  }
}

static void prv_draw_line(GPoint start, GPoint end, uint8_t width, GColor color) {
  int16_t delta_x = abs(end.x - start.x);
  int16_t step_x = start.x < end.x ? 1 : -1;
  int16_t delta_y = -abs(end.y - start.y);
  int16_t step_y = start.y < end.y ? 1 : -1;
  int16_t error = delta_x + delta_y;
  int16_t x = start.x;
  int16_t y = start.y;

  while (true) {
    prv_draw_brush(GPoint(x, y), width, color);
    if (x == end.x && y == end.y) {
      break;
    }
    int16_t doubled_error = 2 * error;
    if (doubled_error >= delta_y) {
      error += delta_y;
      x += step_x;
    }
    if (doubled_error <= delta_x) {
      error += delta_x;
      y += step_y;
    }
  }
}

static void prv_draw_canvas(Layer *layer, GContext *ctx) {
  if (s_drawing_bitmap) {
    graphics_draw_bitmap_in_rect(ctx, s_drawing_bitmap, layer_get_bounds(layer));
  }
}

static int8_t prv_hex_value(char value) {
  if (value >= '0' && value <= '9') {
    return value - '0';
  }
  if (value >= 'a' && value <= 'f') {
    return value - 'a' + 10;
  }
  if (value >= 'A' && value <= 'F') {
    return value - 'A' + 10;
  }
  return -1;
}

static bool prv_parse_byte(const char *text, uint8_t *value) {
  int8_t high = prv_hex_value(text[0]);
  int8_t low = prv_hex_value(text[1]);
  if (high < 0 || low < 0) {
    return false;
  }
  *value = (uint8_t)((high << 4) | low);
  return true;
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *offset = dict_find(iter, MESSAGE_KEY_pointOffset);
  Tuple *chunk = dict_find(iter, MESSAGE_KEY_drawingChunk);
  Tuple *color = dict_find(iter, MESSAGE_KEY_drawingColor);
  Tuple *width = dict_find(iter, MESSAGE_KEY_drawingWidth);
  Tuple *background = dict_find(iter, MESSAGE_KEY_canvasBackground);
  if (!offset || !chunk || chunk->type != TUPLE_CSTRING) {
    return;
  }

  if (color && color->type == TUPLE_INT) {
    s_drawing_color = GColorFromHEX(color->value->int32);
  }
  if (width && width->type == TUPLE_INT) {
    int32_t width_value = width->value->int32;
    if (width_value < 1) {
      width_value = 1;
    } else if (width_value > 8) {
      width_value = 8;
    }
    s_drawing_width = (uint8_t)width_value;
  }
  if (background && background->type == TUPLE_INT) {
    s_canvas_background = GColorFromHEX(background->value->int32);
  }
  if (offset->value->int32 == 0) {
    prv_clear_bitmap();
  }

  const char *encoded = chunk->value->cstring;
  size_t length = strlen(encoded);
  for (size_t index = 0; index + 3 < length; index += 4) {
    uint8_t x;
    uint8_t y;
    if (!prv_parse_byte(encoded + index, &x) || !prv_parse_byte(encoded + index + 2, &y)) {
      continue;
    }
    if (x == 255 && y == 255) {
      s_has_previous_point = false;
      s_break_before_next = true;
      continue;
    }

    GPoint point = prv_map_point(x, y);
    if (s_break_before_next || !s_has_previous_point) {
      prv_draw_brush(point, s_drawing_width, s_drawing_color);
    } else {
      prv_draw_line(s_previous_point, point, s_previous_width, s_previous_color);
    }
    s_previous_point = point;
    s_previous_color = s_drawing_color;
    s_previous_width = s_drawing_width;
    s_has_previous_point = true;
    s_break_before_next = false;
  }
  if (s_hint_layer) {
    layer_set_hidden(text_layer_get_layer(s_hint_layer), true);
  }
  layer_mark_dirty(s_canvas_layer);
}

static void prv_select_click(ClickRecognizerRef recognizer, void *context) {
  prv_clear_bitmap();
  layer_mark_dirty(s_canvas_layer);
}

static void prv_click_config(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, prv_select_click);
}

static void prv_window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(root);
  s_draw_bounds = bounds;
  s_drawing_bitmap = gbitmap_create_blank(bounds.size, GBitmapFormat8Bit);
  if (s_drawing_bitmap) {
    s_bitmap_data = gbitmap_get_data(s_drawing_bitmap);
    s_bitmap_row_size = gbitmap_get_bytes_per_row(s_drawing_bitmap);
    prv_clear_bitmap();
  }
  s_canvas_layer = layer_create(bounds);
  layer_set_update_proc(s_canvas_layer, prv_draw_canvas);
  layer_add_child(root, s_canvas_layer);

  GRect hint_bounds = bounds;
#if defined(PBL_ROUND)
  hint_bounds = grect_inset(bounds, GEdgeInsets(28));
#else
  hint_bounds = grect_inset(bounds, GEdgeInsets(10));
#endif
  hint_bounds.origin.y = bounds.size.h / 2 - 42;
  hint_bounds.size.h = 84;
  s_hint_layer = text_layer_create(hint_bounds);
  text_layer_set_background_color(s_hint_layer, GColorClear);
  text_layer_set_text_color(s_hint_layer, GColorWhite);
  text_layer_set_font(s_hint_layer, fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD));
  text_layer_set_text_alignment(s_hint_layer, GTextAlignmentCenter);
  text_layer_set_text(s_hint_layer, "Open the app settings on your phone to draw");
  layer_add_child(root, text_layer_get_layer(s_hint_layer));
}

static void prv_window_unload(Window *window) {
  text_layer_destroy(s_hint_layer);
  layer_destroy(s_canvas_layer);
  if (s_drawing_bitmap) {
    gbitmap_destroy(s_drawing_bitmap);
    s_drawing_bitmap = NULL;
    s_bitmap_data = NULL;
  }
}

int main(void) {
  s_window = window_create();
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_set_click_config_provider(s_window, prv_click_config);
  app_message_register_inbox_received(prv_inbox_received);
  app_message_open(128, 64);
  window_stack_push(s_window, true);
  app_event_loop();
  window_destroy(s_window);
}
