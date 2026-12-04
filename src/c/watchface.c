#include <pebble.h>

static Window *s_window;
static Layer *s_outline_layer;
static TextLayer *s_month_layer;
static TextLayer *s_date_layer;
// User settings, delivered from the phone via Clay/AppMessage and persisted
// as a single blob. Times are minutes after local midnight.
#define MAX_SCHEDULE 8

typedef struct {
  uint8_t bg_argb;
  uint8_t center_bg_argb;
  uint8_t center_fg_argb;
  uint8_t hour_active_argb;
  uint8_t hour_inactive_argb;
  uint8_t hour_tick_argb;
  uint8_t min_active_argb;
  uint8_t min_inactive_argb;
  uint8_t min_tick_argb;
  bool hour24;
  bool show_badge;
  float lat_deg;
  float lon_deg;
  bool show_sun_arc;
  uint8_t sched_count;
  uint8_t sched_icon[MAX_SCHEDULE];   // glyph id per schedule item
  int16_t sched_min[MAX_SCHEDULE];    // minutes after midnight per item
  // Appended fields only (keeps old persisted blobs readable without a
  // persist-key bump — missing tail bytes simply keep their defaults)
  bool hour_smooth;  // fill creeps with the minutes vs. snaps to the hour
  uint8_t pin_bg_argb;   // schedule pin bubble fill
  uint8_t pin_fg_argb;   // schedule pin glyph color
  bool hour_ticks;
  bool min_ticks;
  bool hour_retro;  // legacy; retro is now an indicator style (IND_RETRO)
  bool min_retro;   // kept only to preserve the persisted blob layout
  uint8_t min_width;   // minute track width in px (5..40)
  uint8_t hour_width;  // hour track width in px (5..40)
  bool show_temp;      // top line shows weather instead of month/year
  bool show_rain;      // rain-probability ridge for the next 12 hours
  uint16_t step_target;  // daily step goal; scales the step bars
  bool show_steps;     // step bars for the prior 12 hours
  uint8_t rain_argb;   // rain ridge color
  uint8_t step_argb;   // step bar color
  bool noon_top;       // 24h dial orientation: noon at top, else midnight
  // Complications for the text lines: 0 weather, 1 day/date, 2 month/year,
  // 3 steps today, 4 hidden
  uint8_t top_comp;
  uint8_t bottom_comp;
  bool top_marker;        // inverted triangle at the top of the minute track
  uint8_t min_indicator;  // 0 bar, 1 block, 2 hand, 3 diamond, 4 circle
  uint8_t hour_indicator;
  bool min_badge;        // numeral inside circle indicators
  // Stored inverted so the padding-byte default (0) means "shown"
  bool sched_off;        // hide the schedule pins entirely
  uint8_t top_marker_argb;  // orientation triangle color
  // Track rendering: 0 solid, 1 center-line, 2 inner-line, 3 outer-line
  uint8_t hour_track_type;
  uint8_t min_track_type;
  // Tick anchors, encoded so 0 is each track's classic default:
  // hour: 0 inner, 1 outer, 2 center; minute: 0 outer, 1 inner, 2 center
  uint8_t hour_tick_pos;
  uint8_t min_tick_pos;
  uint8_t gap;  // px between minute-hour, hour-sun arc, sun arc-disc (0..5)
  uint8_t hour_text_argb;  // the big hour digit's color
  uint8_t hour_tick_width;  // tick stroke width in px (1..5)
  uint8_t min_tick_width;
  uint8_t sun_arc_width;  // day/night ring thickness in px (3..10)
  // Line width for the non-solid track types (1..10); the progress fill
  // always uses the full band width
  uint8_t hour_track_line_w;
  uint8_t min_track_line_w;
  bool invert_pins;  // schedule pins sit on the hour track, tip inward
  // Rounded corners for the progress-bar fill ends (0..15 px)
  uint8_t hour_corner_r;
  uint8_t min_corner_r;
  // Comet trail behind hand/diamond/circle/triangle indicators
  uint16_t hour_trail_len;  // arc length in px (0..400, 0 = off)
  uint16_t min_trail_len;
  uint8_t hour_trail_w;    // width in px (1..30)
  uint8_t min_trail_w;
  bool hour_trail_taper;   // taper from full width to 0 at the tail
  bool min_trail_taper;
  // Tick classes, stored inverted so the padding-byte default (0) means
  // "shown" for blobs persisted before these settings existed
  bool hour_major_off;   // even-hour ticks
  bool hour_minor_off;   // odd-hour ticks
  bool min_major_off;    // quarter ticks (12/3/6/9)
  bool min_minor_off;    // 5-minute ticks
  bool min_minute_off;   // every-minute ticks
  // Stored inverted so the padding-byte default (0) keeps the current
  // above-the-ticks layering
  bool hour_ind_below;   // hand/diamond/circle/triangle under the ticks
  bool min_ind_below;
  bool twelve_hour;  // hour band spans 12h instead of 24h
  // Badge anchoring: 0 locked to the unit tick, 1 centered on the live
  // edge, 2 tucked inside the fill edge, 3 just outside it
  uint8_t hour_badge_pos;
  uint8_t min_badge_pos;
  uint8_t hour_badge_argb;       // badge disc + numeral colors
  uint8_t hour_badge_text_argb;
  uint8_t min_badge_argb;
  uint8_t min_badge_text_argb;
  // Encoded so the padding-byte default (0) and old persisted bools keep
  // their meaning: 0 full, 1 hidden (text lines tuck toward center),
  // 2 hour only, 3 minutes only, 4 seconds only
  uint8_t time_style;
  // Center clock font, stored as size index + 1 (1 x-small .. 5 x-large);
  // 0 = blob predates the field, treated as normal
  uint8_t time_font_sz;
  // Where each data line lives: 0 above/below the time (classic), 1 in an
  // arched panel at the top-left/bottom-right edge (52.5/22.5 min marks),
  // 2 at the left/right edge (45/15 min marks)
  uint8_t top_data_pos;
  uint8_t bottom_data_pos;
  // Stored inverted so the padding-byte default (0) means "smart move on":
  // edge panels slide off the minute fill's leading edge instead of letting
  // it pass beneath them
  bool top_data_smart_off;
  bool bottom_data_smart_off;
  // Swap the two tracks radially: hour band to the rim, minute band inside
  bool track_swap;
  // Sun arc slot in the ring stack: 0 inside both tracks (default), 1
  // between them, 2 outside both at the rim
  uint8_t sun_arc_pos;
  // Left and right edge data panels: same model as top/bottom but always
  // edge-only (no centered line). pos 0 = off, 1/2 = the two edges.
  uint8_t left_comp;
  uint8_t right_comp;
  uint8_t left_data_pos;
  uint8_t right_data_pos;
  bool left_data_smart_off;
  bool right_data_smart_off;
  // Shared edge-panel colors used by all four data panels: one set over the
  // empty track, one over the progress fill (bg / outline / text each)
  uint8_t data_bg_argb;
  uint8_t data_border_argb;
  uint8_t data_text_argb;
  uint8_t data_act_bg_argb;
  uint8_t data_act_border_argb;
  uint8_t data_act_text_argb;
} Settings;

// Bumped when the struct layout changes so stale persisted blobs are ignored.
// Note appended fields can land in former padding bytes (same sizeof), where
// a stale blob's padding silently overwrites their defaults — when in doubt,
// bump.
#define SETTINGS_PERSIST_KEY 8
static Settings s_settings;

static void prv_default_settings(void) {
  s_settings = (Settings) {
    .bg_argb = GColorBlackARGB8,
    .center_bg_argb = GColorBlackARGB8,
    .center_fg_argb = GColorWhiteARGB8,
    .hour_active_argb = GColorOrangeARGB8,
    .hour_inactive_argb = GColorBulgarianRoseARGB8,
    .hour_tick_argb = GColorWindsorTanARGB8,
    .min_active_argb = GColorWhiteARGB8,
    .min_inactive_argb = GColorDarkGrayARGB8,
    .min_tick_argb = GColorLightGrayARGB8,
    .hour24 = false,
    .show_badge = true,
    .lat_deg = 28.5384f,  // Orlando, FL
    .lon_deg = -81.3789f,
    .show_sun_arc = true,
    .sched_count = 4,
    .sched_icon = {0, 1, 2, 3},  // alarm, fork, fork+knife, moon
    .sched_min = {7 * 60, 12 * 60, 18 * 60, 22 * 60},
    .hour_smooth = true,
    .pin_bg_argb = GColorDarkGrayARGB8,
    .pin_fg_argb = GColorWhiteARGB8,
    .hour_ticks = true,
    .min_ticks = true,
    .hour_retro = false,
    .min_retro = false,
    .min_width = 14,
    .hour_width = 21,
    .show_temp = true,
    .show_rain = true,
    .step_target = 10000,
    .show_steps = true,
    .rain_argb = GColorPictonBlueARGB8,
    .step_argb = GColorRedARGB8,
    .noon_top = true,
    .top_comp = 0,     // weather
    .bottom_comp = 1,  // day/date
    .top_marker = false,
    .min_indicator = 0,
    .hour_indicator = 0,
    .min_badge = false,
    .sched_off = false,
    .top_marker_argb = GColorLightGrayARGB8,
    .hour_track_type = 0,
    .min_track_type = 0,
    .hour_tick_pos = 0,
    .min_tick_pos = 0,
    .gap = 2,
    .hour_text_argb = GColorOrangeARGB8,
    .hour_tick_width = 3,
    .min_tick_width = 3,
    .sun_arc_width = 6,
    .hour_track_line_w = 3,
    .min_track_line_w = 3,
    .invert_pins = false,
    .hour_corner_r = 0,
    .min_corner_r = 0,
    .hour_trail_len = 0,
    .min_trail_len = 0,
    .hour_trail_w = 8,
    .min_trail_w = 8,
    .hour_trail_taper = true,
    .min_trail_taper = true,
    .hour_major_off = false,
    .hour_minor_off = false,
    .min_major_off = false,
    .min_minor_off = false,
    .min_minute_off = false,
    .hour_ind_below = false,
    .min_ind_below = false,
    .twelve_hour = false,
    .hour_badge_pos = 0,
    .min_badge_pos = 0,
    .hour_badge_argb = GColorWhiteARGB8,
    .hour_badge_text_argb = GColorBlackARGB8,
    .min_badge_argb = GColorOrangeARGB8,
    .min_badge_text_argb = GColorBlackARGB8,
    .track_swap = false,
    .sun_arc_pos = 0,
    .left_comp = 4,   // hidden by default
    .right_comp = 4,
    .left_data_pos = 0,
    .right_data_pos = 0,
    .data_bg_argb = GColorBlackARGB8,
    .data_border_argb = GColorWhiteARGB8,
    .data_text_argb = GColorWhiteARGB8,
    .data_act_bg_argb = GColorBlackARGB8,
    .data_act_border_argb = GColorWhiteARGB8,
    .data_act_text_argb = GColorWhiteARGB8,
  };
}

// Line-track geometry: a ring of the configured line width at the solid
// track's center, inner, or outer edge; solid uses the full band width
static int16_t prv_line_outer(int16_t r_out, int16_t w, uint8_t type,
                              int16_t lw) {
  if (type == 1) {
    return r_out - w / 2 + lw / 2;  // center-line
  }
  if (type == 2) {
    return r_out - w + lw;          // inner-line
  }
  return r_out;                     // solid and outer-line
}

static int16_t prv_line_thick(int16_t w, uint8_t type, int16_t lw) {
  return type == 0 ? w : lw;
}

enum { IND_BAR = 0, IND_BAR_INV, IND_RETRO, IND_RETRO_INV, IND_BLOCK,
       IND_HAND, IND_DIAMOND, IND_CIRCLE, IND_TRIANGLE };

// The 24-hour dial's screen anchor: day positions are measured from
// midnight, which sits at the bottom when noon is on top, else at the top
#define DAY_ANCHOR (s_settings.noon_top ? TRIG_MAX_ANGLE / 2 : 0)
// The hour dial spans a full day, or half a day in 12-hour mode (where 12
// sits at the top regardless of the noon-at-top setting)
#define DAY_SPAN_MIN (s_settings.twelve_hour ? 720 : 1440)
#define DAY_DIAL_ANCHOR (s_settings.twelve_hour ? 0 : DAY_ANCHOR)

// Dial angle for a time given in minutes after midnight
static int32_t prv_day_pos(int32_t minutes) {
  int32_t span = DAY_SPAN_MIN;
  return DAY_DIAL_ANCHOR +
         TRIG_MAX_ANGLE * (((minutes % span) + span) % span) / span;
}

// Fill an arc given in minutes-after-midnight on the hour dial. In 12-hour
// mode the dial shows "now" through 11 hours ahead, split into up to two
// pieces where it wraps the dial; the hour behind "now" stays unpainted so
// the gap signals the ring isn't a continuous 24 hours.
static void prv_fill_day_arc(GContext *ctx, GRect rect, int16_t thick,
                             int32_t start_min, int32_t len_min,
                             int32_t now_min) {
  if (!s_settings.twelve_hour) {
    int32_t a = DAY_ANCHOR + TRIG_MAX_ANGLE * start_min / 1440;
    graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, thick, a,
                         a + TRIG_MAX_ANGLE * len_min / 1440);
    return;
  }
  int32_t w0 = now_min - 60;
  int32_t rel = ((start_min - w0) % 1440 + 1440) % 1440;
  for (int k = 0; k < 2; k++) {
    int32_t s0 = rel - k * 1440;
    int32_t s1 = s0 + len_min;
    if (s0 < 60) {
      s0 = 60;
    }
    if (s1 > 720) {
      s1 = 720;
    }
    if (s1 <= s0) {
      continue;
    }
    int32_t a = prv_day_pos(w0 + s0);
    graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, thick, a,
                         a + TRIG_MAX_ANGLE * (s1 - s0) / 720);
  }
}

// Weather delivered by the phone-side JS (Open-Meteo); not persisted —
// refetched on every watchface launch
#define TEMP_UNSET -1000
static int16_t s_temp_cur = TEMP_UNSET;
static int16_t s_temp_high;
static int16_t s_temp_low;
static uint8_t s_temp_cond;  // 0 sunny, 1 cloudy, 2 rainy
static uint8_t s_rain[24];   // rain probability %, indexed by hour of day
static bool s_rain_valid;

// Steps per 10-minute slot of the day (144 slots), from Pebble Health
// minute history; only the trailing 12 hours are drawn
static uint16_t s_steps_day[144];

static void prv_refresh_steps(void) {
  memset(s_steps_day, 0, sizeof(s_steps_day));
  time_t end = time(NULL);
  HealthMinuteData buf[60];
  for (int h = 0; h < 12; h++) {
    time_t t0 = end - (12 - h) * SECONDS_PER_HOUR;
    time_t t1 = t0 + SECONDS_PER_HOUR;
    uint32_t n = health_service_get_minute_history(buf, 60, &t0, &t1);
    for (uint32_t i = 0; i < n; i++) {
      if (buf[i].is_invalid) {
        continue;
      }
      time_t mt = t0 + (time_t)i * 60;
      struct tm *lt = localtime(&mt);
      s_steps_day[(lt->tm_hour * 60 + lt->tm_min) / 10] += buf[i].steps;
    }
  }
  int32_t total = 0;
  for (int i = 0; i < 144; i++) {
    total += s_steps_day[i];
  }
  APP_LOG(APP_LOG_LEVEL_INFO, "steps refresh: %d total in past 12h",
          (int)total);
}

// True when a slot's complication is weather and there is data to show
static bool prv_slot_weather(uint8_t comp) {
  return comp == 0 && s_temp_cur != TEMP_UNSET;
}

// Frame tops for the two text lines, relative to the screen height. With
// the digital time hidden the lines tuck toward the vertical center,
// closing the hole the clock leaves behind.
static int16_t prv_top_line_y(int16_t h) {
  return h / 2 + (s_settings.time_style == 1 ? -28 : -52);
}
static int16_t prv_bottom_line_y(int16_t h) {
  return h / 2 + (s_settings.time_style == 1 ? 0 : 22);
}

