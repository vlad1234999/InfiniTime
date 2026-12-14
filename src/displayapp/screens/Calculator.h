#pragma once

#include <cstdint>
#include <lvgl/lvgl.h>
#include "displayapp/screens/Screen.h"

namespace Pinetime {
  namespace Applications {
    namespace Screens {
      class Calculator : public Screen {
      public:
        Calculator();
        ~Calculator() override;

        void OnButton(const char* text);

      private:
        void Reset();
        void Show();
        void PressDigit(char d);
        void PressDot();
        void PressOperator(char op);
        void PressEquals();
        void Backspace();
        void Negate();
        void Percent();
        void SetEntryFromValue(float v);
        float Apply(float a, float b, char op);

        char entry[24];
        float acc = 0.0f;
        char pendingOp = 0;
        bool fresh = true; // next digit starts a new number
        bool error = false;

        lv_obj_t* display = nullptr;
        lv_obj_t* matrix = nullptr;
      };
    }
  }
}
