#include "displayapp/screens/Tetris.h"

using namespace Pinetime::Applications::Screens;

namespace {
  Tetris* instance = nullptr;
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

  struct PieceDef {
    uint8_t size;
    int8_t c[4][2];
  };

  // I, O, T, S, Z, J, L. Cells are rotated inside a size x size box.
  constexpr PieceDef Pieces[7] = {
    {4, {{0, 1}, {1, 1}, {2, 1}, {3, 1}}},
    {2, {{0, 0}, {1, 0}, {0, 1}, {1, 1}}},
    {3, {{1, 0}, {0, 1}, {1, 1}, {2, 1}}},
    {3, {{1, 0}, {2, 0}, {0, 1}, {1, 1}}},
    {3, {{0, 0}, {1, 0}, {1, 1}, {2, 1}}},
    {3, {{0, 0}, {0, 1}, {1, 1}, {2, 1}}},
    {3, {{2, 0}, {0, 1}, {1, 1}, {2, 1}}},
  };

  lv_color_t ColorOf(uint8_t idx) {
    switch (idx) {
      case 1:
        return lv_color_make(0, 220, 230);
      case 2:
        return lv_color_make(240, 220, 0);
      case 3:
        return lv_color_make(170, 60, 220);
      case 4:
        return lv_color_make(60, 210, 60);
      case 5:
        return lv_color_make(230, 50, 50);
      case 6:
        return lv_color_make(60, 90, 240);
      default:
        return lv_color_make(240, 140, 20);
    }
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
    static_cast<Tetris*>(t->user_data)->Tick();
  }
}

