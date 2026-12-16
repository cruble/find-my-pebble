// Find My Watch: a lost baby penguin cries (loudly) until you find it.
// Rings through the speaker and vibrates until a button is pressed, the phone
// sends "stop", or 5 minutes pass.
#include <pebble.h>

#define ALARM_PERIOD_MS 2000
#define ALARM_VOLUME 100
// Give up after this long so a lost watch does not drain its battery.
#define AUTO_STOP_MS (5 * 60 * 1000)

#define ANIM_TICK_MS 150
#define FOUND_ANIM_TICKS 24  // hop and float hearts for ~3.6 s, then rest

// The sprite is a 32x32 pixel-art grid scaled up by an integer factor,
// so all extra drawing below is done in whole "cells" to stay pixel-crisp.
#define GRID 32

// Shrill alternating two-tone siren. Square waves around 1.5-2 kHz carry
// best from a small speaker. About 1.6 s long; the timer repeats it.
static const SpeakerNote s_siren[] = {
  { .midi_note = 96, .waveform = SpeakerWaveformSquare, .duration_ms = 180 }, // C7
  { .midi_note = 91, .waveform = SpeakerWaveformSquare, .duration_ms = 180 }, // G6
  { .midi_note = 96, .waveform = SpeakerWaveformSquare, .duration_ms = 180 },
  { .midi_note = 91, .waveform = SpeakerWaveformSquare, .duration_ms = 180 },
  { .midi_note = 96, .waveform = SpeakerWaveformSquare, .duration_ms = 180 },
  { .midi_note = 91, .waveform = SpeakerWaveformSquare, .duration_ms = 180 },
  { .midi_note = 96, .waveform = SpeakerWaveformSquare, .duration_ms = 180 },
  { .midi_note = 91, .waveform = SpeakerWaveformSquare, .duration_ms = 180 },
  { .midi_note = 0,  .waveform = SpeakerWaveformSquare, .duration_ms = 160 }, // rest
};

static const uint32_t s_vibe_segments[] = { 400, 150, 400, 150, 400 };

// 5x4 pixel heart.
static const char *s_heart[] = { ".X.X.", "XXXXX", ".XXX.", "..X.." };

typedef enum { StateLost, StateFound, StateGaveUp } State;

static Window *s_window;
static Layer *s_canvas;
static TextLayer *s_title_layer;
static TextLayer *s_hint_layer;
static GBitmap *s_sad_bitmap;
static GBitmap *s_happy_bitmap;
static AppTimer *s_alarm_timer;
static AppTimer *s_anim_timer;
static State s_state;
static uint32_t s_elapsed_ms;
static uint32_t s_tick;
static int s_sprite_top;  // y of the penguin, set so the layout is centered

static void stop_alarm(State new_state);

// ---------- Sound and vibration ----------

static void play_alarm_once(void) {
  if (!speaker_play_notes(s_siren, ARRAY_LENGTH(s_siren), ALARM_VOLUME)) {
    // Speaker busy: cut whatever is playing and try again.
    speaker_stop();
    speaker_play_notes(s_siren, ARRAY_LENGTH(s_siren), ALARM_VOLUME);
  }
  VibePattern pat = { .durations = s_vibe_segments,
                      .num_segments = ARRAY_LENGTH(s_vibe_segments) };
  vibes_enqueue_custom_pattern(pat);
}

static void alarm_timer_callback(void *data) {
  s_alarm_timer = NULL;
  if (s_state != StateLost) {
    return;
  }
  if (s_elapsed_ms >= AUTO_STOP_MS) {
    stop_alarm(StateGaveUp);
    return;
  }
  s_elapsed_ms += ALARM_PERIOD_MS;
  play_alarm_once();
  s_alarm_timer = app_timer_register(ALARM_PERIOD_MS, alarm_timer_callback, NULL);
}

// ---------- Animation ----------

static void anim_timer_callback(void *data) {
  s_anim_timer = NULL;
  s_tick++;
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
  bool keep_going = s_state == StateLost ||
                    (s_state == StateFound && s_tick < FOUND_ANIM_TICKS);
  if (keep_going) {
    s_anim_timer = app_timer_register(ANIM_TICK_MS, anim_timer_callback, NULL);
  }
}

static void restart_animation(void) {
  s_tick = 0;
  if (s_anim_timer) {
    app_timer_cancel(s_anim_timer);
  }
  s_anim_timer = app_timer_register(ANIM_TICK_MS, anim_timer_callback, NULL);
}

static void fill_cells(GContext *ctx, GPoint origin, int cell, int gx, int gy, int w, int h) {
  graphics_fill_rect(ctx, GRect(origin.x + gx * cell, origin.y + gy * cell,
                                w * cell, h * cell), 0, GCornerNone);
}