// Center clock font per the size setting (index 0 x-small .. 4 x-large).
// X-large is a bundled OpenSans digits subset; the rest are system fonts.
// y_off is the text-box top relative to the screen center, tuned so each
// size sits visually centered like the original 42px clock.
static GFont s_time_font_56;
static GFont prv_time_font(int idx, int16_t *y_off) {
  static const int16_t offs[] = { -20, -23, -28, -33, -37 };
  *y_off = offs[idx];
  switch (idx) {
    case 0: return fonts_get_system_font(FONT_KEY_BITHAM_30_BLACK);
    case 1: return fonts_get_system_font(FONT_KEY_BITHAM_34_MEDIUM_NUMBERS);
    case 3: return fonts_get_system_font(FONT_KEY_ROBOTO_BOLD_SUBSET_49);
    case 4: return s_time_font_56;
    default: return fonts_get_system_font(FONT_KEY_BITHAM_42_BOLD);
  }
}

static char s_top_buf[24];
static char s_bottom_buf[24];

// Fill a text-line complication. Weather without data falls back to
// month/year; weather WITH data leaves the layer blank — the canvas draws
// the icon-and-runs version instead.
static void prv_fill_comp_text(uint8_t comp, struct tm *t, char *buf,
                               size_t n) {
  switch (comp) {
    case 1:
      strftime(buf, n, "%a %e", t);
      break;
    case 3: {
      int steps = (int)health_service_sum_today(HealthMetricStepCount);
      snprintf(buf, n, "%d steps", steps);
      break;
    }
    case 4:
      buf[0] = '\0';
      break;
    case 2:
    default:
      strftime(buf, n, "%b %y", t);
      break;
  }
}

static void prv_update_lines(struct tm *t) {
  // A line's text layer only renders the classic centered position; the
  // canvas draws the weather group and the arched edge panels itself
  if (s_month_layer) {
    if (prv_slot_weather(s_settings.top_comp) ||
        s_settings.top_data_pos != 0) {
      text_layer_set_text(s_month_layer, "");
    } else {
      prv_fill_comp_text(s_settings.top_comp, t, s_top_buf, sizeof(s_top_buf));
      text_layer_set_text(s_month_layer, s_top_buf);
    }
  }
  if (s_date_layer) {
    if (prv_slot_weather(s_settings.bottom_comp) ||
        s_settings.bottom_data_pos != 0) {
      text_layer_set_text(s_date_layer, "");
    } else {
      prv_fill_comp_text(s_settings.bottom_comp, t, s_bottom_buf,
                         sizeof(s_bottom_buf));
      text_layer_set_text(s_date_layer, s_bottom_buf);
    }
  }
  if (s_outline_layer) {
    layer_mark_dirty(s_outline_layer);
  }
}

// Each track has three explicit colors: active = progress fill, inactive =
// track background (also the passed-tick cutout color, so passed ticks read
// against the fill), tick = upcoming tick marks.
#define ARGB(field) ((GColor) {.argb = s_settings.field})
#define BG_COLOR ARGB(bg_argb)
#define HOUR_ACTIVE ARGB(hour_active_argb)
#define HOUR_INACTIVE ARGB(hour_inactive_argb)
#define HOUR_TICK ARGB(hour_tick_argb)
#define MINUTE_ACTIVE ARGB(min_active_argb)
#define MINUTE_INACTIVE ARGB(min_inactive_argb)
#define MINUTE_TICK ARGB(min_tick_argb)

// The center disc and its text colors; the hour digit keeps HOUR_ACTIVE
#define CENTER_BG ARGB(center_bg_argb)
#define CENTER_FG ARGB(center_fg_argb)

// Schedule pin bubble and glyph colors
#define PIN_BG ARGB(pin_bg_argb)
#define PIN_FG ARGB(pin_fg_argb)

// Rain ridge and step bar colors
#define RAIN_COLOR ARGB(rain_argb)
#define STEP_COLOR ARGB(step_argb)

// Circle-with-number, used by the circle indicator and both badges. The
// numeral font steps with the disc size, which itself tracks the band
// width, so wide tracks get a numeral that fills the badge.
static void prv_draw_circle_num(GContext *ctx, GPoint mid, int16_t cr,
                                GColor disc, GColor numcolor,
                                const char *num) {
  graphics_context_set_fill_color(ctx, disc);
  graphics_fill_circle(ctx, mid, cr);
  if (num) {
    static const struct {
      int16_t min_cr;     // smallest disc radius this tier fits in
      const char *key;
      int16_t dy, w, h;   // text box: top offset from center, size
    } tiers[] = {
      { 17, FONT_KEY_GOTHIC_28_BOLD, -18, 34, 32 },
      { 13, FONT_KEY_GOTHIC_24_BOLD, -15, 30, 28 },
      { 9, FONT_KEY_GOTHIC_18_BOLD, -12, 22, 20 },
      { 0, FONT_KEY_GOTHIC_14_BOLD, -9, 22, 16 },
    };
    unsigned i = 0;
    while (cr < tiers[i].min_cr) {
      i++;
    }
    graphics_context_set_text_color(ctx, numcolor);
    graphics_draw_text(ctx, num, fonts_get_system_font(tiers[i].key),
                       GRect(mid.x - tiers[i].w / 2, mid.y + tiers[i].dy,
                             tiers[i].w, tiers[i].h),
                       GTextOverflowModeWordWrap, GTextAlignmentCenter, NULL);
  }
}

// Trig-angle units subtended by one pixel of arc at radius r
static int32_t prv_px_angle(int16_t r) {
  return TRIG_MAX_ANGLE * 100 / (2 * 314 * r);
}

// Badge anchor per the position setting: locked to the unit tick,
// centered on the live progress edge, or tucked against the edge's inside
// or outside (inside = within the fill, which flips for inverted bars).
// Inside/outside keep a 1px gap so the edge stays visible past the badge.
static int32_t prv_badge_angle(int32_t edge, int32_t locked, uint8_t pos,
                               int16_t disc_r, int16_t r_mid, bool inv) {
  int32_t delta = (disc_r + 1) * prv_px_angle(r_mid);
  switch (pos) {
    case 1: return edge;
    case 2: return inv ? edge + delta : edge - delta;
    case 3: return inv ? edge - delta : edge + delta;
    default: return locked;
  }
}

// Disc/diamond radius for a band: 3px narrower than the track width
static int16_t prv_band_disc_r(int16_t band_w) {
  int16_t cr = (band_w - 3) / 2;
  return cr < 3 ? 3 : cr;
}

static GPoint prv_polar(GPoint center, int32_t angle, int16_t r) {
  return GPoint(center.x + sin_lookup(angle) * r / TRIG_MAX_RATIO,
                center.y - cos_lookup(angle) * r / TRIG_MAX_RATIO);
}

// Weather condition icon (sun / cloud / rain cloud), centered on c.
// Leaves the stroke width at 1.
static void prv_draw_weather_icon(GContext *ctx, GPoint c, GColor color) {
  int16_t wx = c.x, wy = c.y;
  graphics_context_set_stroke_width(ctx, 1);
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_fill_color(ctx, color);
  if (s_temp_cond == 0) {  // sun: disc and rays
    graphics_fill_circle(ctx, GPoint(wx, wy), 3);
    graphics_draw_line(ctx, GPoint(wx, wy - 7), GPoint(wx, wy - 5));
    graphics_draw_line(ctx, GPoint(wx, wy + 5), GPoint(wx, wy + 7));
    graphics_draw_line(ctx, GPoint(wx - 7, wy), GPoint(wx - 5, wy));
    graphics_draw_line(ctx, GPoint(wx + 5, wy), GPoint(wx + 7, wy));
    graphics_draw_line(ctx, GPoint(wx - 5, wy - 5), GPoint(wx - 4, wy - 4));
    graphics_draw_line(ctx, GPoint(wx + 4, wy - 4), GPoint(wx + 5, wy - 5));
    graphics_draw_line(ctx, GPoint(wx - 5, wy + 5), GPoint(wx - 4, wy + 4));
    graphics_draw_line(ctx, GPoint(wx + 4, wy + 4), GPoint(wx + 5, wy + 5));
  } else {  // cloud, with rain streaks for condition 2
    int16_t cy = wy - (s_temp_cond == 2 ? 2 : 0);
    graphics_fill_circle(ctx, GPoint(wx - 3, cy + 1), 3);
    graphics_fill_circle(ctx, GPoint(wx + 1, cy - 2), 4);
    graphics_fill_circle(ctx, GPoint(wx + 4, cy + 1), 3);
    graphics_fill_rect(ctx, GRect(wx - 5, cy + 1, 11, 4), 0, GCornerNone);
    if (s_temp_cond == 2) {
      graphics_draw_line(ctx, GPoint(wx - 3, cy + 7), GPoint(wx - 4, cy + 10));
      graphics_draw_line(ctx, GPoint(wx + 1, cy + 7), GPoint(wx, cy + 10));
      graphics_draw_line(ctx, GPoint(wx + 5, cy + 7), GPoint(wx + 4, cy + 10));
    }
  }
}

// Arched edge panels. The SDK cannot draw rotated text, so each frame the
// panel content is first rendered flat in a scratch strip near the screen
// center (full-width rows on the round framebuffer), captured back out of
// the framebuffer into a bitmap, erased, and later re-stamped glyph by
// glyph with graphics_draw_rotated_bitmap so every glyph's bottom faces
// the screen center.
#define PANEL_DEPTH 24
#define PANEL_CR 7
#define PANEL_PAD 6

typedef struct {
  struct {
    char c;
    int16_t w;
    int16_t x;       // offset in the flat scratch strip
    GBitmap *stamp;  // this glyph's own slice, lifted from the framebuffer
  } run[26];
  int n;
  int16_t total;
  bool dirty;        // stamps need a rebuild this frame
  // Resolved each frame: final center angle (after smart move) and the
  // color set chosen by whether the panel sits over the fill or the empty
  // track. The text color is baked into the captured strip, so it joins
  // the signature; bg/border are applied at draw time.
  int32_t mid;
  uint8_t bg_argb, border_argb, text_argb;
  // Content signature; rebuilding only on change matters because releasing
  // a captured framebuffer re-dirties the layer — capturing every frame
  // would render forever and trip the watchdog
  char sig[34];
} PanelRun;

// True when angle a falls within the arc swept clockwise from start to end
static bool prv_angle_in_arc(int32_t a, int32_t start, int32_t end) {
  int32_t span = ((end - start) % TRIG_MAX_ANGLE + TRIG_MAX_ANGLE) %
                 TRIG_MAX_ANGLE;
  int32_t off = ((a - start) % TRIG_MAX_ANGLE + TRIG_MAX_ANGLE) %
                TRIG_MAX_ANGLE;
  return off <= span;
}

// Home angle for an edge panel — kind 0 top, 1 bottom, 2 left, 3 right — at
// position 1/2. pos 0 is not an edge panel (a centered line for top/bottom,
// off for left/right) and returns -1.
static int32_t prv_panel_home(int kind, uint8_t pos) {
  if (pos == 0) {
    return -1;
  }
  switch (kind) {
    case 0: return pos == 1 ? 7 * TRIG_MAX_ANGLE / 8 : 0;
    case 1: return pos == 1 ? 3 * TRIG_MAX_ANGLE / 8 : TRIG_MAX_ANGLE / 2;
    case 2: return pos == 1 ? 3 * TRIG_MAX_ANGLE / 4 : 5 * TRIG_MAX_ANGLE / 8;
    default: return pos == 1 ? TRIG_MAX_ANGLE / 8 : TRIG_MAX_ANGLE / 4;
  }
}

// Glyphs read bottom-toward-center, except on the lower half where the run
// flips to read upright (the bottom-right/bottom/bottom-left positions).
static bool prv_panel_flip(int32_t home) {
  return home > TRIG_MAX_ANGLE / 4 && home < 3 * TRIG_MAX_ANGLE / 4;
}

// File-scope: a PanelRun is far too large for the app stack
static PanelRun s_top_run;
static PanelRun s_bottom_run;
static PanelRun s_left_run;
static PanelRun s_right_run;

static void prv_reset_panel_run(PanelRun *pr) {
  for (int i = 0; i < pr->n; i++) {
    if (pr->run[i].stamp) {
      gbitmap_destroy(pr->run[i].stamp);
      pr->run[i].stamp = NULL;
    }
  }
  pr->n = 0;
  pr->total = 0;
  pr->dirty = false;
  pr->sig[0] = '\0';
}

// Lay out a panel's content as a run of glyph slots (c == '\0' marks the
// weather icon). Keeps the previous frame's stamps when nothing changed;
// otherwise drops them and flags the run for a rebuild.
// home_mid is the panel's resting center; smart_edge is the outer track's
// progress angle (-1 to disable smart move); fill_start/fill_end bound the
// track's filled arc; act/inact are {bg,outline,text} argb for over-fill
// vs over-empty-track. Resolves pr->mid and the chosen colors every frame
// and rebuilds the cached glyph strip only when its pixels would change.
static void prv_measure_panel_run(uint8_t comp, struct tm *t, PanelRun *pr,
                                  int32_t home_mid, int32_t smart_edge,
                                  int16_t badge_in, int16_t badge_out,
                                  int16_t panel_outer, int32_t fill_start,
                                  int32_t fill_end, const uint8_t act[3],
                                  const uint8_t inact[3]) {
  char chars[28];
  int cn = 0;
  char buf[24];
  char cur_buf[8], lh_buf[12];
  if (comp == 4) {
    prv_reset_panel_run(pr);
    return;
  }
  if (prv_slot_weather(comp)) {
    snprintf(cur_buf, sizeof(cur_buf), "%d", s_temp_cur);
    snprintf(lh_buf, sizeof(lh_buf), "%d/%d", s_temp_low, s_temp_high);
    for (char *p = cur_buf; *p && cn < 25; p++) { chars[cn++] = *p; }
    chars[cn++] = 1;  // icon slot (placeholder distinct from terminator)
    for (char *p = lh_buf; *p && cn < 26; p++) { chars[cn++] = *p; }
  } else {
    prv_fill_comp_text(comp, t, buf, sizeof(buf));
    for (char *p = buf; *p && cn < 26; p++) { chars[cn++] = *p; }
  }
  if (cn == 0) {
    prv_reset_panel_run(pr);
    return;
  }

  // Glyph widths (cheap single-char layouts, recomputed each frame)
  GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  GRect probe = GRect(0, 0, 100, 24);
  int16_t w[26], total = 0;
  for (int i = 0; i < cn; i++) {
    if (chars[i] == 1) {
      w[i] = 22;  // icon, with breathing room
    } else {
      char s[2] = { chars[i], '\0' };
      w[i] = graphics_text_layout_get_content_size(
                 s, font, probe, GTextOverflowModeWordWrap,
                 GTextAlignmentLeft).w + 2;
    }
    total += w[i];
  }

  // Resolve the final center via smart move, then pick the color set by
  // which region the panel center lands over
  int16_t r_mid = panel_outer - PANEL_DEPTH / 2;
  int32_t app = prv_px_angle(r_mid);
  int32_t span = (total + 2 * PANEL_PAD) * app;
  int32_t mid = home_mid;
  if (smart_edge >= 0) {
    int32_t guard = 8, gap = 4;
    int32_t out_clear = badge_out > 0 && badge_out + gap > guard
                            ? badge_out + gap : guard;
    int32_t in_clear = badge_in > 0 && badge_in + gap > guard
                           ? badge_in + gap : guard;
    int32_t fwd = span / 2 + out_clear * app;
    int32_t back = span / 2 + in_clear * app;
    int32_t rel = smart_edge - mid;
    rel = ((rel % TRIG_MAX_ANGLE) + TRIG_MAX_ANGLE + TRIG_MAX_ANGLE / 2) %
              TRIG_MAX_ANGLE -
          TRIG_MAX_ANGLE / 2;
    if (rel < 0 && rel > -fwd) {
      mid += rel + fwd;
    } else if (rel >= 0 && rel < back) {
      mid += rel - back;
    }
  }
  const uint8_t *cs =
      prv_angle_in_arc(mid, fill_start, fill_end) ? act : inact;
  pr->mid = mid;
  pr->bg_argb = cs[0];
  pr->border_argb = cs[1];
  pr->text_argb = cs[2];

  // Strip cache: bg and text are baked into the captured pixels, so they
  // join the signature (outline is not — it draws fresh each frame)
  char sig[34];
  sig[0] = (char)(comp + 2);
  sig[1] = (char)(pr->bg_argb | 1);
  sig[2] = (char)(pr->text_argb | 1);
  sig[3] = (char)(s_temp_cond + 2);
  memcpy(sig + 4, chars, cn);
  sig[4 + cn] = '\0';
  if (pr->n > 0 && strncmp(sig, pr->sig, sizeof(pr->sig)) == 0) {
    pr->dirty = false;  // cached stamps still match; only mid/colors moved
    return;
  }
  for (int i = 0; i < pr->n; i++) {
    if (pr->run[i].stamp) {
      gbitmap_destroy(pr->run[i].stamp);
      pr->run[i].stamp = NULL;
    }
  }
  memcpy(pr->sig, sig, sizeof(pr->sig));
  pr->dirty = true;
  pr->total = total;
  pr->n = cn;
  int16_t x = 0;
  for (int i = 0; i < cn; i++) {
    pr->run[i].c = chars[i] == 1 ? '\0' : chars[i];
    pr->run[i].w = w[i];
    pr->run[i].x = x;
    pr->run[i].stamp = NULL;
    x += w[i];
  }
}

