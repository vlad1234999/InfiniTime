#include "displayapp/screens/Calculator.h"
#include <cstring>

using namespace Pinetime::Applications::Screens;

namespace {
  Calculator* instance = nullptr;

  const char* map[] = {"C", "<", "%", "/", "\n",
                       "7", "8", "9", "*", "\n",
                       "4", "5", "6", "-", "\n",
                       "1", "2", "3", "+", "\n",
                       "+/-", "0", ".", "=", ""};

  void EventCb(lv_obj_t* obj, lv_event_t event) {
    if (event == LV_EVENT_VALUE_CHANGED && instance != nullptr) {
      const char* text = lv_btnmatrix_get_active_btn_text(obj);
      if (text != nullptr) {
        instance->OnButton(text);
      }
    }
  }

  float ParseEntry(const char* s) {
    bool neg = false;
    const char* p = s;
    if (*p == '-') {
      neg = true;
      ++p;
    }
    float ip = 0.0f;
    while (*p >= '0' && *p <= '9') {
      ip = ip * 10.0f + static_cast<float>(*p - '0');
      ++p;
    }
    float frac = 0.0f;
    float scale = 1.0f;
    if (*p == '.') {
      ++p;
      while (*p >= '0' && *p <= '9') {
        frac = frac * 10.0f + static_cast<float>(*p - '0');
        scale *= 10.0f;
        ++p;
      }
    }
    float v = ip + frac / scale;
    return neg ? -v : v;
  }

  // Float printf is often disabled in newlib-nano, so format by hand.
  // Returns false if the value is out of range or not a number.
  bool FormatValue(float v, char* out) {
    if (v != v || v > 9999999.0f || v < -9999999.0f) {
      return false;
    }
    bool neg = v < 0.0f;
    if (neg) {
      v = -v;
    }
    int32_t ip = static_cast<int32_t>(v);
    float frac = v - static_cast<float>(ip);

    int digits = 1;
    for (int32_t t = ip; t >= 10; t /= 10) {
      digits++;
    }
    int decimals = (ip == 0) ? 6 : (7 - digits);
    if (decimals < 0) {
      decimals = 0;
    }
    if (decimals > 6) {
      decimals = 6;
    }
    int32_t scale = 1;
    for (int i = 0; i < decimals; ++i) {
      scale *= 10;
    }
    int32_t fp = static_cast<int32_t>(frac * static_cast<float>(scale) + 0.5f);
    if (fp >= scale) {
      ip++;
      fp -= scale;
    }

    int pos = 0;
    if (neg && (ip != 0 || fp != 0)) {
      out[pos++] = '-';
    }
    char tmp[12];
    int n = 0;
    if (ip == 0) {
      tmp[n++] = '0';
    }
    while (ip > 0) {
      tmp[n++] = static_cast<char>('0' + ip % 10);
      ip /= 10;
    }
    while (n > 0) {
      out[pos++] = tmp[--n];
    }
    if (fp > 0 && decimals > 0) {
      char fr[8];
      for (int i = decimals - 1; i >= 0; --i) {
        fr[i] = static_cast<char>('0' + fp % 10);
        fp /= 10;
      }
      int end = decimals;
      while (end > 0 && fr[end - 1] == '0') {
        --end;
      }
      if (end > 0) {
        out[pos++] = '.';
        for (int i = 0; i < end; ++i) {
          out[pos++] = fr[i];
        }
      }
    }
    out[pos] = '\0';
    return true;
  }
}

