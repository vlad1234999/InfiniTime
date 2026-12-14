#pragma once

#include <cstdint>
#include <lvgl/lvgl.h>
#include "displayapp/screens/Screen.h"
#include "displayapp/TouchEvents.h"

namespace Pinetime {
  namespace Applications {
    namespace Screens {
      class Snake : public Screen {
      public:
        Snake();
        ~Snake() override;

        bool OnTouchEvent(TouchEvents event) override;

        void Tick();
        void Draw(const lv_area_t* clip);

      private:
        static constexpr int Cols = 16;
        static constexpr int Rows = 14;
        static constexpr int Cell = 15;
        static constexpr int OffsetY = 30;

        enum class Dir : uint8_t { Up = 0, Right = 1, Down = 2, Left = 3 };
        struct Pos {
          int8_t x;
          int8_t y;
        };

        void Reset();
        void Turn(Dir d);
        void PlaceFood();
        bool OnSnake(int x, int y, int ignoreTail) const;
        void GameOver();
        void UpdateScore();

        Pos body[Cols * Rows];
        int len = 0;
        Pos food {0, 0};
        Dir dir = Dir::Right;
        Dir nextDir = Dir::Right;
        int score = 0;
        bool dead = false;

        lv_obj_t* board = nullptr;
        lv_obj_t* scoreLabel = nullptr;
        lv_obj_t* messageLabel = nullptr;
        lv_task_t* task = nullptr;
      };
    }
  }
}