// Render the runs flat into scratch strips, lift them out of the
// framebuffer, and erase the scratch. Must run before anything else is
// drawn this frame: the framebuffer is still flat window-background, so
// erasing leaves no seams. Strips sit on the center rows because the round
// framebuffer only backs full-width pixels there.
static void prv_prepare_panel_strips(GContext *ctx, GPoint center,
                                     PanelRun *prs[], int count) {
  GFont font = fonts_get_system_font(FONT_KEY_GOTHIC_18);
  int16_t erase_w = 0;
  for (int k = 0; k < count; k++) {
    PanelRun *pr = prs[k];
    if (pr->n == 0 || !pr->dirty) {
      continue;
    }
    GColor text_color = (GColor){.argb = pr->text_argb};
    int16_t x0 = center.x - pr->total / 2;
    int16_t ys = center.y - PANEL_DEPTH * count / 2 + k * PANEL_DEPTH;
    graphics_context_set_fill_color(ctx, (GColor){.argb = pr->bg_argb});
    graphics_fill_rect(ctx, GRect(x0, ys, pr->total, PANEL_DEPTH), 0,
                       GCornerNone);
    graphics_context_set_text_color(ctx, text_color);
    for (int i = 0; i < pr->n; i++) {
      if (pr->run[i].c == '\0') {
        prv_draw_weather_icon(
            ctx, GPoint(x0 + pr->run[i].x + pr->run[i].w / 2, ys + 12),
            text_color);
      } else {
        char s[2] = { pr->run[i].c, '\0' };
        graphics_draw_text(ctx, s, font,
                           GRect(x0 + pr->run[i].x, ys, pr->run[i].w, 22),
                           GTextOverflowModeWordWrap, GTextAlignmentCenter,
                           NULL);
      }
    }
    if (pr->total > erase_w) {
      erase_w = pr->total;
    }
  }
  if (erase_w == 0) {
    return;  // every run is cached; skip the capture (it re-dirties us)
  }
  GBitmap *fb = graphics_capture_frame_buffer(ctx);
  if (fb) {
    for (int k = 0; k < count; k++) {
      PanelRun *pr = prs[k];
      if (pr->n == 0 || !pr->dirty) {
        continue;
      }
      int16_t x0 = center.x - pr->total / 2;
      int16_t ys = center.y - PANEL_DEPTH * count / 2 + k * PANEL_DEPTH;
      for (int i = 0; i < pr->n; i++) {
        GBitmap *st = gbitmap_create_blank(
            GSize(pr->run[i].w, PANEL_DEPTH), GBitmapFormat8Bit);
        pr->run[i].stamp = st;
        if (!st) {
          continue;
        }
        uint8_t *dst = gbitmap_get_data(st);
        uint16_t stride = gbitmap_get_bytes_per_row(st);
        for (int y = 0; y < PANEL_DEPTH; y++) {
          GBitmapDataRowInfo row = gbitmap_get_data_row_info(fb, ys + y);
          memcpy(dst + y * stride, row.data + x0 + pr->run[i].x,
                 pr->run[i].w);
        }
      }
      pr->dirty = false;
    }
    graphics_release_frame_buffer(ctx, fb);
  }
  if (erase_w > 0) {
    graphics_context_set_fill_color(ctx, BG_COLOR);
    graphics_fill_rect(ctx,
                       GRect(center.x - erase_w / 2,
                             center.y - PANEL_DEPTH * count / 2, erase_w,
                             PANEL_DEPTH * count),
                       0, GCornerNone);
  }
}

// Quarter-circle corner for the panel outline, drawn as a short polyline:
// segment joins with round caps render far smoother than graphics_draw_arc
// does on a 7px radius
static void prv_panel_corner(GContext *ctx, GPoint c, int32_t from,
                             int32_t to) {
  GPoint prev = GPoint(c.x + sin_lookup(from) * PANEL_CR / TRIG_MAX_RATIO,
                       c.y - cos_lookup(from) * PANEL_CR / TRIG_MAX_RATIO);
  for (int k = 1; k <= 6; k++) {
    int32_t p = from + (to - from) * k / 6;
    GPoint cur = GPoint(c.x + sin_lookup(p) * PANEL_CR / TRIG_MAX_RATIO,
                        c.y - cos_lookup(p) * PANEL_CR / TRIG_MAX_RATIO);
    graphics_draw_line(ctx, prev, cur);
    prev = cur;
  }
}

// Arched data panel hugging the dial edge, centered on mid_angle: an
// annular sector filled with its own background, outlined along the
// showing sides — the inner arc and the two radial ends, meeting in
// rounded corners — and open against the screen edge (no outline, square
// corners there). The prepared strip is stamped along the arc one glyph at
// a time, rotated so its bottom faces the screen center — or, flipped, its
// top, with the run reversed so it still reads left-to-right.
static void prv_draw_data_panel(GContext *ctx, GPoint center, int16_t r_out,
                                PanelRun *pr, bool flip) {
  if (pr->n == 0) {
    return;
  }
  GColor bg = (GColor){.argb = pr->bg_argb};
  GColor border = (GColor){.argb = pr->border_argb};
  int32_t mid_angle = pr->mid;  // already smart-moved at measure time
  int16_t r_in = r_out - PANEL_DEPTH;
  int16_t r_mid = r_in + PANEL_DEPTH / 2;
  int32_t app = prv_px_angle(r_mid);
  int32_t app_in = prv_px_angle(r_in);
  int32_t span = (pr->total + 2 * PANEL_PAD) * app;
  int32_t a0 = mid_angle - span / 2;
  int32_t a1 = mid_angle + span / 2;
  int32_t cr_ang = PANEL_CR * prv_px_angle(r_in + PANEL_CR);

  // Background: full-depth sector between the corners, then 1px angular
  // slices through each corner whose depth follows the corner circle, so
  // the fill rounds off without disc-tangency artifacts. Table is the
  // circle cut for PANEL_CR == 7.
  static const uint8_t corner_cut[PANEL_CR] = { 7, 3, 2, 1, 1, 0, 0 };
  GRect outer_rect = GRect(center.x - r_out, center.y - r_out,
                           2 * r_out + 1, 2 * r_out + 1);
  graphics_context_set_fill_color(ctx, bg);
  graphics_fill_radial(ctx, outer_rect, GOvalScaleModeFitCircle, PANEL_DEPTH,
                       a0 + PANEL_CR * app_in, a1 - PANEL_CR * app_in);
  for (int j = 0; j < PANEL_CR; j++) {
    graphics_fill_radial(ctx, outer_rect, GOvalScaleModeFitCircle,
                         PANEL_DEPTH - corner_cut[j], a0 + j * app_in,
                         a0 + (j + 1) * app_in);
    graphics_fill_radial(ctx, outer_rect, GOvalScaleModeFitCircle,
                         PANEL_DEPTH - corner_cut[j], a1 - (j + 1) * app_in,
                         a1 - j * app_in);
  }

  // Glyph stamps, rotated to stand on the arc (or hang from it, flipped)
  for (int i = 0; i < pr->n; i++) {
    if (!pr->run[i].stamp) {
      continue;
    }
    int32_t along = (PANEL_PAD + pr->run[i].x + pr->run[i].w / 2) * app;
    int32_t ang = flip ? a1 - along : a0 + along;
    int32_t rot = ang + (flip ? TRIG_MAX_ANGLE / 2 : 0);
    graphics_draw_rotated_bitmap(
        ctx, pr->run[i].stamp,
        GPoint(pr->run[i].w / 2, PANEL_DEPTH / 2),
        ((rot % TRIG_MAX_ANGLE) + TRIG_MAX_ANGLE) % TRIG_MAX_ANGLE,
        prv_polar(center, ang, r_mid));
  }

  // Outline on the showing sides only, drawn above the stamps so rotated
  // stamp corners never poke past the panel border: inner arc, radial
  // ends, and the rounded corners joining them — nothing along the screen
  // edge
  graphics_context_set_stroke_color(ctx, border);
  graphics_context_set_stroke_width(ctx, 2);
  GRect inner_rect = GRect(center.x - r_in, center.y - r_in,
                           2 * r_in + 1, 2 * r_in + 1);
  graphics_draw_arc(ctx, inner_rect, GOvalScaleModeFitCircle,
                    a0 + cr_ang, a1 - cr_ang);
  graphics_draw_line(ctx, prv_polar(center, a0, r_out),
                     prv_polar(center, a0, r_in + PANEL_CR));
  graphics_draw_line(ctx, prv_polar(center, a1, r_out),
                     prv_polar(center, a1, r_in + PANEL_CR));
  prv_panel_corner(ctx, prv_polar(center, a0 + cr_ang, r_in + PANEL_CR),
                   a0 + cr_ang + 3 * TRIG_MAX_ANGLE / 4,
                   a0 + cr_ang + TRIG_MAX_ANGLE / 2);
  prv_panel_corner(ctx, prv_polar(center, a1 - cr_ang, r_in + PANEL_CR),
                   a1 - cr_ang + TRIG_MAX_ANGLE / 4,
                   a1 - cr_ang + TRIG_MAX_ANGLE / 2);
}

// Progress-bar fill with rounded caps on both ends. The anchor cap is
// half-shifted past the anchor so its tick mark doesn't flatten the dome;
// the time-edge cap is inscribed so its rounded tip lands exactly on the
// current time. round_a1 says the anchor is at a1 (the inverted countdown
// bars). Disc radius is clamped so the caps sit flush inside the band.
static void prv_fill_bar(GContext *ctx, GPoint center, int16_t r_out,
                         int16_t band_w, int32_t a0, int32_t a1,
                         GColor color, int16_t rc, bool round_a1) {
  graphics_context_set_fill_color(ctx, color);
  GRect rect = GRect(center.x - r_out, center.y - r_out,
                     2 * r_out + 1, 2 * r_out + 1);
  if (rc > band_w / 2) {
    rc = band_w / 2;
  }
  if (a1 - a0 >= TRIG_MAX_ANGLE) {  // full ring: no ends to round
    graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, band_w,
                         0, TRIG_MAX_ANGLE);
    return;
  }
  int32_t delta = rc * prv_px_angle(r_out - band_w / 2);
  int32_t half = delta / 2;
  // cap circle centers at each end: anchor shifted, time edge inscribed
  int32_t c_lo = round_a1 ? a0 + delta : a0 + half;
  int32_t c_hi = round_a1 ? a1 - half : a1 - delta;
  if (rc < 1 || c_hi <= c_lo) {
    graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, band_w, a0, a1);
    return;
  }
  graphics_fill_radial(ctx, rect, GOvalScaleModeFitCircle, band_w,
                       c_lo, c_hi);
  int16_t mid_w = band_w - 2 * rc;
  if (mid_w > 0) {
    GRect mid_rect = GRect(center.x - (r_out - rc), center.y - (r_out - rc),
                           2 * (r_out - rc) + 1, 2 * (r_out - rc) + 1);
    graphics_fill_radial(ctx, mid_rect, GOvalScaleModeFitCircle, mid_w,
                         c_lo - delta, c_lo);
    graphics_fill_radial(ctx, mid_rect, GOvalScaleModeFitCircle, mid_w,
                         c_hi, c_hi + delta);
  }
  // Pebble discs render 2r+1 px tall, so clamp the radius and seat each
  // disc flush against its band edge (pokes toward the filled body are
  // invisible; pokes past the silhouette are not)
  int16_t r_disc = rc * 2 + 1 > band_w ? (band_w - 1) / 2 : rc;
  int16_t rads[2] = {(int16_t)(r_out - r_disc),
                     (int16_t)(r_out - band_w + 1 + r_disc)};
  int32_t angs[2] = {c_lo, c_hi};
  for (int i = 0; i < 2; i++) {
    for (int j = 0; j < 2; j++) {
      GPoint p =
          GPoint(center.x + sin_lookup(angs[i]) * rads[j] / TRIG_MAX_RATIO,
                 center.y - cos_lookup(angs[i]) * rads[j] / TRIG_MAX_RATIO);
      graphics_fill_circle(ctx, p, r_disc);
    }
  }
}

// Comet trail behind a moving indicator, drawn as radial segments (like
// the rain ridge): flat head at the indicator's center angle, centered on
// the same band radius as the indicator, tapering to nothing at the tail.
// The caller caps `w` at the indicator's own radial extent so the wake
// never sticks out beyond the shape it follows.
static void prv_draw_trail(GContext *ctx, GPoint center, int32_t ang,
                           int16_t r_mid, GColor color, int16_t len,
                           int16_t w, bool taper) {
  if (len < 1 || w < 1) {
    return;
  }
  graphics_context_set_stroke_color(ctx, color);
  graphics_context_set_stroke_width(ctx, 2);
  int32_t px = prv_px_angle(r_mid);
  for (int16_t d = 0; d <= len; d++) {
    int16_t cw = taper ? (w * (len - d) / len) : w;
    if (cw < 1) {
      continue;
    }
    int32_t a = ang - d * px;
    int16_t r_lo = r_mid - cw / 2;
    int16_t r_hi = r_lo + cw - 1;
    graphics_draw_line(
        ctx,
        GPoint(center.x + sin_lookup(a) * r_lo / TRIG_MAX_RATIO,
               center.y - cos_lookup(a) * r_lo / TRIG_MAX_RATIO),
        GPoint(center.x + sin_lookup(a) * r_hi / TRIG_MAX_RATIO,
               center.y - cos_lookup(a) * r_hi / TRIG_MAX_RATIO));
  }
}

// Hand / diamond / circle "now" indicators, drawn centered in a track band
// at the given angle (bar and block styles are radial fills at the call
// site instead)
static void prv_draw_indicator(GContext *ctx, GPoint center, int32_t ang,
                               int16_t r_out, int16_t band_w, uint8_t style,
                               GColor color, const char *num) {
  int32_t sa = sin_lookup(ang), ca = cos_lookup(ang);
  int16_t r_in = r_out - band_w + 1;
  int16_t r_mid = r_out - band_w / 2;
  // round the polar conversion so the marker stays centered in the band
  int32_t mx = sa * r_mid, my = ca * r_mid;
  GPoint mid = GPoint(
      center.x + (mx + (mx >= 0 ? TRIG_MAX_RATIO : -TRIG_MAX_RATIO) / 2) / TRIG_MAX_RATIO,
      center.y - (my + (my >= 0 ? TRIG_MAX_RATIO : -TRIG_MAX_RATIO) / 2) / TRIG_MAX_RATIO);
  if (style == IND_HAND) {
    // 5px wide with a rounded cap at the outer tip
    GPoint tip = GPoint(center.x + sa * (r_out - 2) / TRIG_MAX_RATIO,
                        center.y - ca * (r_out - 2) / TRIG_MAX_RATIO);
    graphics_context_set_stroke_width(ctx, 5);
    graphics_context_set_stroke_color(ctx, color);
    graphics_draw_line(ctx, tip,
                       GPoint(center.x + sa * r_in / TRIG_MAX_RATIO,
                              center.y - ca * r_in / TRIG_MAX_RATIO));
    graphics_context_set_fill_color(ctx, color);
    graphics_fill_circle(ctx, tip, 2);
  } else if (style == IND_DIAMOND) {
    int16_t rh = prv_band_disc_r(band_w);
    int16_t px = ca * 8 / TRIG_MAX_RATIO, py = sa * 8 / TRIG_MAX_RATIO;
    GPathInfo info = {
      .num_points = 4,
      .points = (GPoint[]) {
        GPoint(center.x + sa * (r_mid + rh) / TRIG_MAX_RATIO,
               center.y - ca * (r_mid + rh) / TRIG_MAX_RATIO),
        GPoint(mid.x + px, mid.y + py),
        GPoint(center.x + sa * (r_mid - rh) / TRIG_MAX_RATIO,
               center.y - ca * (r_mid - rh) / TRIG_MAX_RATIO),
        GPoint(mid.x - px, mid.y - py)},
    };
    graphics_context_set_fill_color(ctx, color);
    GPath *p = gpath_create(&info);
    gpath_draw_filled(ctx, p);
    gpath_destroy(p);
  } else if (style == IND_CIRCLE) {
    prv_draw_circle_num(ctx, mid, prv_band_disc_r(band_w), color, BG_COLOR,
                        num);
  } else if (style == IND_TRIANGLE) {
    // Base arced along the track's inner edge, hanging 1px toward center;
    // apex points outward ~3/4 up the band (a touch more in raw numbers so
    // the antialiased tip reads at 3/4). Base width matches the arced cap.
    int16_t base_r = r_in - 1;
    int16_t apex_r = base_r + (band_w * 7) / 8;
    GPoint bc = GPoint(center.x + sa * base_r / TRIG_MAX_RATIO,
                       center.y - ca * base_r / TRIG_MAX_RATIO);
    int16_t px = ca * 9 / TRIG_MAX_RATIO, py = sa * 9 / TRIG_MAX_RATIO;
    GPathInfo info = {
      .num_points = 3,
      .points = (GPoint[]) {
        GPoint(center.x + sa * apex_r / TRIG_MAX_RATIO,
               center.y - ca * apex_r / TRIG_MAX_RATIO),
        GPoint(bc.x + px, bc.y + py), GPoint(bc.x - px, bc.y - py)},
    };
    graphics_context_set_fill_color(ctx, color);
    GPath *p = gpath_create(&info);
    gpath_draw_filled(ctx, p);
    gpath_destroy(p);
    int32_t half = 9 * TRIG_MAX_ANGLE / (2 * 314 * base_r / 100);
    GRect cap = GRect(center.x - (base_r + 2), center.y - (base_r + 2),
                      2 * (base_r + 2) + 1, 2 * (base_r + 2) + 1);
    graphics_fill_radial(ctx, cap, GOvalScaleModeFitCircle, 3,
                         ang + TRIG_MAX_ANGLE - half,
                         ang + TRIG_MAX_ANGLE + half);
  }
}

