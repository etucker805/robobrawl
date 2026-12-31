#pragma once

#include "button_app/roles/button.hpp"

#include <cstdint>

// GUI for the Pi Touch Display 2 (Dear ImGui + GLFW, same as control_app).
//
//   gui.cpp         : window setup / cleanup, and drawing the screens
//   state_tree.cpp  : which screen goes with which state, and the match clock
//   input.cpp       : what happens when something on screen gets pressed

namespace robobrawl {

  // the match length shown on screen, counted from the change to STATE_RUNNING_MATCH
  constexpr std::chrono::seconds MATCH_LENGTH{180};

  enum class Screen {
    IDLE,       // black, current time
    PRE_MATCH,  // which side this is
    READY,      // big ready button
    IN_MATCH,   // time remaining, tapout, unstick
    POST_MATCH  // winner / no winner
  };

  // ---- gui.cpp ----
  int  gui_setup(Button* device); // 0 on success
  void gui_main_loop();           // draws one frame, call from the main loop
  void gui_cleanup();

  // ---- state_tree.cpp ----
  Screen screen_for_state(States state);

  // BUTTON_UNKNOWN when the state has no winner
  ButtonColor winner_for_state(States state);

  // call once a frame, starts / pauses / resumes the match clock when the state changes
  void update_match_clock(States state);

  // false if we never saw this match start, so there is no time to show
  bool         match_clock_valid();
  std::int64_t match_clock_remaining_ms();

  // ---- input.cpp ----
  // each one sends a ButtonData message
  void on_ready_pressed(Button& device);
  void on_tapout_pressed(Button& device);
  void on_unstick_pressed(Button& device);

}
