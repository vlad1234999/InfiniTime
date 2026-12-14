#pragma once

#include <cstdint>
#include <lvgl/lvgl.h>
#include "displayapp/screens/Screen.h"
#include "displayapp/TouchEvents.h"

namespace Pinetime {
  namespace Applications {
    namespace Screens {
      class Tetris : public Screen {
      public:
        Tetris();
        ~Tetris() override;

        bool OnTouchEvent(TouchEvents event) override;

        void Tick();
        void Draw(const lv_area_t* clip);

      private:
        static constexpr int Cols = 10;
        static constexpr int Rows = 20;
        static constexpr int Cell = 11;
        static constexpr int BoardX = 8;
        static constexpr int BoardY = 10;
        static constexpr int TickMs = 50;

        void Reset();
        void Spawn();
        bool Fits(const int8_t c[4][2], int ox, int oy) const;
        bool TryMove(int dx, int dy);
        void Rotate();
        void HardDrop();
        void LockPiece();
        void ClearLines();
        uint8_t NextFromBag();
        uint32_t DropInterval() const;
        void GameOver();
        void UpdateTexts();

        uint8_t board[Rows][Cols];
        int8_t cells[4][2];
        uint8_t pieceType = 0;
        uint8_t pieceSize = 3;
        uint8_t nextType = 0;
        int px = 0;
        int py = 0;
        uint8_t bag[7];
        uint8_t bagIndex = 7;
        int score = 0;
        int lines = 0;
        int level = 0;
        uint32_t dropTimer = 0;
        bool over = false;

        lv_obj_t* canvasObj = nullptr;
        lv_obj_t* infoLabel = nullptr;
        lv_obj_t* messageLabel = nullptr;
        lv_task_t* task = nullptr;
      };
    }
  }
}