// Clay sends times as "HH:MM" strings
static int16_t prv_parse_time_min(const char *s) {
  int h = 0, m = 0;
  while (*s >= '0' && *s <= '9') {
    h = h * 10 + (*s++ - '0');
  }
  if (*s == ':') {
    s++;
  }
  while (*s >= '0' && *s <= '9') {
    m = m * 10 + (*s++ - '0');
  }
  int v = h * 60 + m;
  return (v < 0 || v >= 24 * 60) ? 0 : v;
}

// The desktop settings page packs the whole schedule into one string:
// "icon@HH:MM,icon@HH:MM,..." — variable-length lists don't fit AppMessage
// keys naturally, and Clay has no repeating sections anyway
static void prv_parse_schedule(const char *s) {
  int n = 0;
  while (*s && n < MAX_SCHEDULE) {
    int icon = 0, h = 0, m = 0;
    while (*s >= '0' && *s <= '9') {
      icon = icon * 10 + (*s++ - '0');
    }
    if (*s == '@') {
      s++;
    }
    while (*s >= '0' && *s <= '9') {
      h = h * 10 + (*s++ - '0');
    }
    if (*s == ':') {
      s++;
    }
    while (*s >= '0' && *s <= '9') {
      m = m * 10 + (*s++ - '0');
    }
    s_settings.sched_icon[n] = icon;
    s_settings.sched_min[n] = (h * 60 + m) % 1440;
    n++;
    if (*s == ',') {
      s++;
    } else {
      break;
    }
  }
  // n == 0 is legitimate: the user cleared every schedule item
  s_settings.sched_count = n;
}

// Clay sends coordinates as decimal-degree strings; no strtof in the SDK
static float prv_parse_coord(const char *s) {
  float sign = 1.0f, v = 0.0f;
  if (*s == '-') {
    sign = -1.0f;
    s++;
  } else if (*s == '+') {
    s++;
  }
  while (*s >= '0' && *s <= '9') {
    v = v * 10.0f + (*s++ - '0');
  }
  if (*s == '.') {
    s++;
    float place = 0.1f;
    while (*s >= '0' && *s <= '9') {
      v += (*s++ - '0') * place;
      place *= 0.1f;
    }
  }
  return sign * v;
}

static float prv_sqrtf(float x) {
  if (x <= 0) {
    return 0;
  }
  float g = x > 1 ? x : 1;
  for (int i = 0; i < 12; i++) {
    g = 0.5f * (g + x / g);
  }
  return g;
}

static float prv_trig_sin(int32_t angle) {
  return (float)sin_lookup(angle) / TRIG_MAX_RATIO;
}

static float prv_trig_cos(int32_t angle) {
  return (float)cos_lookup(angle) / TRIG_MAX_RATIO;
}

// NOAA-style sunrise equation with integer trig lookups (the SDK ships no
// libm sin/cos/acos). cos_zenith picks the event: -0.01454 for sunrise/set
// (90.833 deg), then 96/102/108 deg for civil, nautical, and astronomical
// twilight. Results are minutes after local midnight; accurate to a couple
// of minutes, which is plenty at ~4 minutes per dial pixel.
static void prv_sun_times(struct tm *t, float cos_zenith,
                          int32_t *sunrise_min, int32_t *sunset_min) {
  int n = t->tm_yday;

  // Solar declination (Cooper's approximation)
  int32_t gamma = TRIG_MAX_ANGLE * (n + 10) / 365;
  float decl_deg = -23.44f * prv_trig_cos(gamma);
  int32_t decl = (int32_t)(decl_deg * TRIG_MAX_ANGLE / 360.0f);
  int32_t lat = (int32_t)(s_settings.lat_deg * TRIG_MAX_ANGLE / 360.0f);

  float cos_w = (cos_zenith - prv_trig_sin(lat) * prv_trig_sin(decl)) /
                (prv_trig_cos(lat) * prv_trig_cos(decl));
  if (cos_w > 1.0f) {
    cos_w = 1.0f;  // sun never rises
  } else if (cos_w < -1.0f) {
    cos_w = -1.0f;  // sun never sets
  }
  // acos(x) = atan2(sqrt(1-x^2), x); scale into int16 range for the lookup
  float sin_w = prv_sqrtf(1.0f - cos_w * cos_w);
  int32_t w0 = atan2_lookup((int16_t)(sin_w * 0x3fff), (int16_t)(cos_w * 0x3fff));
  float ha_minutes = (float)w0 * 360.0f / TRIG_MAX_ANGLE * 4.0f;

  // Equation of time, two-term approximation (minutes)
  int32_t b = TRIG_MAX_ANGLE * (n - 81) / 364;
  float eot = 9.87f * prv_trig_sin(2 * b) - 7.53f * prv_trig_cos(b) -
              1.5f * prv_trig_sin(b);

  float noon_utc = 720.0f - 4.0f * s_settings.lon_deg - eot;
  int32_t offset = t->tm_gmtoff / 60;  // watch-local minutes east of UTC
  *sunrise_min = ((int32_t)(noon_utc - ha_minutes) + offset + 1440) % 1440;
  *sunset_min = ((int32_t)(noon_utc + ha_minutes) + offset + 1440) % 1440;
}

// Inverted pointer bubble for schedule icons: a circle toward the watch
// center with a triangle pointing outward at an hour on the day dial.
// Returns the bubble center so a glyph can be drawn inside.
static GPoint prv_draw_icon_pointer(GContext *ctx, GPoint center,
                                    int32_t day_min, int16_t hour_outer,
                                    int16_t hour_w) {
  int32_t angle = prv_day_pos(day_min) % TRIG_MAX_ANGLE;
  int32_t sa = sin_lookup(angle), ca = cos_lookup(angle);
  // Apex lands just inside the hour band, wherever the ring stack put it
  const int16_t cap_r = 9;
  const int16_t apex_r = hour_outer - hour_w - s_settings.gap;
  // Inverted pins drop the pointer entirely: just the bubble, centered
  // in the hour band
  const int16_t cap_center_r = s_settings.invert_pins
      ? hour_outer - hour_w / 2
      : apex_r - 17;
  GPoint cap = GPoint(center.x + sa * cap_center_r / TRIG_MAX_RATIO,
                      center.y - ca * cap_center_r / TRIG_MAX_RATIO);
  graphics_context_set_fill_color(ctx, PIN_BG);
  graphics_fill_circle(ctx, cap, cap_r);
  if (!s_settings.invert_pins) {
    GPoint apex = GPoint(center.x + sa * apex_r / TRIG_MAX_RATIO,
                         center.y - ca * apex_r / TRIG_MAX_RATIO);
    int16_t px = ca * cap_r / TRIG_MAX_RATIO;
    int16_t py = sa * cap_r / TRIG_MAX_RATIO;
    GPathInfo info = {
      .num_points = 3,
      .points = (GPoint[]) {apex, GPoint(cap.x + px, cap.y + py),
                            GPoint(cap.x - px, cap.y - py)},
    };
    GPath *path = gpath_create(&info);
    gpath_draw_filled(ctx, path);
    gpath_destroy(path);
  }
  return cap;
}

static void prv_draw_wake_icon(GContext *ctx, GPoint c) {  // alarm clock
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, c, 5);
  graphics_draw_line(ctx, c, GPoint(c.x, c.y - 3));
  graphics_draw_line(ctx, c, GPoint(c.x + 2, c.y + 1));
  graphics_draw_line(ctx, GPoint(c.x - 4, c.y - 4), GPoint(c.x - 6, c.y - 6));
  graphics_draw_line(ctx, GPoint(c.x + 4, c.y - 4), GPoint(c.x + 6, c.y - 6));
}

static void prv_draw_meal_icon(GContext *ctx, GPoint c) {  // fork
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, GPoint(c.x, c.y - 1), GPoint(c.x, c.y + 6));  // handle
  graphics_draw_line(ctx, GPoint(c.x - 3, c.y - 6), GPoint(c.x - 3, c.y - 1));
  graphics_draw_line(ctx, GPoint(c.x, c.y - 6), GPoint(c.x, c.y - 1));
  graphics_draw_line(ctx, GPoint(c.x + 3, c.y - 6), GPoint(c.x + 3, c.y - 1));
  graphics_draw_line(ctx, GPoint(c.x - 3, c.y - 1), GPoint(c.x + 3, c.y - 1));
}

static void prv_draw_dinner_icon(GContext *ctx, GPoint c) {  // fork and knife
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  // fork, left
  graphics_draw_line(ctx, GPoint(c.x - 3, c.y - 2), GPoint(c.x - 3, c.y + 6));
  graphics_draw_line(ctx, GPoint(c.x - 5, c.y - 6), GPoint(c.x - 5, c.y - 2));
  graphics_draw_line(ctx, GPoint(c.x - 3, c.y - 6), GPoint(c.x - 3, c.y - 2));
  graphics_draw_line(ctx, GPoint(c.x - 1, c.y - 6), GPoint(c.x - 1, c.y - 2));
  graphics_draw_line(ctx, GPoint(c.x - 5, c.y - 2), GPoint(c.x - 1, c.y - 2));
  // knife, right: blade is a doubled line on its top half
  graphics_draw_line(ctx, GPoint(c.x + 3, c.y - 6), GPoint(c.x + 3, c.y + 6));
  graphics_draw_line(ctx, GPoint(c.x + 4, c.y - 6), GPoint(c.x + 4, c.y - 1));
}

static void prv_draw_bed_icon(GContext *ctx, GPoint c) {  // crescent moon
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_circle(ctx, c, 5);
  graphics_context_set_fill_color(ctx, PIN_BG);
  graphics_fill_circle(ctx, GPoint(c.x + 3, c.y - 2), 5);
}

static void prv_draw_coffee_icon(GContext *ctx, GPoint c) {  // mug with steam
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, GPoint(c.x - 4, c.y - 2), GPoint(c.x + 3, c.y - 2));
  graphics_draw_line(ctx, GPoint(c.x - 4, c.y - 2), GPoint(c.x - 3, c.y + 5));
  graphics_draw_line(ctx, GPoint(c.x + 3, c.y - 2), GPoint(c.x + 2, c.y + 5));
  graphics_draw_line(ctx, GPoint(c.x - 3, c.y + 5), GPoint(c.x + 2, c.y + 5));
  graphics_draw_circle(ctx, GPoint(c.x + 5, c.y), 2);  // handle
  graphics_draw_line(ctx, GPoint(c.x - 2, c.y - 6), GPoint(c.x - 2, c.y - 4));
  graphics_draw_line(ctx, GPoint(c.x + 1, c.y - 6), GPoint(c.x + 1, c.y - 4));
}

static void prv_draw_pill_icon(GContext *ctx, GPoint c) {  // capsule
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_round_rect(ctx, GRect(c.x - 6, c.y - 3, 13, 7), 3);
  graphics_draw_line(ctx, GPoint(c.x, c.y - 3), GPoint(c.x, c.y + 3));
}

static void prv_draw_dumbbell_icon(GContext *ctx, GPoint c) {  // weights
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, GPoint(c.x - 3, c.y), GPoint(c.x + 3, c.y));  // bar
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_rect(ctx, GRect(c.x - 6, c.y - 4, 3, 9), 0, GCornerNone);
  graphics_fill_rect(ctx, GRect(c.x + 4, c.y - 4, 3, 9), 0, GCornerNone);
}

static void prv_draw_droplet_icon(GContext *ctx, GPoint c) {  // water
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_circle(ctx, GPoint(c.x, c.y + 2), 4);
  GPathInfo info = {
    .num_points = 3,
    .points = (GPoint[]) {{0, -6}, {-4, 1}, {4, 1}},
  };
  GPath *p = gpath_create(&info);
  gpath_move_to(p, c);
  gpath_draw_filled(ctx, p);
  gpath_destroy(p);
}

static void prv_draw_heart_icon(GContext *ctx, GPoint c) {
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_circle(ctx, GPoint(c.x - 3, c.y - 2), 3);
  graphics_fill_circle(ctx, GPoint(c.x + 3, c.y - 2), 3);
  GPathInfo info = {
    .num_points = 3,
    .points = (GPoint[]) {{-6, -1}, {6, -1}, {0, 6}},
  };
  GPath *p = gpath_create(&info);
  gpath_move_to(p, c);
  gpath_draw_filled(ctx, p);
  gpath_destroy(p);
}

static void prv_draw_sun_icon(GContext *ctx, GPoint c) {
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_circle(ctx, c, 3);
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, GPoint(c.x, c.y - 7), GPoint(c.x, c.y - 5));
  graphics_draw_line(ctx, GPoint(c.x, c.y + 5), GPoint(c.x, c.y + 7));
  graphics_draw_line(ctx, GPoint(c.x - 7, c.y), GPoint(c.x - 5, c.y));
  graphics_draw_line(ctx, GPoint(c.x + 5, c.y), GPoint(c.x + 7, c.y));
  graphics_draw_line(ctx, GPoint(c.x - 5, c.y - 5), GPoint(c.x - 4, c.y - 4));
  graphics_draw_line(ctx, GPoint(c.x + 4, c.y - 4), GPoint(c.x + 5, c.y - 5));
  graphics_draw_line(ctx, GPoint(c.x - 5, c.y + 5), GPoint(c.x - 4, c.y + 4));
  graphics_draw_line(ctx, GPoint(c.x + 4, c.y + 4), GPoint(c.x + 5, c.y + 5));
}

static void prv_draw_book_icon(GContext *ctx, GPoint c) {  // open book
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, GPoint(c.x - 6, c.y - 3), GPoint(c.x, c.y - 5));
  graphics_draw_line(ctx, GPoint(c.x, c.y - 5), GPoint(c.x + 6, c.y - 3));
  graphics_draw_line(ctx, GPoint(c.x - 6, c.y + 4), GPoint(c.x, c.y + 2));
  graphics_draw_line(ctx, GPoint(c.x, c.y + 2), GPoint(c.x + 6, c.y + 4));
  graphics_draw_line(ctx, GPoint(c.x - 6, c.y - 3), GPoint(c.x - 6, c.y + 4));
  graphics_draw_line(ctx, GPoint(c.x + 6, c.y - 3), GPoint(c.x + 6, c.y + 4));
  graphics_draw_line(ctx, GPoint(c.x, c.y - 5), GPoint(c.x, c.y + 2));
}

