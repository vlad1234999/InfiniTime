#include "displayapp/screens/Snake.h"

using namespace Pinetime::Applications::Screens;

namespace {
  Snake* instance = nullptr;
  uint32_t rngState = 0;

  uint32_t Rand() {
    if (rngState == 0) {
      rngState = lv_tick_get() | 1u;
    }
    rngState ^= rngState << 13;
    rngState ^= rngState >> 17;
    rngState ^= rngState << 5;
    return rngState;
  }

  void Fill(const lv_area_t* clip, int x, int y, int w, int h, lv_color_t color, int radius) {
    lv_area_t a;
    a.x1 = static_cast<lv_coord_t>(x);
    a.y1 = static_cast<lv_coord_t>(y);
    a.x2 = static_cast<lv_coord_t>(x + w - 1);
    a.y2 = static_cast<lv_coord_t>(y + h - 1);
    lv_draw_rect_dsc_t d;
    lv_draw_rect_dsc_init(&d);
    d.bg_color = color;
    d.bg_opa = LV_OPA_COVER;
    d.border_width = 0;
    d.radius = static_cast<lv_coord_t>(radius);
    lv_draw_rect(&a, clip, &d);
  }

  lv_design_res_t DrawCb(lv_obj_t*, const lv_area_t* clip, lv_design_mode_t mode) {
    if (mode == LV_DESIGN_COVER_CHK) {
      return LV_DESIGN_RES_NOT_COVER;
    }
    if (mode == LV_DESIGN_DRAW_MAIN && instance != nullptr) {
      instance->Draw(clip);
    }
    return LV_DESIGN_RES_OK;
  }

  void TaskCb(lv_task_t* t) {
    static_cast<Snake*>(t->user_data)->Tick();
  }
}

Snake::Snake() {
  instance = this;

  board = lv_obj_create(lv_scr_act(), nullptr);
  lv_obj_set_size(board, 240, 240);
  lv_obj_set_pos(board, 0, 0);
  lv_obj_set_design_cb(board, DrawCb);

  scoreLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(scoreLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_obj_set_pos(scoreLabel, 8, 4);

  messageLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(messageLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_label_set_long_mode(messageLabel, LV_LABEL_LONG_BREAK);
  lv_label_set_align(messageLabel, LV_LABEL_ALIGN_CENTER);
  lv_obj_set_width(messageLabel, 240);
  lv_obj_set_pos(messageLabel, 0, 90);

  Reset();
  task = lv_task_create(TaskCb, 150, LV_TASK_PRIO_MID, this);
}

Snake::~Snake() {
  instance = nullptr;
  lv_task_del(task);
  lv_obj_clean(lv_scr_act());
}

void Snake::Reset() {
  len = 3;
  body[0].x = Cols / 2;
  body[0].y = Rows / 2;
  body[1].x = Cols / 2 - 1;
  body[1].y = Rows / 2;
  body[2].x = Cols / 2 - 2;
  body[2].y = Rows / 2;
  dir = Dir::Right;
  nextDir = Dir::Right;
  score = 0;
  dead = false;
  PlaceFood();
  lv_obj_set_hidden(messageLabel, true);
  if (task != nullptr) {
    lv_task_set_period(task, 150);
  }
  UpdateScore();
  lv_obj_invalidate(board);
}

void Snake::PlaceFood() {
  for (int tries = 0; tries < 200; ++tries) {
    int x = static_cast<int>(Rand() % Cols);
    int y = static_cast<int>(Rand() % Rows);
    if (!OnSnake(x, y, 0)) {
      food.x = static_cast<int8_t>(x);
      food.y = static_cast<int8_t>(y);
      return;
    }
  }
  for (int y = 0; y < Rows; ++y) {
    for (int x = 0; x < Cols; ++x) {
      if (!OnSnake(x, y, 0)) {
        food.x = static_cast<int8_t>(x);
        food.y = static_cast<int8_t>(y);
        return;
      }
    }
  }
}

bool Snake::OnSnake(int x, int y, int ignoreTail) const {
  for (int i = 0; i < len - ignoreTail; ++i) {
    if (body[i].x == x && body[i].y == y) {
      return true;
    }
  }
  return false;
}

void Snake::Turn(Dir d) {
  // Cannot reverse into itself
  if (static_cast<int>(d) == (static_cast<int>(dir) + 2) % 4) {
    return;
  }
  nextDir = d;
}

void Snake::Tick() {
  if (dead) {
    return;
  }
  dir = nextDir;

  int nx = body[0].x;
  int ny = body[0].y;
  switch (dir) {
    case Dir::Up:
      ny--;
      break;
    case Dir::Right:
      nx++;
      break;
    case Dir::Down:
      ny++;
      break;
    case Dir::Left:
      nx--;
      break;
  }

  if (nx < 0 || nx >= Cols || ny < 0 || ny >= Rows) {
    GameOver();
    return;
  }

  bool eat = (nx == food.x && ny == food.y);
  if (OnSnake(nx, ny, eat ? 0 : 1)) {
    GameOver();
    return;
  }

  if (eat) {
    len++;
  }
  for (int i = len - 1; i > 0; --i) {
    body[i] = body[i - 1];
  }
  body[0].x = static_cast<int8_t>(nx);
  body[0].y = static_cast<int8_t>(ny);

  if (eat) {
    score += 10;
    if (len >= Cols * Rows) {
      GameOver();
      return;
    }
    PlaceFood();
    UpdateScore();
    int period = 150 - (score / 10) * 3;
    lv_task_set_period(task, period < 70 ? 70 : period);
  }
  lv_obj_invalidate(board);
}

void Snake::GameOver() {
  dead = true;
  lv_label_set_text_fmt(messageLabel, "Game over\nScore: %d\n\nTap to restart", score);
  lv_obj_set_hidden(messageLabel, false);
  lv_obj_invalidate(board);
}

void Snake::UpdateScore() {
  lv_label_set_text_fmt(scoreLabel, "Snake   Score: %d", score);
}

bool Snake::OnTouchEvent(TouchEvents event) {
  if (dead) {
    if (event == TouchEvents::Tap) {
      Reset();
      return true;
    }
    // Swipe right leaves the game when it is over
    return event != TouchEvents::SwipeRight;
  }
  switch (event) {
    case TouchEvents::SwipeUp:
      Turn(Dir::Up);
      return true;
    case TouchEvents::SwipeDown:
      Turn(Dir::Down);
      return true;
    case TouchEvents::SwipeLeft:
      Turn(Dir::Left);
      return true;
    case TouchEvents::SwipeRight:
      Turn(Dir::Right);
      return true;
    default:
      return true;
  }
}

void Snake::Draw(const lv_area_t* clip) {
  Fill(clip, 0, 0, 240, 240, LV_COLOR_BLACK, 0);
  Fill(clip, 0, OffsetY, Cols * Cell, Rows * Cell, lv_color_make(24, 28, 24), 0);

  Fill(clip, food.x * Cell + 2, OffsetY + food.y * Cell + 2, Cell - 4, Cell - 4, lv_color_make(230, 40, 40), (Cell - 4) / 2);

  for (int i = len - 1; i >= 0; --i) {
    lv_color_t c = (i == 0) ? lv_color_make(120, 255, 90) : lv_color_make(0, 180, 60);
    Fill(clip, body[i].x * Cell + 1, OffsetY + body[i].y * Cell + 1, Cell - 2, Cell - 2, c, 3);
  }
}