Calculator::Calculator() {
  instance = this;

  display = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(display, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_label_set_long_mode(display, LV_LABEL_LONG_CROP);
  lv_label_set_align(display, LV_LABEL_ALIGN_RIGHT);
  lv_obj_set_width(display, 224);
  lv_obj_set_pos(display, 8, 14);

  matrix = lv_btnmatrix_create(lv_scr_act(), nullptr);
  lv_btnmatrix_set_map(matrix, map);
  lv_obj_set_size(matrix, 240, 190);
  lv_obj_set_pos(matrix, 0, 50);
  lv_obj_set_style_local_bg_opa(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, LV_OPA_TRANSP);
  lv_obj_set_style_local_border_width(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, 0);
  lv_obj_set_style_local_pad_top(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, 0);
  lv_obj_set_style_local_pad_bottom(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, 0);
  lv_obj_set_style_local_pad_left(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, 0);
  lv_obj_set_style_local_pad_right(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, 0);
  lv_obj_set_style_local_pad_inner(matrix, LV_BTNMATRIX_PART_BG, LV_STATE_DEFAULT, 4);
  lv_obj_set_style_local_bg_color(matrix, LV_BTNMATRIX_PART_BTN, LV_STATE_DEFAULT, lv_color_make(50, 52, 64));
  lv_obj_set_style_local_bg_color(matrix, LV_BTNMATRIX_PART_BTN, LV_STATE_PRESSED, lv_color_make(110, 115, 150));
  lv_obj_set_style_local_text_color(matrix, LV_BTNMATRIX_PART_BTN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_obj_set_style_local_radius(matrix, LV_BTNMATRIX_PART_BTN, LV_STATE_DEFAULT, 8);
  lv_obj_set_event_cb(matrix, EventCb);

  Reset();
  Show();
}

Calculator::~Calculator() {
  instance = nullptr;
  lv_obj_clean(lv_scr_act());
}

void Calculator::Reset() {
  entry[0] = '0';
  entry[1] = '\0';
  acc = 0.0f;
  pendingOp = 0;
  fresh = true;
  error = false;
}

void Calculator::Show() {
  lv_label_set_text(display, entry);
}

void Calculator::OnButton(const char* text) {
  if (error) {
    Reset();
  }
  char c = text[0];
  if (c >= '0' && c <= '9' && text[1] == '\0') {
    PressDigit(c);
  } else if (strcmp(text, ".") == 0) {
    PressDot();
  } else if (strcmp(text, "C") == 0) {
    Reset();
  } else if (strcmp(text, "<") == 0) {
    Backspace();
  } else if (strcmp(text, "+/-") == 0) {
    Negate();
  } else if (strcmp(text, "%") == 0) {
    Percent();
  } else if (strcmp(text, "=") == 0) {
    PressEquals();
  } else if (text[1] == '\0' && (c == '+' || c == '-' || c == '*' || c == '/')) {
    PressOperator(c);
  }
  Show();
}

void Calculator::PressDigit(char d) {
  if (fresh) {
    entry[0] = '0';
    entry[1] = '\0';
    fresh = false;
  }
  size_t len = strlen(entry);
  if (len >= 11) {
    return;
  }
  if (strcmp(entry, "0") == 0) {
    entry[0] = d;
  } else if (strcmp(entry, "-0") == 0) {
    entry[1] = d;
  } else {
    entry[len] = d;
    entry[len + 1] = '\0';
  }
}

void Calculator::PressDot() {
  if (fresh) {
    entry[0] = '0';
    entry[1] = '\0';
    fresh = false;
  }
  if (strchr(entry, '.') != nullptr) {
    return;
  }
  size_t len = strlen(entry);
  if (len >= 11) {
    return;
  }
  entry[len] = '.';
  entry[len + 1] = '\0';
}

float Calculator::Apply(float a, float b, char op) {
  switch (op) {
    case '+':
      return a + b;
    case '-':
      return a - b;
    case '*':
      return a * b;
    case '/':
      if (b == 0.0f) {
        error = true;
        strcpy(entry, "Error");
        return 0.0f;
      }
      return a / b;
    default:
      return b;
  }
}

void Calculator::SetEntryFromValue(float v) {
  if (!FormatValue(v, entry)) {
    error = true;
    strcpy(entry, "Error");
  }
}

void Calculator::PressOperator(char op) {
  float cur = ParseEntry(entry);
  if (pendingOp != 0 && !fresh) {
    acc = Apply(acc, cur, pendingOp);
    if (error) {
      return;
    }
    SetEntryFromValue(acc);
    if (error) {
      return;
    }
  } else {
    acc = cur;
  }
  pendingOp = op;
  fresh = true;
}

void Calculator::PressEquals() {
  if (pendingOp == 0) {
    return;
  }
  float cur = ParseEntry(entry);
  float res = Apply(acc, cur, pendingOp);
  if (error) {
    return;
  }
  pendingOp = 0;
  SetEntryFromValue(res);
  fresh = true;
}

void Calculator::Backspace() {
  if (fresh) {
    return;
  }
  size_t len = strlen(entry);
  if (len <= 1 || (len == 2 && entry[0] == '-')) {
    entry[0] = '0';
    entry[1] = '\0';
  } else {
    entry[len - 1] = '\0';
  }
}

void Calculator::Negate() {
  if (strcmp(entry, "0") == 0) {
    return;
  }
  size_t len = strlen(entry);
  if (entry[0] == '-') {
    memmove(entry, entry + 1, len);
  } else if (len < 20) {
    memmove(entry + 1, entry, len + 1);
    entry[0] = '-';
  }
}

void Calculator::Percent() {
  SetEntryFromValue(ParseEntry(entry) / 100.0f);
  fresh = true;
}