static void prv_draw_work_icon(GContext *ctx, GPoint c) {  // briefcase
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_rect(ctx, GRect(c.x - 5, c.y - 2, 11, 8));
  graphics_draw_line(ctx, GPoint(c.x - 2, c.y - 4), GPoint(c.x + 2, c.y - 4));
  graphics_draw_line(ctx, GPoint(c.x - 2, c.y - 4), GPoint(c.x - 2, c.y - 2));
  graphics_draw_line(ctx, GPoint(c.x + 2, c.y - 4), GPoint(c.x + 2, c.y - 2));
  graphics_draw_line(ctx, GPoint(c.x - 5, c.y + 1), GPoint(c.x + 5, c.y + 1));
}

static void prv_draw_bike_icon(GContext *ctx, GPoint c) {
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_circle(ctx, GPoint(c.x - 4, c.y + 2), 3);
  graphics_draw_circle(ctx, GPoint(c.x + 4, c.y + 2), 3);
  graphics_draw_line(ctx, GPoint(c.x - 4, c.y + 2), GPoint(c.x - 1, c.y - 3));
  graphics_draw_line(ctx, GPoint(c.x - 1, c.y - 3), GPoint(c.x + 4, c.y + 2));
  graphics_draw_line(ctx, GPoint(c.x - 1, c.y - 3), GPoint(c.x + 2, c.y - 4));
}

static void prv_draw_music_icon(GContext *ctx, GPoint c) {  // note
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_circle(ctx, GPoint(c.x - 2, c.y + 4), 2);
  graphics_context_set_stroke_color(ctx, PIN_FG);
  graphics_context_set_stroke_width(ctx, 1);
  graphics_draw_line(ctx, GPoint(c.x, c.y + 4), GPoint(c.x, c.y - 5));
  graphics_draw_line(ctx, GPoint(c.x, c.y - 5), GPoint(c.x + 4, c.y - 3));
}

static void prv_draw_paw_icon(GContext *ctx, GPoint c) {
  graphics_context_set_fill_color(ctx, PIN_FG);
  graphics_fill_circle(ctx, GPoint(c.x, c.y + 2), 3);
  graphics_fill_circle(ctx, GPoint(c.x - 4, c.y - 2), 1);
  graphics_fill_circle(ctx, GPoint(c.x, c.y - 4), 1);
  graphics_fill_circle(ctx, GPoint(c.x + 4, c.y - 2), 1);
}

// Glyph ids shared with the settings page: 0 alarm, 1 fork, 2 fork+knife,
// 3 moon, 4 coffee, 5 pill, 6 dumbbell, 7 droplet, 8 heart, 9 sun,
// 10 book, 11 briefcase, 12 bike, 13 music note, 14 paw
static void prv_draw_glyph(GContext *ctx, GPoint c, uint8_t icon_id) {
  switch (icon_id) {
    case 1: prv_draw_meal_icon(ctx, c); break;
    case 2: prv_draw_dinner_icon(ctx, c); break;
    case 3: prv_draw_bed_icon(ctx, c); break;
    case 4: prv_draw_coffee_icon(ctx, c); break;
    case 5: prv_draw_pill_icon(ctx, c); break;
    case 6: prv_draw_dumbbell_icon(ctx, c); break;
    case 7: prv_draw_droplet_icon(ctx, c); break;
    case 8: prv_draw_heart_icon(ctx, c); break;
    case 9: prv_draw_sun_icon(ctx, c); break;
    case 10: prv_draw_book_icon(ctx, c); break;
    case 11: prv_draw_work_icon(ctx, c); break;
    case 12: prv_draw_bike_icon(ctx, c); break;
    case 13: prv_draw_music_icon(ctx, c); break;
    case 14: prv_draw_paw_icon(ctx, c); break;
    default: prv_draw_wake_icon(ctx, c); break;
  }
}

// Shape indicator (hand/diamond/circle/triangle) plus its comet trail for
// each track, extracted so it can draw either under or over the tick marks
static void prv_draw_hour_shape(GContext *ctx, GPoint center, int32_t day_pos,
                                int16_t hour_outer, int16_t hour_w,
                                struct tm *t) {
  if (s_settings.hour_indicator < IND_HAND) {
    return;
  }
  char hnum[4];
  int bh = s_settings.hour24 ? t->tm_hour : t->tm_hour % 12;
  if (!s_settings.hour24 && bh == 0) {
    bh = 12;
  }
  snprintf(hnum, sizeof(hnum), "%d", bh);
  // wake width never exceeds the indicator's radial extent
  int16_t ih = s_settings.hour_indicator == IND_HAND
                   ? hour_w : 2 * prv_band_disc_r(hour_w);
  int16_t tw = s_settings.hour_trail_w < ih ? s_settings.hour_trail_w : ih;
  prv_draw_trail(ctx, center, day_pos % TRIG_MAX_ANGLE,
                 hour_outer - hour_w / 2, HOUR_ACTIVE,
                 s_settings.hour_trail_len, tw,
                 s_settings.hour_trail_taper);
  prv_draw_indicator(ctx, center, day_pos % TRIG_MAX_ANGLE, hour_outer,
                     hour_w, s_settings.hour_indicator, HOUR_ACTIVE,
                     s_settings.show_badge ? hnum : NULL);
}

static void prv_draw_min_shape(GContext *ctx, GPoint center, int32_t min_pos,
                               int16_t radius, int16_t min_w, struct tm *t) {
  if (s_settings.min_indicator < IND_HAND) {
    return;
  }
  char mnum[4];
  snprintf(mnum, sizeof(mnum), "%02d", t->tm_min);
  int16_t ih = s_settings.min_indicator == IND_HAND
                   ? min_w : 2 * prv_band_disc_r(min_w);
  int16_t tw = s_settings.min_trail_w < ih ? s_settings.min_trail_w : ih;
  prv_draw_trail(ctx, center, min_pos, radius - min_w / 2, MINUTE_ACTIVE,
                 s_settings.min_trail_len, tw,
                 s_settings.min_trail_taper);
  prv_draw_indicator(ctx, center, min_pos, radius, min_w,
                     s_settings.min_indicator, MINUTE_ACTIVE,
                     s_settings.min_badge ? mnum : NULL);
}

// Standalone minute badge (non-circle indicators): a disc with the minute
// number, anchored per the badge-position setting. In the first few minutes
// the badge snaps to the 00 position (top) so it reads cleanly over the top
// marker instead of crowding it.
static void prv_draw_min_badge(GContext *ctx, GPoint center, int16_t min_outer,
                               int16_t min_w, struct tm *t, bool snap_top) {
  bool min_inv = s_settings.min_indicator == IND_BAR_INV ||
                 s_settings.min_indicator == IND_RETRO_INV;
  int16_t mb_r = min_outer - min_w / 2;
  int32_t min_pos = TRIG_MAX_ANGLE * t->tm_min / 60;
  int32_t mb_ang = snap_top ? 0
      : prv_badge_angle(min_pos, min_pos, s_settings.min_badge_pos,
                        prv_band_disc_r(min_w), mb_r, min_inv) %
            TRIG_MAX_ANGLE;
  int32_t mx2 = sin_lookup(mb_ang) * mb_r;
  int32_t my2 = cos_lookup(mb_ang) * mb_r;
  GPoint mb = GPoint(
      center.x + (mx2 + (mx2 >= 0 ? TRIG_MAX_RATIO : -TRIG_MAX_RATIO) / 2) / TRIG_MAX_RATIO,
      center.y - (my2 + (my2 >= 0 ? TRIG_MAX_RATIO : -TRIG_MAX_RATIO) / 2) / TRIG_MAX_RATIO);
  char mnum[4];
  snprintf(mnum, sizeof(mnum), "%02d", t->tm_min);
  prv_draw_circle_num(ctx, mb, prv_band_disc_r(min_w),
                      ARGB(min_badge_argb), ARGB(min_badge_text_argb), mnum);
}