Tetris::Tetris() {
  instance = this;

  canvasObj = lv_obj_create(lv_scr_act(), nullptr);
  lv_obj_set_size(canvasObj, 240, 240);
  lv_obj_set_pos(canvasObj, 0, 0);
  lv_obj_set_design_cb(canvasObj, DrawCb);

  infoLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(infoLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_obj_set_pos(infoLabel, 128, 110);

  messageLabel = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(messageLabel, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_label_set_long_mode(messageLabel, LV_LABEL_LONG_BREAK);
  lv_label_set_align(messageLabel, LV_LABEL_ALIGN_CENTER);
  lv_obj_set_width(messageLabel, Cols * Cell);
  lv_obj_set_pos(messageLabel, BoardX, 80);

  Reset();
  task = lv_task_create(TaskCb, TickMs, LV_TASK_PRIO_MID, this);
}

Tetris::~Tetris() {
  instance = nullptr;
  lv_task_del(task);
  lv_obj_clean(lv_scr_act());
}

void Tetris::Reset() {
  for (int y = 0; y < Rows; ++y) {
    for (int x = 0; x < Cols; ++x) {
      board[y][x] = 0;
    }
  }
  score = 0;
  lines = 0;
  level = 0;
  over = false;
  bagIndex = 7;
  nextType = NextFromBag();
  lv_obj_set_hidden(messageLabel, true);
  Spawn();
  UpdateTexts();
  lv_obj_invalidate(canvasObj);
}

uint8_t Tetris::NextFromBag() {
  if (bagIndex >= 7) {
    for (uint8_t i = 0; i < 7; ++i) {
      bag[i] = i;
    }
    for (int i = 6; i > 0; --i) {
      int j = static_cast<int>(Rand() % static_cast<uint32_t>(i + 1));
      uint8_t t = bag[i];
      bag[i] = bag[j];
      bag[j] = t;
    }
    bagIndex = 0;
  }
  return bag[bagIndex++];
}

void Tetris::Spawn() {
  pieceType = nextType;
  nextType = NextFromBag();
  const PieceDef& d = Pieces[pieceType];
  pieceSize = d.size;
  for (int i = 0; i < 4; ++i) {
    cells[i][0] = d.c[i][0];
    cells[i][1] = d.c[i][1];
  }
  px = (Cols - pieceSize) / 2;
  py = 0;
  dropTimer = 0;
  if (!Fits(cells, px, py)) {
    GameOver();
  }
}

bool Tetris::Fits(const int8_t c[4][2], int ox, int oy) const {
  for (int i = 0; i < 4; ++i) {
    int x = ox + c[i][0];
    int y = oy + c[i][1];
    if (x < 0 || x >= Cols || y >= Rows) {
      return false;
    }
    if (y >= 0 && board[y][x] != 0) {
      return false;
    }
  }
  return true;
}

bool Tetris::TryMove(int dx, int dy) {
  if (Fits(cells, px + dx, py + dy)) {
    px += dx;
    py += dy;
    lv_obj_invalidate(canvasObj);
    return true;
  }
  return false;
}

void Tetris::Rotate() {
  if (pieceType == 1) { // O piece
    return;
  }
  int8_t rot[4][2];
  for (int i = 0; i < 4; ++i) {
    rot[i][0] = static_cast<int8_t>(pieceSize - 1 - cells[i][1]);
    rot[i][1] = cells[i][0];
  }
  static const int8_t kicks[5] = {0, -1, 1, -2, 2};
  for (int k = 0; k < 5; ++k) {
    if (Fits(rot, px + kicks[k], py)) {
      for (int i = 0; i < 4; ++i) {
        cells[i][0] = rot[i][0];
        cells[i][1] = rot[i][1];
      }
      px += kicks[k];
      lv_obj_invalidate(canvasObj);
      return;
    }
  }
}

void Tetris::HardDrop() {
  int n = 0;
  while (Fits(cells, px, py + 1)) {
    py++;
    n++;
  }
  score += 2 * n;
  LockPiece();
}

void Tetris::LockPiece() {
  for (int i = 0; i < 4; ++i) {
    int x = px + cells[i][0];
    int y = py + cells[i][1];
    if (y >= 0 && y < Rows && x >= 0 && x < Cols) {
      board[y][x] = static_cast<uint8_t>(pieceType + 1);
    }
  }
  ClearLines();
  Spawn();
  UpdateTexts();
  lv_obj_invalidate(canvasObj);
}

void Tetris::ClearLines() {
  int cleared = 0;
  int y = Rows - 1;
  while (y >= 0) {
    bool full = true;
    for (int x = 0; x < Cols; ++x) {
      if (board[y][x] == 0) {
        full = false;
        break;
      }
    }
    if (full) {
      for (int yy = y; yy > 0; --yy) {
        for (int x = 0; x < Cols; ++x) {
          board[yy][x] = board[yy - 1][x];
        }
      }
      for (int x = 0; x < Cols; ++x) {
        board[0][x] = 0;
      }
      cleared++;
      // same row index is checked again: rows above shifted down
    } else {
      --y;
    }
  }
  static const int points[5] = {0, 100, 300, 500, 800};
  score += points[cleared] * (level + 1);
  lines += cleared;
  level = lines / 10;
}

uint32_t Tetris::DropInterval() const {
  int v = 600 - level * 50;
  return static_cast<uint32_t>(v < 100 ? 100 : v);
}

void Tetris::Tick() {
  if (over) {
    return;
  }
  dropTimer += TickMs;
  if (dropTimer >= DropInterval()) {
    dropTimer = 0;
    if (!TryMove(0, 1)) {
      LockPiece();
    }
  }
}

void Tetris::GameOver() {
  over = true;
  lv_label_set_text_fmt(messageLabel, "Game over\n%d\n\nTap to\nrestart", score);
  lv_obj_set_hidden(messageLabel, false);
  lv_obj_invalidate(canvasObj);
}

void Tetris::UpdateTexts() {
  lv_label_set_text_fmt(infoLabel, "Score\n%d\nLines %d\nLevel %d", score, lines, level + 1);
}

bool Tetris::OnTouchEvent(TouchEvents event) {
  if (over) {
    if (event == TouchEvents::Tap) {
      Reset();
      return true;
    }
    // Swipe right leaves the game when it is over
    return event != TouchEvents::SwipeRight;
  }
  switch (event) {
    case TouchEvents::SwipeLeft:
      TryMove(-1, 0);
      return true;
    case TouchEvents::SwipeRight:
      TryMove(1, 0);
      return true;
    case TouchEvents::SwipeUp:
    case TouchEvents::Tap:
      Rotate();
      return true;
    case TouchEvents::SwipeDown:
      HardDrop();
      return true;
    default:
      return true;
  }
}

void Tetris::Draw(const lv_area_t* clip) {
  Fill(clip, 0, 0, 240, 240, LV_COLOR_BLACK, 0);

  // Board frame and background
  Fill(clip, BoardX - 2, BoardY - 2, Cols * Cell + 4, Rows * Cell + 4, lv_color_make(80, 80, 90), 0);
  Fill(clip, BoardX, BoardY, Cols * Cell, Rows * Cell, lv_color_make(18, 18, 24), 0);

  // Locked blocks
  for (int y = 0; y < Rows; ++y) {
    for (int x = 0; x < Cols; ++x) {
      if (board[y][x] != 0) {
        Fill(clip, BoardX + x * Cell, BoardY + y * Cell, Cell - 1, Cell - 1, ColorOf(board[y][x]), 2);
      }
    }
  }

  if (!over) {
    // Ghost piece
    int gy = py;
    while (Fits(cells, px, gy + 1)) {
      gy++;
    }
    if (gy != py) {
      for (int i = 0; i < 4; ++i) {
        int x = px + cells[i][0];
        int y = gy + cells[i][1];
        if (y >= 0) {
          Fill(clip, BoardX + x * Cell, BoardY + y * Cell, Cell - 1, Cell - 1, lv_color_make(56, 56, 66), 2);
        }
      }
    }
    // Current piece
    for (int i = 0; i < 4; ++i) {
      int x = px + cells[i][0];
      int y = py + cells[i][1];
      if (y >= 0) {
        Fill(clip, BoardX + x * Cell, BoardY + y * Cell, Cell - 1, Cell - 1, ColorOf(static_cast<uint8_t>(pieceType + 1)), 2);
      }
    }
  }

  // Next piece preview
  Fill(clip, 130, 30, 4 * Cell + 12, 3 * Cell + 12, lv_color_make(18, 18, 24), 0);
  const PieceDef& n = Pieces[nextType];
  for (int i = 0; i < 4; ++i) {
    Fill(clip, 136 + n.c[i][0] * Cell, 36 + n.c[i][1] * Cell, Cell - 1, Cell - 1, ColorOf(static_cast<uint8_t>(nextType + 1)), 2);
  }
}
