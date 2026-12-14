#include "displayapp/screens/GamesMenu.h"
#include "displayapp/DisplayApp.h"
#include "displayapp/Apps.h"

using namespace Pinetime::Applications::Screens;

namespace {
  GamesMenu* instance = nullptr;

  void EventCb(lv_obj_t* obj, lv_event_t event) {
    if (event == LV_EVENT_CLICKED && instance != nullptr) {
      instance->OnButton(obj);
    }
  }

  lv_obj_t* MakeButton(const char* text, int y, lv_color_t color) {
    lv_obj_t* btn = lv_btn_create(lv_scr_act(), nullptr);
    lv_obj_set_size(btn, 200, 56);
    lv_obj_set_pos(btn, 20, y);
    lv_obj_set_style_local_bg_color(btn, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, color);
    lv_obj_set_style_local_radius(btn, LV_BTN_PART_MAIN, LV_STATE_DEFAULT, 16);
    lv_obj_set_event_cb(btn, EventCb);
    lv_obj_t* label = lv_label_create(btn, nullptr);
    lv_label_set_text(label, text);
    return btn;
  }
}

GamesMenu::GamesMenu(DisplayApp* app) : app {app} {
  instance = this;

  lv_obj_t* title = lv_label_create(lv_scr_act(), nullptr);
  lv_obj_set_style_local_text_color(title, LV_LABEL_PART_MAIN, LV_STATE_DEFAULT, LV_COLOR_WHITE);
  lv_label_set_text(title, "Apps");
  lv_obj_set_pos(title, 100, 6);

  snakeBtn = MakeButton("Snake", 36, lv_color_make(0, 140, 60));
  tetrisBtn = MakeButton("Tetris", 100, lv_color_make(60, 80, 200));
  calcBtn = MakeButton("Calculator", 164, lv_color_make(200, 110, 20));
}

GamesMenu::~GamesMenu() {
  instance = nullptr;
  lv_obj_clean(lv_scr_act());
}

void GamesMenu::OnButton(lv_obj_t* obj) {
  if (obj == snakeBtn) {
    app->StartApp(Apps::Snake, DisplayApp::FullRefreshDirections::Up);
  } else if (obj == tetrisBtn) {
    app->StartApp(Apps::Tetris, DisplayApp::FullRefreshDirections::Up);
  } else if (obj == calcBtn) {
    app->StartApp(Apps::Calculator, DisplayApp::FullRefreshDirections::Up);
  }
}