static void prv_outline_update_proc(Layer *layer, GContext *ctx) {
  GRect bounds = layer_get_bounds(layer);
  GPoint center = grect_center_point(&bounds);
  // Integer center (130,130) sits half a pixel right/down of true center on
  // the 260px display, so inset by 2 to keep the stroke off the bezel edge
  uint16_t radius = bounds.size.w / 2 - 2;
  uint16_t min_w = s_settings.min_width, hour_w = s_settings.hour_width;
  uint16_t gap = s_settings.gap;
  // Ring stack, walked from the rim inward. The two tracks take the two
  // outer slots (order set by track_swap); the sun arc slots in outside
  // both (pos 2), between them (pos 1), or inside both (pos 0, default);
  // the center disc fills whatever is left.
  bool swap = s_settings.track_swap;
  uint16_t outer_w = swap ? hour_w : min_w;
  uint16_t inner_w = swap ? min_w : hour_w;
  int16_t saw = s_settings.show_sun_arc ? s_settings.sun_arc_width : 0;
  int16_t cur = radius;
  int16_t sun_outer = -1, outer_trk_outer, inner_trk_outer;
  if (saw && s_settings.sun_arc_pos == 2) { sun_outer = cur; cur -= saw + gap; }
  outer_trk_outer = cur; cur -= outer_w + gap;
  if (saw && s_settings.sun_arc_pos == 1) { sun_outer = cur; cur -= saw + gap; }
  inner_trk_outer = cur; cur -= inner_w + gap;
  if (saw && s_settings.sun_arc_pos == 0) { sun_outer = cur; cur -= saw + gap; }
  int16_t disc_r = cur;
  uint16_t hour_outer = swap ? outer_trk_outer : inner_trk_outer;
  uint16_t min_outer = swap ? inner_trk_outer : outer_trk_outer;
  int16_t night_outer = sun_outer;        // sun arc outer (-1 when hidden)
  int16_t panel_outer = outer_trk_outer;  // edge panels hug the outer track

  time_t now = time(NULL);
  struct tm *t = localtime(&now);

  // The two relocatable data panels hug the outer track, so they need that
  // track's progress edge (smart move dodges it), filled arc (picks the
  // panel color set), and badge reach (clearance) up front. Strips must be
  // lifted from the framebuffer before any dial drawing lands on it.
  int32_t day_minutes = t->tm_hour * 60 +
                        (s_settings.hour_smooth ? t->tm_min : 0);
  int32_t day_pos = prv_day_pos(day_minutes);
  int32_t min_pos = TRIG_MAX_ANGLE * t->tm_min / 60;
  int32_t panel_edge, panel_fill_start, panel_fill_end;
  int16_t panel_badge_in = 0, panel_badge_out = 0;
  if (swap) {  // hour track is outer
    bool hinv = s_settings.hour_indicator == IND_BAR_INV ||
                s_settings.hour_indicator == IND_RETRO_INV;
    int32_t anchor = DAY_DIAL_ANCHOR % TRIG_MAX_ANGLE;
    panel_edge = day_pos % TRIG_MAX_ANGLE;
    panel_fill_start = hinv ? panel_edge : anchor;
    panel_fill_end = hinv ? anchor : panel_edge;
    if (s_settings.show_badge && s_settings.hour_indicator != IND_CIRCLE) {
      int16_t dr = prv_band_disc_r(hour_w), off = 0;
      if (s_settings.hour_badge_pos == 2) { off = dr + 1; }
      else if (s_settings.hour_badge_pos == 3) { off = -(dr + 1); }
      if (hinv) { off = -off; }
      panel_badge_in = off + dr;
      panel_badge_out = dr - off;
      if (panel_badge_in < 0) { panel_badge_in = 0; }
      if (panel_badge_out < 0) { panel_badge_out = 0; }
    }
  } else {  // minute track is outer (default)
    bool minv = s_settings.min_indicator == IND_BAR_INV ||
                s_settings.min_indicator == IND_RETRO_INV;
    panel_edge = min_pos;
    panel_fill_start = minv ? min_pos : 0;
    panel_fill_end = minv ? 0 : min_pos;
    if (s_settings.min_badge && s_settings.min_indicator != IND_CIRCLE) {
      int16_t dr = prv_band_disc_r(min_w), off = 0;
      if (s_settings.min_badge_pos == 2) { off = dr + 1; }
      else if (s_settings.min_badge_pos == 3) { off = -(dr + 1); }
      if (minv) { off = -off; }
      panel_badge_in = off + dr;
      panel_badge_out = dr - off;
      if (panel_badge_in < 0) { panel_badge_in = 0; }
      if (panel_badge_out < 0) { panel_badge_out = 0; }
    }
  }
  // Four edge data panels around the dial (top, bottom, left, right). Each
  // resolves its home angle and upright/flip from its position, then shares
  // the outer-track edge/fill/badge context computed above.
  struct {
    PanelRun *run;
    uint8_t comp;
    int32_t home;
    bool flip;
    bool smart_off;
  } panels[4] = {
    { &s_top_run, s_settings.top_comp,
      prv_panel_home(0, s_settings.top_data_pos), false,
      s_settings.top_data_smart_off },
    { &s_bottom_run, s_settings.bottom_comp,
      prv_panel_home(1, s_settings.bottom_data_pos), false,
      s_settings.bottom_data_smart_off },
    { &s_left_run, s_settings.left_comp,
      prv_panel_home(2, s_settings.left_data_pos), false,
      s_settings.left_data_smart_off },
    { &s_right_run, s_settings.right_comp,
      prv_panel_home(3, s_settings.right_data_pos), false,
      s_settings.right_data_smart_off },
  };
  // All four panels share one color set (over empty track / over progress)
  uint8_t data_act[3] = { s_settings.data_act_bg_argb,
                          s_settings.data_act_border_argb,
                          s_settings.data_act_text_argb };
  uint8_t data_inact[3] = { s_settings.data_bg_argb,
                            s_settings.data_border_argb,
                            s_settings.data_text_argb };
  for (int k = 0; k < 4; k++) {
    panels[k].flip = panels[k].home >= 0 && prv_panel_flip(panels[k].home);
    if (panels[k].home >= 0) {
      prv_measure_panel_run(panels[k].comp, t, panels[k].run, panels[k].home,
                            panels[k].smart_off ? -1 : panel_edge,
                            panel_badge_in, panel_badge_out, panel_outer,
                            panel_fill_start, panel_fill_end, data_act,
                            data_inact);
    } else if (panels[k].run->n) {
      prv_reset_panel_run(panels[k].run);
    }
  }
  if (s_top_run.dirty || s_bottom_run.dirty || s_left_run.dirty ||
      s_right_run.dirty) {
    PanelRun *prs[] = { &s_top_run, &s_bottom_run, &s_left_run, &s_right_run };
    prv_prepare_panel_strips(ctx, center, prs, 4);
  }

  // Day-progress arc: anchored at the bottom (midnight), sweeping clockwise;
  // the leading edge is the current time on the 24-hour dial (noon at top).
  // Smooth fill creeps with the minutes; otherwise it snaps to the hour tick.
  // The track BACKGROUND honors the track type (solid band or a line of the
  // configured width at the band's center/inner/outer edge); the progress
  // fill, ticks, indicators, and badges always use the full band
  int16_t hf_outer = prv_line_outer(hour_outer, hour_w,
                                    s_settings.hour_track_type,
                                    s_settings.hour_track_line_w);
  int16_t hf_w = prv_line_thick(hour_w, s_settings.hour_track_type,
                                s_settings.hour_track_line_w);
  GRect hour_track_rect = GRect(center.x - hf_outer, center.y - hf_outer,
                                2 * hf_outer + 1, 2 * hf_outer + 1);
  GRect hour_rect = GRect(center.x - hour_outer, center.y - hour_outer,
                          2 * hour_outer + 1, 2 * hour_outer + 1);
  if (s_settings.hour_track_type != 4) {  // type 4 hides the background
    graphics_context_set_fill_color(ctx, HOUR_INACTIVE);  // track background
    graphics_fill_radial(ctx, hour_track_rect, GOvalScaleModeFitCircle, hf_w,
                         0, TRIG_MAX_ANGLE);
  }
  // "Now" on the hour track, per the configured indicator style (day_pos
  // computed up front for the edge panels)
  if (s_settings.hour_indicator == IND_BAR ||
      s_settings.hour_indicator == IND_RETRO) {
    prv_fill_bar(ctx, center, hour_outer, hour_w, DAY_DIAL_ANCHOR, day_pos,
                 HOUR_ACTIVE,
                 s_settings.hour_indicator == IND_BAR
                     ? s_settings.hour_corner_r : 0,
                 false);
  } else if (s_settings.hour_indicator == IND_BAR_INV ||
             s_settings.hour_indicator == IND_RETRO_INV) {
    // countdown: the remaining part of the day is the filled side
    prv_fill_bar(ctx, center, hour_outer, hour_w, day_pos,
                 DAY_DIAL_ANCHOR + TRIG_MAX_ANGLE, HOUR_ACTIVE,
                 s_settings.hour_indicator == IND_BAR_INV
                     ? s_settings.hour_corner_r : 0,
                 true);
  } else if (s_settings.hour_indicator == IND_BLOCK) {
    int32_t b0 = prv_day_pos(t->tm_hour * 60);
    graphics_context_set_fill_color(ctx, HOUR_ACTIVE);
    graphics_fill_radial(ctx, hour_rect, GOvalScaleModeFitCircle, hour_w,
                         b0,
                         b0 + TRIG_MAX_ANGLE / (s_settings.twelve_hour ? 12
                                                                       : 24));
  }
  // hand/diamond/circle styles draw later, above the tick marks

  // "Now" on the minute track, anchored at the top (minute 0)
  int16_t mf_outer = prv_line_outer(min_outer, min_w, s_settings.min_track_type,
                                    s_settings.min_track_line_w);
  int16_t mf_w = prv_line_thick(min_w, s_settings.min_track_type,
                                s_settings.min_track_line_w);
  GRect minute_track_rect = GRect(center.x - mf_outer, center.y - mf_outer,
                                  2 * mf_outer + 1, 2 * mf_outer + 1);
  GRect minute_rect = GRect(center.x - min_outer, center.y - min_outer,
                            2 * min_outer + 1, 2 * min_outer + 1);
  if (s_settings.min_track_type != 4) {  // type 4 hides the background
    graphics_context_set_fill_color(ctx, MINUTE_INACTIVE);  // track background
    graphics_fill_radial(ctx, minute_track_rect, GOvalScaleModeFitCircle,
                         mf_w, 0, TRIG_MAX_ANGLE);
  }
  // min_pos computed up front for the edge panels
  if (s_settings.min_indicator == IND_BAR ||
      s_settings.min_indicator == IND_RETRO) {
    prv_fill_bar(ctx, center, min_outer, min_w, 0, min_pos, MINUTE_ACTIVE,
                 s_settings.min_indicator == IND_BAR
                     ? s_settings.min_corner_r : 0,
                 false);
  } else if (s_settings.min_indicator == IND_BAR_INV ||
             s_settings.min_indicator == IND_RETRO_INV) {
    prv_fill_bar(ctx, center, min_outer, min_w, min_pos, TRIG_MAX_ANGLE,
                 MINUTE_ACTIVE,
                 s_settings.min_indicator == IND_BAR_INV
                     ? s_settings.min_corner_r : 0,
                 true);
  } else if (s_settings.min_indicator == IND_BLOCK) {
    graphics_context_set_fill_color(ctx, MINUTE_ACTIVE);
    graphics_fill_radial(ctx, minute_rect, GOvalScaleModeFitCircle, min_w,
                         min_pos, min_pos + TRIG_MAX_ANGLE / 60);
  }

  // Retro mode: a 2px background-color separator at every unit, slicing
  // both the active fill and the inactive track into discrete blocks that
  // fill in as time passes. Drawn under the regular tick marks.
  if (s_settings.hour_indicator == IND_RETRO ||
      s_settings.hour_indicator == IND_RETRO_INV) {
    graphics_context_set_stroke_width(ctx, 2);
    graphics_context_set_stroke_color(ctx, BG_COLOR);
    for (int h = 0; h < (s_settings.twelve_hour ? 12 : 24); h++) {
      int32_t ang = prv_day_pos(h * 60) % TRIG_MAX_ANGLE;
      graphics_draw_line(
          ctx,
          GPoint(center.x + sin_lookup(ang) * hour_outer / TRIG_MAX_RATIO,
                 center.y - cos_lookup(ang) * hour_outer / TRIG_MAX_RATIO),
          GPoint(center.x + sin_lookup(ang) * (hour_outer - hour_w + 1) / TRIG_MAX_RATIO,
                 center.y - cos_lookup(ang) * (hour_outer - hour_w + 1) / TRIG_MAX_RATIO));
    }
  }
  if (s_settings.min_indicator == IND_RETRO ||
      s_settings.min_indicator == IND_RETRO_INV) {
    graphics_context_set_stroke_width(ctx, 2);
    graphics_context_set_stroke_color(ctx, BG_COLOR);
    for (int i = 0; i < 60; i++) {
      int32_t ang = TRIG_MAX_ANGLE * i / 60;
      graphics_draw_line(
          ctx,
          GPoint(center.x + sin_lookup(ang) * min_outer / TRIG_MAX_RATIO,
                 center.y - cos_lookup(ang) * min_outer / TRIG_MAX_RATIO),
          GPoint(center.x + sin_lookup(ang) * (min_outer - min_w + 1) / TRIG_MAX_RATIO,
                 center.y - cos_lookup(ang) * (min_outer - min_w + 1) / TRIG_MAX_RATIO));
    }
  }

  // Hour ticks on the day band, one per hour: major on even hours (20px,
  // spanning the band), minor on odd (10px, rising from the band's inner
  // edge toward the middle of the watch).
  // The current hour's tick is white for the whole hour; the rest stay in
  // the red family — soft light red until passed, then the track-background
  // red so they read as cutouts in the fill — measured against the
  // day-progress edge.
  graphics_context_set_stroke_width(ctx, s_settings.hour_tick_width);
  int32_t day_angle =
      TRIG_MAX_ANGLE * (day_minutes % DAY_SPAN_MIN) / DAY_SPAN_MIN;
  int32_t hour_pass_delta = 3 * TRIG_MAX_ANGLE / (2 * 314 * (hour_outer - hour_w / 2) / 100);
  if (s_settings.hour_ind_below) {
    prv_draw_hour_shape(ctx, center, day_pos, hour_outer, hour_w, t);
  }
  // 24h dial: majors on even hours; 12h dial: majors at 12, 3, 6, and 9
  int hour_tick_count = s_settings.twelve_hour ? 12 : 24;
  for (int h = 0; s_settings.hour_ticks && h < hour_tick_count; h++) {
    bool major = s_settings.twelve_hour ? h % 3 == 0 : h % 2 == 0;
    if (major ? s_settings.hour_major_off : s_settings.hour_minor_off) {
      continue;
    }
    int32_t from_midnight = TRIG_MAX_ANGLE * h * 60 / DAY_SPAN_MIN;
    int32_t screen_angle = (DAY_DIAL_ANCHOR + from_midnight) %
                           TRIG_MAX_ANGLE;
    // Majors span the band; minors anchor per the tick-position setting
    // (0 inner, 1 outer, 2 center)
    int16_t inner_edge = hour_outer - hour_w + 1;
    int16_t r_out, r_in;
    if (major) {
      r_out = hour_outer;
      r_in = inner_edge;
    } else {
      int16_t len = hour_w / 2;
      if (s_settings.hour_tick_pos == 1) {
        r_out = hour_outer;
        r_in = hour_outer - len;
      } else if (s_settings.hour_tick_pos == 2) {
        int16_t mid = hour_outer - hour_w / 2;
        r_out = mid + len / 2;
        r_in = mid - len / 2;
      } else {
        r_in = inner_edge;
        r_out = inner_edge + len;
      }
    }
    GPoint outer = GPoint(center.x + sin_lookup(screen_angle) * r_out / TRIG_MAX_RATIO,
                          center.y - cos_lookup(screen_angle) * r_out / TRIG_MAX_RATIO);
    GPoint inner = GPoint(center.x + sin_lookup(screen_angle) * r_in / TRIG_MAX_RATIO,
                          center.y - cos_lookup(screen_angle) * r_in / TRIG_MAX_RATIO);
    bool passed =
        (s_settings.hour_indicator == IND_BAR &&
         day_angle >= from_midnight + hour_pass_delta) ||
        (s_settings.hour_indicator == IND_BAR_INV &&
         from_midnight >= day_angle + hour_pass_delta);
    // In retro mode the block separators already provide the cutout in the
    // fill, so passed ticks keep the tick color and stay visible over them
    int now_h = s_settings.twelve_hour ? t->tm_hour % 12 : t->tm_hour;
    GColor tick_color = (now_h == h)
        ? GColorWhite
        : (passed ? HOUR_INACTIVE : HOUR_TICK);
    graphics_context_set_stroke_color(ctx, tick_color);
    graphics_draw_line(ctx, outer, inner);
  }

  // Current-hour badge: white disc sized to the band, sitting on the hour's
  // tick, holding the hour numeral in black — a "you are here" for the
  // unfamiliar 24-hour dial. With the circle indicator selected, the badge
  // toggle instead controls the numeral inside that circle (drawn later).
  if (s_settings.show_badge && s_settings.hour_indicator != IND_CIRCLE) {
    bool hour_inv = s_settings.hour_indicator == IND_BAR_INV ||
                    s_settings.hour_indicator == IND_RETRO_INV;
    int32_t badge_angle =
        prv_badge_angle(day_pos, prv_day_pos(t->tm_hour * 60),
                        s_settings.hour_badge_pos, prv_band_disc_r(hour_w),
                        hour_outer - hour_w / 2, hour_inv) %
        TRIG_MAX_ANGLE;
    int16_t badge_r = hour_outer - hour_w / 2;  // centered in the band
    // Round the polar conversion instead of truncating — truncation always
    // shrinks toward the dial center, dragging the disc onto the daylight arc
    int32_t bx = sin_lookup(badge_angle) * badge_r;
    int32_t by = cos_lookup(badge_angle) * badge_r;
    GPoint badge = GPoint(
        center.x + (bx + (bx >= 0 ? TRIG_MAX_RATIO : -TRIG_MAX_RATIO) / 2) / TRIG_MAX_RATIO,
        center.y - (by + (by >= 0 ? TRIG_MAX_RATIO : -TRIG_MAX_RATIO) / 2) / TRIG_MAX_RATIO);
    char badge_buf[3];
    int badge_hour = s_settings.hour24 ? t->tm_hour : t->tm_hour % 12;
    if (!s_settings.hour24 && badge_hour == 0) {
      badge_hour = 12;
    }
    snprintf(badge_buf, sizeof(badge_buf), "%d", badge_hour);
    prv_draw_circle_num(ctx, badge, prv_band_disc_r(hour_w),
                        ARGB(hour_badge_argb), ARGB(hour_badge_text_argb),
                        badge_buf);
  }

  // Night arc graded by twilight stage, sunset around to sunrise just inside
  // the day band. Each stage's span nests inside the previous, so painting
  // light-to-dark leaves bands: light blue at the dusk/dawn ends, deepening
  // through nautical and astronomical to dark blue across the deep of night.
  if (s_settings.show_sun_arc) {
  static const float twilight_cos_zenith[] = {
    -0.01454f,  // sunrise/sunset, 90.833 deg
    -0.10453f,  // civil, 96 deg
    -0.20791f,  // nautical, 102 deg
    -0.30902f,  // astronomical, 108 deg
  };
  static const uint8_t twilight_argb[] = {
    GColorPictonBlueARGB8, GColorBlueMoonARGB8,
    GColorDukeBlueARGB8, GColorOxfordBlueARGB8,
  };
  GRect night_rect = GRect(center.x - night_outer, center.y - night_outer,
                           2 * night_outer + 1, 2 * night_outer + 1);
  for (unsigned s = 0; s < ARRAY_LENGTH(twilight_cos_zenith); s++) {
    int32_t dawn_min, dusk_min;
    prv_sun_times(t, twilight_cos_zenith[s], &dawn_min, &dusk_min);
    int32_t len = (dawn_min - dusk_min + 1440) % 1440;
    graphics_context_set_fill_color(ctx, (GColor){.argb = twilight_argb[s]});
    prv_fill_day_arc(ctx, night_rect, s_settings.sun_arc_width, dusk_min,
                     len, t->tm_hour * 60 + t->tm_min);
  }

  // Daylight arc: solid orange from sunrise around to sunset. Together with
  // the graded night arc this rings the full dial.
  int32_t rise_min, set_min;
  prv_sun_times(t, -0.01454f, &rise_min, &set_min);
  int32_t day_len = (set_min - rise_min + 1440) % 1440;
  graphics_context_set_fill_color(ctx, GColorOrange);
  prv_fill_day_arc(ctx, night_rect, s_settings.sun_arc_width, rise_min,
                   day_len, t->tm_hour * 60 + t->tm_min);
  }

  // Solid inner disc for the text area; disc_r is whatever the ring stack
  // left over inside the innermost element.
  graphics_context_set_fill_color(ctx, CENTER_BG);
  graphics_fill_circle(ctx, center, disc_r);

  // Rain probability as a mountain-range silhouette: peaks at the hour
  // positions (up to 20px at 100%), linearly interpolated between adjacent
  // hours so contiguous rain forms a ridge instead of valleying to zero.
  // Hours from now through +12 only — the trailing half of the dial
  // belongs to the step bars; 0% draws nothing.
  if (s_settings.show_rain && s_rain_valid) {
    // rises inward from just outside the center disc
    int16_t rain_base = disc_r + gap - 1;
    const int kSteps = 10;  // interpolation steps per hour segment
    graphics_context_set_stroke_width(ctx, 2);
    graphics_context_set_stroke_color(ctx, RAIN_COLOR);
    graphics_context_set_fill_color(ctx, RAIN_COLOR);
    for (int h = 0; h < 24; h++) {
      int next = (h + 1) % 24;
      int fwd_h = s_settings.twelve_hour ? 6 : 12;
      int16_t l0 = ((h - t->tm_hour + 24) % 24 <= fwd_h)
                       ? (s_rain[h] * 20) / 100 : 0;
      int16_t l1 = ((next - t->tm_hour + 24) % 24 <= fwd_h)
                       ? (s_rain[next] * 20) / 100 : 0;
      if (l0 == 0 && l1 == 0) {
        continue;
      }
      for (int s = 0; s < kSteps; s++) {
        // Edges ramp over half an hour: a mountain rises starting at the
        // half-hour before its first peak and dies out at the half-hour
        // after its last; interior segments interpolate peak-to-peak.
        int16_t hgt;
        if (l0 == 0 && l1 > 0) {
          hgt = (s <= kSteps / 2)
                    ? 0 : (int16_t)(l1 * (s - kSteps / 2) * 2 / kSteps);
        } else if (l1 == 0 && l0 > 0) {
          hgt = (s >= kSteps / 2)
                    ? 0 : (int16_t)(l0 * (kSteps / 2 - s) * 2 / kSteps);
        } else {
          hgt = (l0 * (kSteps - s) + l1 * s) / kSteps;
        }
        if (hgt < 1) {
          continue;
        }
        int span_h = s_settings.twelve_hour ? 12 : 24;
        int32_t ang = (DAY_DIAL_ANCHOR +
                       TRIG_MAX_ANGLE / (span_h * kSteps) *
                           ((h % span_h) * kSteps + s)) %
                      TRIG_MAX_ANGLE;
        graphics_draw_line(
            ctx,
            GPoint(center.x + sin_lookup(ang) * rain_base / TRIG_MAX_RATIO,
                   center.y - cos_lookup(ang) * rain_base / TRIG_MAX_RATIO),
            GPoint(center.x + sin_lookup(ang) * (rain_base - hgt) / TRIG_MAX_RATIO,
                   center.y - cos_lookup(ang) * (rain_base - hgt) / TRIG_MAX_RATIO));
      }
      // round the peak at the hour tip
      if (l0 >= 3) {
        int32_t ang0 = prv_day_pos(h * 60) % TRIG_MAX_ANGLE;
        graphics_fill_circle(
            ctx,
            GPoint(center.x + sin_lookup(ang0) * (rain_base - l0) / TRIG_MAX_RATIO,
                   center.y - cos_lookup(ang0) * (rain_base - l0) / TRIG_MAX_RATIO),
            1);
      }
    }
  }

  // Step bars: the past 12 hours in 10-minute increments, in the same band
  // as the rain ridge but on the trailing side of "now". A full 20px bar is
  // the daily target spread over an 18-hour waking day: target / 108 steps
  // per increment.
  if (s_settings.show_steps) {
    int16_t steps_base = disc_r + gap - 1;
    int32_t full = s_settings.step_target / 108;
    if (full < 1) {
      full = 1;
    }
    int32_t now_slot = (t->tm_hour * 60 + t->tm_min) / 10;
    graphics_context_set_stroke_width(ctx, 2);
    graphics_context_set_stroke_color(ctx, STEP_COLOR);
    for (int slot = 0; slot < 144; slot++) {
      int back = (now_slot - slot + 144) % 144;
      if (back == 0 || back > (s_settings.twelve_hour ? 36 : 72)) {
        continue;  // only the trailing half-dial of hours
      }
      int32_t hgt = s_steps_day[slot] * 20 / full;
      if (hgt < 1) {
        continue;
      }
      if (hgt > 20) {
        hgt = 20;
      }
      int32_t ang = prv_day_pos(slot * 10) % TRIG_MAX_ANGLE;
      graphics_draw_line(
          ctx,
          GPoint(center.x + sin_lookup(ang) * steps_base / TRIG_MAX_RATIO,
                 center.y - cos_lookup(ang) * steps_base / TRIG_MAX_RATIO),
          GPoint(center.x + sin_lookup(ang) * (steps_base - hgt) / TRIG_MAX_RATIO,
                 center.y - cos_lookup(ang) * (steps_base - hgt) / TRIG_MAX_RATIO));
    }
  }

  // Schedule icons pointing at their configured hours, glyphs configurable.
  // On the half-day dial, events more than 9 hours away are hidden — their
  // position would be ambiguous.
  int32_t sched_now = t->tm_hour * 60 + t->tm_min;
  for (int s = 0; !s_settings.sched_off && s < s_settings.sched_count; s++) {
    if (s_settings.twelve_hour) {
      int32_t fwd = ((s_settings.sched_min[s] - sched_now) % 1440 + 1440) %
                    1440;
      int32_t dist = fwd > 720 ? 1440 - fwd : fwd;
      if (dist > 540) {
        continue;
      }
    }
    prv_draw_glyph(ctx,
                   prv_draw_icon_pointer(ctx, center, s_settings.sched_min[s],
                                         hour_outer, hour_w),
                   s_settings.sched_icon[s]);
  }

  // Digital time. Full mode draws two runs so the hour can take its own
  // color while the minutes stay white, centered as a single unit; the
  // single-unit modes draw one run (hour keeps the hour color, minutes and
  // seconds use the text color).
  GRect probe = GRect(0, 0, bounds.size.w, 70);
  if (s_settings.time_style != 1) {
    int16_t time_y_off;
    int fidx = s_settings.time_font_sz == 0 ? 2 : s_settings.time_font_sz - 1;
    GFont time_font = prv_time_font(fidx, &time_y_off);
    int16_t time_y = bounds.size.h / 2 + time_y_off;
    char hour_buf[4];
    strftime(hour_buf, sizeof(hour_buf), s_settings.hour24 ? "%H" : "%l", t);
    char *hour_str = hour_buf[0] == ' ' ? hour_buf + 1 : hour_buf;
    char min_buf[8];
    strftime(min_buf, sizeof(min_buf),
             s_settings.time_style == 0 ? ":%M"
             : s_settings.time_style == 3 ? "%M" : "%S", t);
    if (s_settings.time_style == 0 || s_settings.time_style == 2) {
      GSize hour_size = graphics_text_layout_get_content_size(
          hour_str, time_font, probe, GTextOverflowModeWordWrap,
          GTextAlignmentLeft);
      GSize min_size = s_settings.time_style == 0
          ? graphics_text_layout_get_content_size(
                min_buf, time_font, probe, GTextOverflowModeWordWrap,
                GTextAlignmentLeft)
          : (GSize){0, 0};
      int16_t time_x = center.x - (hour_size.w + min_size.w) / 2;
      graphics_context_set_text_color(ctx, ARGB(hour_text_argb));
      graphics_draw_text(ctx, hour_str, time_font,
                         GRect(time_x, time_y, hour_size.w + 2, 70),
                         GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
      if (s_settings.time_style == 0) {
        graphics_context_set_text_color(ctx, CENTER_FG);
        graphics_draw_text(ctx, min_buf, time_font,
                           GRect(time_x + hour_size.w, time_y,
                                 min_size.w + 2, 70),
                           GTextOverflowModeWordWrap, GTextAlignmentLeft,
                           NULL);
      }
    } else {  // minutes only / seconds only
      graphics_context_set_text_color(ctx, CENTER_FG);
      graphics_draw_text(ctx, min_buf, time_font,
                         GRect(0, time_y, bounds.size.w, 70),
                         GTextOverflowModeWordWrap, GTextAlignmentCenter,
                         NULL);
    }
  }

  // Weather line: current temp, condition icon, low/high — measured and
  // centered as one group, on whichever text line(s) select the weather
  // complication (slot 0 = top, slot 1 = bottom)
  for (int wslot = 0; wslot < 2; wslot++) {
    uint8_t comp = wslot == 0 ? s_settings.top_comp : s_settings.bottom_comp;
    uint8_t dpos = wslot == 0 ? s_settings.top_data_pos
                              : s_settings.bottom_data_pos;
    if (!prv_slot_weather(comp) || dpos != 0) {  // edge panels draw later
      continue;
    }
    char cur_buf[8], lh_buf[12];
    snprintf(cur_buf, sizeof(cur_buf), "%d", s_temp_cur);
    snprintf(lh_buf, sizeof(lh_buf), "%d/%d", s_temp_low, s_temp_high);
    GFont temp_font = fonts_get_system_font(FONT_KEY_GOTHIC_18);
    GSize cur_size = graphics_text_layout_get_content_size(
        cur_buf, temp_font, probe, GTextOverflowModeWordWrap,
        GTextAlignmentLeft);
    GSize lh_size = graphics_text_layout_get_content_size(
        lh_buf, temp_font, probe, GTextOverflowModeWordWrap,
        GTextAlignmentLeft);
    // group: cur + 4px gap + 16px icon + 4px gap + low/high. Nudged +1px
    // (eyeballed against the clock), seated vertically midway between the
    // noon pin and the clock (top) or mirrored below the date line (bottom),
    // keeping its usual offset from the text-line frame when the lines tuck
    // inward with the clock hidden.
    int16_t group_w = cur_size.w + 4 + 16 + 4 + lh_size.w;
    int16_t left = center.x - group_w / 2 + 1;
    int16_t text_y = wslot == 0 ? prv_top_line_y(bounds.size.h) + 4
                                : prv_bottom_line_y(bounds.size.h) + 2;
    graphics_context_set_text_color(ctx, CENTER_FG);
    graphics_draw_text(ctx, cur_buf, temp_font,
                       GRect(left, text_y, cur_size.w + 2, 28),
                       GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
    graphics_draw_text(ctx, lh_buf, temp_font,
                       GRect(left + cur_size.w + 24, text_y, lh_size.w + 2, 28),
                       GTextOverflowModeWordWrap, GTextAlignmentLeft, NULL);
    int16_t wx = left + cur_size.w + 12;  // icon center
    int16_t wy = text_y + 11;
    prv_draw_weather_icon(ctx, GPoint(wx, wy), CENTER_FG);
  }

  // Minute ticks on top of the progress fill, hanging inward from the outer
  // edge of the band: major at 12/3/6/9 (20px), minor at the other 5-minute
  // marks (10px), extra-minor every minute between (3px).
  // The tick at the current minute is red; the rest are light gray until
  // the progress edge passes 3px beyond them, dark gray after — so they
  // read against both fill and background without shouting.
  int32_t minute_angle = TRIG_MAX_ANGLE * t->tm_min / 60;
  // 3px of arc at the band's center radius, in trig-angle units
  int32_t pass_delta = 3 * TRIG_MAX_ANGLE / (2 * 314 * (min_outer - min_w / 2) / 100);
  // The icon glyph helpers drop the stroke width to 1; restore it
  graphics_context_set_stroke_width(ctx, s_settings.min_tick_width);
  if (s_settings.min_ind_below) {
    prv_draw_min_shape(ctx, center, min_pos, min_outer, min_w, t);
  }
  for (int i = 0; s_settings.min_ticks && i < 60; i++) {
    bool off = i % 15 == 0 ? s_settings.min_major_off
               : (i % 5 == 0 ? s_settings.min_minor_off
                             : s_settings.min_minute_off);
    if (off) {
      continue;
    }
    int32_t tick_angle = TRIG_MAX_ANGLE * i / 60;
    // Majors span the band; minors and extra-minors anchor per the
    // tick-position setting (0 outer, 1 inner, 2 center)
    int16_t m_inner_edge = min_outer - min_w + 1;
    int16_t r_out, r_in;
    if (i % 15 == 0) {  // major
      r_out = min_outer;
      r_in = m_inner_edge;
    } else {
      int16_t len = (i % 5 != 0) ? 3 : min_w / 2;
      if (s_settings.min_tick_pos == 1) {
        r_in = m_inner_edge;
        r_out = m_inner_edge + len;
      } else if (s_settings.min_tick_pos == 2) {
        int16_t mid = min_outer - min_w / 2;
        r_out = mid + len / 2;
        r_in = mid - len / 2;
      } else {
        r_out = min_outer;
        r_in = min_outer - len;
      }
    }
    GPoint outer = GPoint(center.x + sin_lookup(tick_angle) * r_out / TRIG_MAX_RATIO,
                          center.y - cos_lookup(tick_angle) * r_out / TRIG_MAX_RATIO);
    GPoint inner = GPoint(center.x + sin_lookup(tick_angle) * r_in / TRIG_MAX_RATIO,
                          center.y - cos_lookup(tick_angle) * r_in / TRIG_MAX_RATIO);
    bool passed =
        (s_settings.min_indicator == IND_BAR &&
         minute_angle >= tick_angle + pass_delta) ||
        (s_settings.min_indicator == IND_BAR_INV &&
         tick_angle >= minute_angle + pass_delta);
    GColor tick_color = (t->tm_min == i)
        ? HOUR_ACTIVE
        : (passed ? MINUTE_INACTIVE : MINUTE_TICK);
    graphics_context_set_stroke_color(ctx, tick_color);
    graphics_draw_line(ctx, outer, inner);
  }

  // Hand/diamond/circle indicators draw above the ticks so the current
  // minute's tick can't stripe through them (it shares their exact angle).
  // Each track's badge toggle controls the numeral in its circle indicator.
  if (!s_settings.hour_ind_below) {
    prv_draw_hour_shape(ctx, center, day_pos, hour_outer, hour_w, t);
  }
  if (!s_settings.min_ind_below) {
    prv_draw_min_shape(ctx, center, min_pos, min_outer, min_w, t);
  }

  // Standalone minute badge (non-circle indicators). In the first few
  // minutes it snaps to the 00 position and is deferred to draw above the
  // top marker (below) so the minute number stays legible over the
  // triangle; otherwise it draws here, under the marker.
  bool min_badge_show =
      s_settings.min_badge && s_settings.min_indicator != IND_CIRCLE;
  bool badge_snap_top = min_badge_show && t->tm_min <= 3;
  bool badge_above_marker = badge_snap_top && s_settings.top_marker;
  if (min_badge_show && !badge_above_marker) {
    prv_draw_min_badge(ctx, center, min_outer, min_w, t, badge_snap_top);
  }

  // Orientation marker: inverted triangle at the top of the minute track,
  // dive-bezel style. Reaches half the track depth, with an arced cap
  // following the track edge 2px proud of it.
  if (s_settings.top_marker) {
    GColor mark = (GColor) {.argb = s_settings.top_marker_argb};
    GPathInfo info = {
      .num_points = 3,
      .points = (GPoint[]) {{-6, -min_outer}, {6, -min_outer},
                            {0, -(min_outer - min_w / 2)}},
    };
    graphics_context_set_fill_color(ctx, mark);
    GPath *p = gpath_create(&info);
    gpath_move_to(p, center);
    gpath_draw_filled(ctx, p);
    gpath_destroy(p);
    // arced cap: 2px above the track edge, curved to match it
    int32_t half = 6 * TRIG_MAX_ANGLE / (2 * 314 * min_outer / 100);
    GRect cap_rect = GRect(center.x - (min_outer + 2), center.y - (min_outer + 2),
                           2 * (min_outer + 2) + 1, 2 * (min_outer + 2) + 1);
    graphics_fill_radial(ctx, cap_rect, GOvalScaleModeFitCircle, 4,
                         TRIG_MAX_ANGLE - half, TRIG_MAX_ANGLE + half);
  }

  // The 00-03 minute badge sits above the top marker so its number reads
  // over the triangle
  if (badge_above_marker) {
    prv_draw_min_badge(ctx, center, min_outer, min_w, t, true);
  }

  // Arched edge panels for relocated data lines, drawn last so they sit
  // on top of the outer track they hug. Position, smart move, and colors
  // were all resolved into each run at measure time; lower-half panels
  // flip so their glyphs read upright.
  for (int k = 0; k < 4; k++) {
    if (panels[k].home >= 0) {
      prv_draw_data_panel(ctx, center, panel_outer, panels[k].run,
                          panels[k].flip);
    }
  }
}

static void prv_update_time(struct tm *tick_time) {
  prv_update_lines(tick_time);
}

static void prv_tick_handler(struct tm *tick_time, TimeUnits units_changed) {
  prv_update_time(tick_time);
  // With the seconds clock the handler fires every second; only do the
  // minute-cadence work when the minute actually rolled over
  if ((units_changed & MINUTE_UNIT) && tick_time->tm_min % 5 == 0) {
    prv_refresh_steps();
  }
  layer_mark_dirty(s_outline_layer);
}

// Seconds-only mode needs a second-cadence tick; everything else is fine
// redrawing once a minute
static void prv_subscribe_ticks(void) {
  tick_timer_service_subscribe(
      s_settings.time_style == 4 ? SECOND_UNIT : MINUTE_UNIT,
      prv_tick_handler);
}

static void prv_window_load(Window *window) {
  Layer *window_layer = window_get_root_layer(window);
  GRect bounds = layer_get_bounds(window_layer);

  s_outline_layer = layer_create(bounds);
  layer_set_update_proc(s_outline_layer, prv_outline_update_proc);
  layer_add_child(window_layer, s_outline_layer);

  s_month_layer = text_layer_create(
      GRect(0, prv_top_line_y(bounds.size.h), bounds.size.w, 28));
  text_layer_set_background_color(s_month_layer, GColorClear);
  text_layer_set_text_color(s_month_layer, CENTER_FG);
  text_layer_set_font(s_month_layer,
                      fonts_get_system_font(FONT_KEY_GOTHIC_24));
  text_layer_set_text_alignment(s_month_layer, GTextAlignmentCenter);
  layer_add_child(window_layer, text_layer_get_layer(s_month_layer));

  s_date_layer = text_layer_create(
      GRect(0, prv_bottom_line_y(bounds.size.h), bounds.size.w, 28));
  text_layer_set_background_color(s_date_layer, GColorClear);
  text_layer_set_text_color(s_date_layer, CENTER_FG);
  text_layer_set_font(s_date_layer,
                      fonts_get_system_font(FONT_KEY_GOTHIC_24));
  text_layer_set_text_alignment(s_date_layer, GTextAlignmentCenter);
  layer_add_child(window_layer, text_layer_get_layer(s_date_layer));

  time_t now = time(NULL);
  prv_update_time(localtime(&now));
}

static void prv_window_unload(Window *window) {
  layer_destroy(s_outline_layer);
  text_layer_destroy(s_month_layer);
  text_layer_destroy(s_date_layer);
}

static void prv_apply_settings(void) {
  GRect bounds = GRectZero;
  if (s_window) {
    window_set_background_color(s_window, BG_COLOR);
    bounds = layer_get_bounds(window_get_root_layer(s_window));
  }
  if (s_month_layer) {
    text_layer_set_text_color(s_month_layer, CENTER_FG);
    layer_set_frame(text_layer_get_layer(s_month_layer),
                    GRect(0, prv_top_line_y(bounds.size.h), bounds.size.w, 28));
  }
  if (s_date_layer) {
    text_layer_set_text_color(s_date_layer, CENTER_FG);
    layer_set_frame(text_layer_get_layer(s_date_layer),
                    GRect(0, prv_bottom_line_y(bounds.size.h), bounds.size.w,
                          28));
  }
  if (s_outline_layer) {
    layer_mark_dirty(s_outline_layer);
  }
  prv_subscribe_ticks();
}

static void prv_inbox_received(DictionaryIterator *iter, void *context) {
  Tuple *tp;
  if ((tp = dict_find(iter, MESSAGE_KEY_BackgroundColor))) {
    s_settings.bg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_CenterColor))) {
    s_settings.center_bg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TextColor))) {
    s_settings.center_fg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourActiveColor))) {
    s_settings.hour_active_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourInactiveColor))) {
    s_settings.hour_inactive_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTickColor))) {
    s_settings.hour_tick_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteActiveColor))) {
    s_settings.min_active_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteInactiveColor))) {
    s_settings.min_inactive_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTickColor))) {
    s_settings.min_tick_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourSmooth))) {
    s_settings.hour_smooth = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_PinColor))) {
    s_settings.pin_bg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_PinIconColor))) {
    s_settings.pin_fg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTicks))) {
    s_settings.hour_ticks = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTicks))) {
    s_settings.min_ticks = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteWidth))) {
    int32_t v = tp->value->int32;
    s_settings.min_width = v < 5 ? 5 : (v > 40 ? 40 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourWidth))) {
    int32_t v = tp->value->int32;
    s_settings.hour_width = v < 5 ? 5 : (v > 40 ? 40 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_ShowTemp))) {
    s_settings.show_temp = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_ShowRain))) {
    s_settings.show_rain = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_StepTarget))) {
    int32_t v = tp->value->int32;
    s_settings.step_target = v < 1000 ? 1000 : (v > 50000 ? 50000 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_ShowSteps))) {
    s_settings.show_steps = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_RainColor))) {
    s_settings.rain_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_StepColor))) {
    s_settings.step_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_NoonTop))) {
    s_settings.noon_top = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TopComp))) {
    s_settings.top_comp = tp->value->int32 % 5;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_BottomComp))) {
    s_settings.bottom_comp = tp->value->int32 % 5;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_LeftComp))) {
    s_settings.left_comp = tp->value->int32 % 5;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_RightComp))) {
    s_settings.right_comp = tp->value->int32 % 5;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_LeftDataPos))) {
    s_settings.left_data_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_RightDataPos))) {
    s_settings.right_data_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_LeftDataSmart))) {
    s_settings.left_data_smart_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_RightDataSmart))) {
    s_settings.right_data_smart_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DataBgColor))) {
    s_settings.data_bg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DataBorderColor))) {
    s_settings.data_border_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DataTextColor))) {
    s_settings.data_text_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DataActiveBgColor))) {
    s_settings.data_act_bg_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DataActiveBorderColor))) {
    s_settings.data_act_border_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DataActiveTextColor))) {
    s_settings.data_act_text_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_ShowTime))) {
    // 1 full, 2 hour only, 3 minutes only, 4 seconds only, 0 hidden — the
    // wire values keep the old toggle's truthiness (0 hid, 1 showed)
    int32_t v = tp->value->int32;
    s_settings.time_style = v == 0 ? 1 : (v >= 2 && v <= 4 ? v : 0);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TimeFontSize))) {
    int32_t v = tp->value->int32;
    s_settings.time_font_sz = (v < 0 || v > 4 ? 2 : v) + 1;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TopDataPos))) {
    s_settings.top_data_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_BottomDataPos))) {
    s_settings.bottom_data_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TopDataSmart))) {
    s_settings.top_data_smart_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_BottomDataSmart))) {
    s_settings.bottom_data_smart_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TrackSwap))) {
    s_settings.track_swap = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_SunArcPos))) {
    s_settings.sun_arc_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TopMarker))) {
    s_settings.top_marker = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteIndicator))) {
    s_settings.min_indicator = tp->value->int32 % 9;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourIndicator))) {
    s_settings.hour_indicator = tp->value->int32 % 9;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteBadge))) {
    s_settings.min_badge = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_UseSchedule))) {
    s_settings.sched_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TopMarkerColor))) {
    s_settings.top_marker_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTrackType))) {
    s_settings.hour_track_type = tp->value->int32 % 5;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTrackType))) {
    s_settings.min_track_type = tp->value->int32 % 5;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTickPos))) {
    s_settings.hour_tick_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTickPos))) {
    s_settings.min_tick_pos = tp->value->int32 % 3;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTickWidth))) {
    int32_t v = tp->value->int32;
    s_settings.hour_tick_width = v < 1 ? 1 : (v > 5 ? 5 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTickWidth))) {
    int32_t v = tp->value->int32;
    s_settings.min_tick_width = v < 1 ? 1 : (v > 5 ? 5 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_GapAmount))) {
    int32_t v = tp->value->int32;
    s_settings.gap = v < 0 ? 0 : (v > 5 ? 5 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTextColor))) {
    s_settings.hour_text_argb = GColorFromHEX(tp->value->int32).argb;
  }
  // Weather payload from the phone-side JS (not persisted with settings)
  if ((tp = dict_find(iter, MESSAGE_KEY_TempCurrent))) {
    s_temp_cur = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TempHigh))) {
    s_temp_high = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TempLow))) {
    s_temp_low = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TempCondition))) {
    s_temp_cond = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_RainProb))) {
    if (tp->length >= 24) {
      // single byte-array tuple, as the JS weather fetch sends it
      memcpy(s_rain, tp->value->data, 24);
    } else {
      // Clay expands the array into 24 int tuples at sequential key ids
      for (int i = 0; i < 24; i++) {
        Tuple *ti = dict_find(iter, MESSAGE_KEY_RainProb + i);
        if (ti) {
          s_rain[i] = ti->value->int32;
        }
      }
    }
    s_rain_valid = true;
  }
  {
    time_t lines_now = time(NULL);
    prv_update_lines(localtime(&lines_now));
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_Hour24))) {
    s_settings.hour24 = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_ShowBadge))) {
    s_settings.show_badge = tp->value->int32 != 0;
  }
  // Legacy per-slot keys, still sent by the phone Clay page (fixed 4 slots)
  if ((tp = dict_find(iter, MESSAGE_KEY_WakeTime))) {
    s_settings.sched_min[0] = prv_parse_time_min(tp->value->cstring);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_LunchTime))) {
    s_settings.sched_min[1] = prv_parse_time_min(tp->value->cstring);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DinnerTime))) {
    s_settings.sched_min[2] = prv_parse_time_min(tp->value->cstring);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_BedTime))) {
    s_settings.sched_min[3] = prv_parse_time_min(tp->value->cstring);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_Latitude))) {
    s_settings.lat_deg = prv_parse_coord(tp->value->cstring);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_Longitude))) {
    s_settings.lon_deg = prv_parse_coord(tp->value->cstring);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_ShowSunArc))) {
    s_settings.show_sun_arc = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_SunArcWidth))) {
    int32_t v = tp->value->int32;
    s_settings.sun_arc_width = v < 3 ? 3 : (v > 10 ? 10 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTrackWidth))) {
    int32_t v = tp->value->int32;
    s_settings.hour_track_line_w = v < 1 ? 1 : (v > 10 ? 10 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTrackWidth))) {
    int32_t v = tp->value->int32;
    s_settings.min_track_line_w = v < 1 ? 1 : (v > 10 ? 10 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_InvertPins))) {
    s_settings.invert_pins = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourCornerRadius))) {
    int32_t v = tp->value->int32;
    s_settings.hour_corner_r = v < 0 ? 0 : (v > 15 ? 15 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteCornerRadius))) {
    int32_t v = tp->value->int32;
    s_settings.min_corner_r = v < 0 ? 0 : (v > 15 ? 15 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTrailLength))) {
    int32_t v = tp->value->int32;
    s_settings.hour_trail_len = v < 0 ? 0 : (v > 400 ? 400 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTrailLength))) {
    int32_t v = tp->value->int32;
    s_settings.min_trail_len = v < 0 ? 0 : (v > 400 ? 400 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTrailWidth))) {
    int32_t v = tp->value->int32;
    s_settings.hour_trail_w = v < 1 ? 1 : (v > 30 ? 30 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTrailWidth))) {
    int32_t v = tp->value->int32;
    s_settings.min_trail_w = v < 1 ? 1 : (v > 30 ? 30 : v);
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourTrailTaper))) {
    s_settings.hour_trail_taper = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteTrailTaper))) {
    s_settings.min_trail_taper = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourMajorTicks))) {
    s_settings.hour_major_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourMinorTicks))) {
    s_settings.hour_minor_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteMajorTicks))) {
    s_settings.min_major_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteMinorTicks))) {
    s_settings.min_minor_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteMinuteTicks))) {
    s_settings.min_minute_off = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourIndicatorAbove))) {
    s_settings.hour_ind_below = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteIndicatorAbove))) {
    s_settings.min_ind_below = tp->value->int32 == 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_TwelveHourDial))) {
    s_settings.twelve_hour = tp->value->int32 != 0;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourBadgePos))) {
    s_settings.hour_badge_pos = tp->value->int32 % 4;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteBadgePos))) {
    s_settings.min_badge_pos = tp->value->int32 % 4;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourBadgeColor))) {
    s_settings.hour_badge_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_HourBadgeTextColor))) {
    s_settings.hour_badge_text_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteBadgeColor))) {
    s_settings.min_badge_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_MinuteBadgeTextColor))) {
    s_settings.min_badge_text_argb = GColorFromHEX(tp->value->int32).argb;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_WakeIcon))) {
    s_settings.sched_icon[0] = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_LunchIcon))) {
    s_settings.sched_icon[1] = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_DinnerIcon))) {
    s_settings.sched_icon[2] = tp->value->int32;
  }
  if ((tp = dict_find(iter, MESSAGE_KEY_BedIcon))) {
    s_settings.sched_icon[3] = tp->value->int32;
  }
  // The desktop page sends the whole (variable-length) schedule at once
  if ((tp = dict_find(iter, MESSAGE_KEY_Schedule))) {
    prv_parse_schedule(tp->value->cstring);
  }
  APP_LOG(APP_LOG_LEVEL_INFO,
          "settings received: show_temp=%d cur=%d hi=%d lo=%d width=%d/%d",
          s_settings.show_temp, s_temp_cur, s_temp_high, s_temp_low,
          s_settings.min_width, s_settings.hour_width);
  persist_write_data(SETTINGS_PERSIST_KEY, &s_settings, sizeof(s_settings));
  prv_apply_settings();
}