static void draw_heart(GContext *ctx, GPoint origin, int cell, int gx, int gy) {
  // Hearts use half-size cells so they read as small and light.
  int hc = cell / 2 > 1 ? cell / 2 : 2;
  for (int row = 0; row < 4; row++) {
    for (int col = 0; col < 5; col++) {
      if (s_heart[row][col] == 'X') {
        graphics_fill_rect(ctx, GRect(origin.x + gx * cell + col * hc,
                                      origin.y + gy * cell + row * hc, hc, hc),
                           0, GCornerNone);
      }
    }
  }
}

static void canvas_update_proc(Layer *layer, GContext *ctx) {
  GBitmap *bmp = (s_state == StateFound) ? s_happy_bitmap : s_sad_bitmap;
  GRect bb = gbitmap_get_bounds(bmp);
  int cell = bb.size.w / GRID;
  GRect lb = layer_get_bounds(layer);

  GPoint origin = GPoint((lb.size.w - bb.size.w) / 2, s_sprite_top);
  if (s_state == StateLost) {
    // Shiver: shift one cell left/right every few ticks.
    origin.x += ((s_tick / 3) % 2) ? cell : 0;
  } else if (s_state == StateFound && s_tick < FOUND_ANIM_TICKS) {
    // Happy hops.
    origin.y -= ((s_tick / 2) % 2) ? cell * 2 : 0;
  }

  graphics_context_set_compositing_mode(ctx, GCompOpSet);
  graphics_draw_bitmap_in_rect(ctx, bmp, GRect(origin.x, origin.y, bb.size.w, bb.size.h));

  if (s_state == StateLost) {
    // Two tears roll down from under the eyes, out of step.
    int t1 = s_tick % 6;
    int t2 = (s_tick + 3) % 6;
#ifdef PBL_COLOR
    // Color: tears fall from the outer eye corners with a light-blue streak.
    const int lx = 10, rx = 21, head = 1;
    graphics_context_set_fill_color(ctx, GColorPictonBlue);
    fill_cells(ctx, origin, cell, lx, 14, 1, t1);
    fill_cells(ctx, origin, cell, rx, 14, 1, t2);
    graphics_context_set_fill_color(ctx, GColorBlue);
#else
    // Black and white: fall a step further in, over the white face, so the
    // black tear stays visible. No streak and no wide head.
    const int lx = 11, rx = 20, head = 0;
    t1 = t1 > 3 ? 3 : t1;
    t2 = t2 > 3 ? 3 : t2;
    graphics_context_set_fill_color(ctx, GColorBlack);
#endif
    fill_cells(ctx, origin, cell, lx, 14 + t1, 1, 2);
    fill_cells(ctx, origin, cell, rx, 14 + t2, 1, 2);
    if (head) {
      // A wider bottom cell makes the drop read as a teardrop.
      fill_cells(ctx, origin, cell, lx - 1, 15 + t1, 1, 1);
      fill_cells(ctx, origin, cell, rx + 1, 15 + t2, 1, 1);
    }
  } else if (s_state == StateFound && s_tick < FOUND_ANIM_TICKS) {
    // Hearts float up from both sides of the head.
    graphics_context_set_fill_color(ctx, PBL_IF_COLOR_ELSE(GColorFolly, GColorBlack));
    int rise = s_tick / 2;
    draw_heart(ctx, origin, cell, 0, 8 - rise);
    draw_heart(ctx, origin, cell, 28, 10 - rise);
    if (s_tick > 6) {
      draw_heart(ctx, origin, cell, 26, 14 - (s_tick - 6) / 2);
    }
  }
}

// ---------- Text and state ----------

static void update_text(void) {
  if (!s_title_layer || !s_hint_layer) {
    return;
  }
  switch (s_state) {
    case StateLost:
      text_layer_set_text(s_title_layer, "I'm here!");
      text_layer_set_text(s_hint_layer, speaker_is_muted()
          ? "Sound is muted!" : "Press any button");
      break;
    case StateFound:
      text_layer_set_text(s_title_layer, "You found me!");
      text_layer_set_text(s_hint_layer, "Back to exit");
      break;
    case StateGaveUp:
      text_layer_set_text(s_title_layer, "Still lost...");
      text_layer_set_text(s_hint_layer, "Select to ring again");
      break;
  }
  if (s_canvas) {
    layer_mark_dirty(s_canvas);
  }
}

static void start_alarm(void) {
  s_state = StateLost;
  s_elapsed_ms = 0;
  light_enable(true);
  update_text();
  if (s_alarm_timer) {
    app_timer_cancel(s_alarm_timer);
  }
  s_alarm_timer = app_timer_register(10, alarm_timer_callback, NULL);
  restart_animation();
}

static void stop_alarm(State new_state) {
  s_state = new_state;
  if (s_alarm_timer) {
    app_timer_cancel(s_alarm_timer);
    s_alarm_timer = NULL;
  }
  speaker_stop();
  vibes_cancel();
  light_enable(false);
  update_text();
  if (new_state == StateFound) {
    restart_animation();
  }
}

// ---------- Buttons ----------

