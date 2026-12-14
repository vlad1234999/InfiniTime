#pragma once

#include <lvgl/lvgl.h>
#include "displayapp/screens/Screen.h"

namespace Pinetime {
  namespace Applications {
    class DisplayApp;

    namespace Screens {
      class GamesMenu : public Screen {
      public:
        explicit GamesMenu(DisplayApp* app);
        ~GamesMenu() override;

        void OnButton(lv_obj_t* obj);

      private:
        DisplayApp* app;
        lv_obj_t* snakeBtn = nullptr;
        lv_obj_t* tetrisBtn = nullptr;
        lv_obj_t* calcBtn = nullptr;
      };
    }
  }
}