static void prv_init(void) {
  prv_default_settings();
  if (persist_exists(SETTINGS_PERSIST_KEY)) {
    persist_read_data(SETTINGS_PERSIST_KEY, &s_settings, sizeof(s_settings));
    // step_target landed in a former padding byte; old blobs feed it zero
    if (s_settings.step_target < 1000) {
      s_settings.step_target = 10000;
    }
    // same trap for the colors: valid GColor argb always has alpha bits set
    if ((s_settings.rain_argb & 0xC0) != 0xC0) {
      s_settings.rain_argb = GColorPictonBlueARGB8;
    }
    if ((s_settings.step_argb & 0xC0) != 0xC0) {
      s_settings.step_argb = GColorRedARGB8;
    }
    if ((s_settings.top_marker_argb & 0xC0) != 0xC0) {
      s_settings.top_marker_argb = GColorLightGrayARGB8;
    }
    if (s_settings.gap > 5) {
      s_settings.gap = 2;
    }
    if ((s_settings.hour_text_argb & 0xC0) != 0xC0) {
      s_settings.hour_text_argb = GColorOrangeARGB8;
    }
    // tick widths are appended fields; old blobs leave them 0 (out of range)
    if (s_settings.hour_tick_width < 1 || s_settings.hour_tick_width > 5) {
      s_settings.hour_tick_width = 3;
    }
    if (s_settings.min_tick_width < 1 || s_settings.min_tick_width > 5) {
      s_settings.min_tick_width = 3;
    }
    // sun_arc_width is an appended field; old blobs leave it 0 (out of range)
    if (s_settings.sun_arc_width < 3 || s_settings.sun_arc_width > 10) {
      s_settings.sun_arc_width = 6;
    }
    // track line widths are appended fields too
    if (s_settings.hour_track_line_w < 1 || s_settings.hour_track_line_w > 10) {
      s_settings.hour_track_line_w = 3;
    }
    if (s_settings.min_track_line_w < 1 || s_settings.min_track_line_w > 10) {
      s_settings.min_track_line_w = 3;
    }
    if (s_settings.hour_badge_pos > 3) { s_settings.hour_badge_pos = 0; }
    if (s_settings.min_badge_pos > 3) { s_settings.min_badge_pos = 0; }
    if ((s_settings.hour_badge_argb & 0xC0) != 0xC0) {
      s_settings.hour_badge_argb = GColorWhiteARGB8;
    }
    if ((s_settings.hour_badge_text_argb & 0xC0) != 0xC0) {
      s_settings.hour_badge_text_argb = GColorBlackARGB8;
    }
    if ((s_settings.min_badge_argb & 0xC0) != 0xC0) {
      s_settings.min_badge_argb = GColorOrangeARGB8;
    }
    if ((s_settings.min_badge_text_argb & 0xC0) != 0xC0) {
      s_settings.min_badge_text_argb = GColorBlackARGB8;
    }
    if (s_settings.hour_corner_r > 15) { s_settings.hour_corner_r = 0; }
    if (s_settings.min_corner_r > 15) { s_settings.min_corner_r = 0; }
    if (s_settings.hour_trail_len > 400) { s_settings.hour_trail_len = 0; }
    if (s_settings.min_trail_len > 400) { s_settings.min_trail_len = 0; }
    if (s_settings.hour_trail_w < 1 || s_settings.hour_trail_w > 30) {
      s_settings.hour_trail_w = 8;
    }
    if (s_settings.min_trail_w < 1 || s_settings.min_trail_w > 30) {
      s_settings.min_trail_w = 8;
    }
    // appended fields; 0 means the blob predates them (full clock, normal)
    if (s_settings.time_style > 4) { s_settings.time_style = 0; }
    if (s_settings.time_font_sz > 5) { s_settings.time_font_sz = 0; }
    if (s_settings.hour_track_type > 4) { s_settings.hour_track_type = 0; }
    if (s_settings.min_track_type > 4) { s_settings.min_track_type = 0; }
    if (s_settings.top_data_pos > 2) { s_settings.top_data_pos = 0; }
    if (s_settings.bottom_data_pos > 2) { s_settings.bottom_data_pos = 0; }
    if (s_settings.sun_arc_pos > 2) { s_settings.sun_arc_pos = 0; }
    if (s_settings.left_comp > 4) { s_settings.left_comp = 4; }
    if (s_settings.right_comp > 4) { s_settings.right_comp = 4; }
    if (s_settings.left_data_pos > 2) { s_settings.left_data_pos = 0; }
    if (s_settings.right_data_pos > 2) { s_settings.right_data_pos = 0; }
    // Shared data-panel colors: bg / act-bg default black, the rest white
    uint8_t *data_white[] = { &s_settings.data_border_argb,
                              &s_settings.data_text_argb,
                              &s_settings.data_act_border_argb,
                              &s_settings.data_act_text_argb };
    for (unsigned i = 0; i < ARRAY_LENGTH(data_white); i++) {
      if ((*data_white[i] & 0xC0) != 0xC0) {
        *data_white[i] = GColorWhiteARGB8;
      }
    }
    if ((s_settings.data_bg_argb & 0xC0) != 0xC0) {
      s_settings.data_bg_argb = GColorBlackARGB8;
    }
    if ((s_settings.data_act_bg_argb & 0xC0) != 0xC0) {
      s_settings.data_act_bg_argb = GColorBlackARGB8;
    }
  }
  app_message_register_inbox_received(prv_inbox_received);
  // The full settings dict is ~95 tuples (~1.2KB with the schedule and
  // coordinate strings, after the left/right data panels) — an undersized
  // inbox silently drops the whole message while small payloads like
  // weather still arrive
  app_message_open(3072, 64);

  s_window = window_create();
  window_set_background_color(s_window, BG_COLOR);
  window_set_window_handlers(s_window, (WindowHandlers) {
    .load = prv_window_load,
    .unload = prv_window_unload,
  });
  window_stack_push(s_window, true);

  prv_refresh_steps();
  s_time_font_56 = fonts_load_custom_font(
      resource_get_handle(RESOURCE_ID_FONT_OPENSANS_BOLD_56));
  prv_subscribe_ticks();
}

static void prv_deinit(void) {
  tick_timer_service_unsubscribe();
  fonts_unload_custom_font(s_time_font_56);
  window_destroy(s_window);
}

int main(void) {
  prv_init();
  app_event_loop();
  prv_deinit();
}