static void stop_click_handler(ClickRecognizerRef recognizer, void *context) {
  if (s_state == StateLost) {
    stop_alarm(StateFound);
  }
}

static void select_click_handler(ClickRecognizerRef recognizer, void *context) {
  if (s_state == StateLost) {
    stop_alarm(StateFound);
  } else {
    start_alarm();
  }
}

static void back_click_handler(ClickRecognizerRef recognizer, void *context) {
  if (s_state == StateLost) {
    stop_alarm(StateFound);
  } else {
    window_stack_pop_all(true);
  }
}

static void click_config_provider(void *context) {
  window_single_click_subscribe(BUTTON_ID_SELECT, select_click_handler);
  window_single_click_subscribe(BUTTON_ID_UP, stop_click_handler);
  window_single_click_subscribe(BUTTON_ID_DOWN, stop_click_handler);
  window_single_click_subscribe(BUTTON_ID_BACK, back_click_handler);
}

// ---------- Phone commands (see src/pkjs/index.js) ----------

#define COMMAND_STOP 0
#define COMMAND_RING 1

static void inbox_received_handler(DictionaryIterator *iter, void *context) {
  Tuple *t = dict_find(iter, MESSAGE_KEY_Command);
  if (!t) {
    return;
  }
  if (t->value->int32 == COMMAND_STOP) {
    if (s_state == StateLost) {
      stop_alarm(StateFound);
    }
  } else if (t->value->int32 == COMMAND_RING) {
    start_alarm();
  }
}

// ---------- Window ----------

static TextLayer *make_text(GRect frame, const char *font_key) {
  TextLayer *t = text_layer_create(frame);
  text_layer_set_font(t, fonts_get_system_font(font_key));
  text_layer_set_text_alignment(t, GTextAlignmentCenter);
  text_layer_set_background_color(t, GColorClear);
  text_layer_set_text_color(t, PBL_IF_COLOR_ELSE(GColorOxfordBlue, GColorBlack));
  return t;
}

static void window_load(Window *window) {
  Layer *root = window_get_root_layer(window);
  GRect b = layer_get_bounds(root);
  window_set_background_color(window, PBL_IF_COLOR_ELSE(GColorCeleste, GColorWhite));

  s_sad_bitmap = gbitmap_create_with_resource(RESOURCE_ID_PENGUIN_SAD);
  s_happy_bitmap = gbitmap_create_with_resource(RESOURCE_ID_PENGUIN_HAPPY);
  GRect sb = gbitmap_get_bounds(s_sad_bitmap);
  int cell = sb.size.w / GRID;
  // Center penguin + gap + title + hint vertically, leaving room above the
  // head for the happy hop.
  int gap = cell * 2;
  int title_h = PBL_IF_COLOR_ELSE(30, 24);
  int hint_h = 22;
  int block_h = sb.size.h + gap + title_h + hint_h;
  s_sprite_top = (b.size.h - block_h) / 2;
  if (s_sprite_top < cell * 2) {
    s_sprite_top = cell * 2;
  }
  int text_top = s_sprite_top + sb.size.h + gap;

  s_canvas = layer_create(GRect(0, 0, b.size.w, text_top));
  layer_set_update_proc(s_canvas, canvas_update_proc);
  layer_add_child(root, s_canvas);

  // System fonts have built-in padding above the letters; pull up a little.
  s_title_layer = make_text(GRect(0, text_top - 6, b.size.w, 34),
                            PBL_IF_COLOR_ELSE(FONT_KEY_GOTHIC_28_BOLD, FONT_KEY_GOTHIC_24_BOLD));
  layer_add_child(root, text_layer_get_layer(s_title_layer));

  s_hint_layer = make_text(GRect(0, text_top - 6 + title_h, b.size.w, 24),
                           FONT_KEY_GOTHIC_18);
  layer_add_child(root, text_layer_get_layer(s_hint_layer));

  update_text();
}

static void window_unload(Window *window) {
  text_layer_destroy(s_title_layer);
  text_layer_destroy(s_hint_layer);
  layer_destroy(s_canvas);
  gbitmap_destroy(s_sad_bitmap);
  gbitmap_destroy(s_happy_bitmap);
  s_title_layer = NULL;
  s_hint_layer = NULL;
  s_canvas = NULL;
}

static void init(void) {
  app_message_register_inbox_received(inbox_received_handler);
  app_message_open(64, 64);

  s_window = window_create();
  window_set_click_config_provider(s_window, click_config_provider);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = window_load,
    .unload = window_unload,
  });
  window_stack_push(s_window, true);
  start_alarm();  // Start crying as soon as the app opens.
}

static void deinit(void) {
  if (s_anim_timer) {
    app_timer_cancel(s_anim_timer);
    s_anim_timer = NULL;
  }
  stop_alarm(StateGaveUp);  // silences everything without restarting animation
  window_destroy(s_window);
}

int main(void) {
  init();
  app_event_loop();
  deinit();
}
