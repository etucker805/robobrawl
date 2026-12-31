#include "interface.hpp"

namespace robobrawl {

  namespace {
    CountdownTimer match_clock{std::chrono::milliseconds(MATCH_LENGTH)};
    bool           match_in_progress = false;
    States         last_state = States::STATE_IDLE_OFF;
  }

  // -------------------------------------------------------
  Screen screen_for_state(States state)
  {
    switch (state) {
    case States::STATE_IDLE_ON:             // lights on, robots loading in
    case States::STATE_INDIVIDUAL_OVERRIDE:
      return Screen::PRE_MATCH;

    case States::STATE_READY_WAIT:
    case States::STATE_BLUE_READY:
    case States::STATE_ORANGE_READY:
    case States::STATE_BOTH_READY:
      return Screen::READY;

    case States::STATE_COUNTDOWN_3_2_1:
    case States::STATE_RUNNING_MATCH:
    case States::STATE_PAUSED_MATCH:
    case States::STATE_UNSTICK_BLUE:
    case States::STATE_UNSTICK_ORANGE:
      return Screen::IN_MATCH;

    case States::STATE_TAPOUT_BLUE:
    case States::STATE_TAPOUT_ORANGE:
    case States::STATE_WIN_BLUE:
    case States::STATE_WIN_ORANGE:
    case States::STATE_MATCH_TIME_EXPIRE:
    case States::STATE_MATCH_EMERGENCY_STOP:
      return Screen::POST_MATCH;

    case States::STATE_IDLE_OFF:
    default:
      return Screen::IDLE;
    }
  }

  // -------------------------------------------------------
  ButtonColor winner_for_state(States state)
  {
    switch (state) {
    case States::STATE_WIN_BLUE:
    case States::STATE_TAPOUT_ORANGE:
      return ButtonColor::BUTTON_BLUE;

    case States::STATE_WIN_ORANGE:
    case States::STATE_TAPOUT_BLUE:
      return ButtonColor::BUTTON_ORANGE;

    default:
      return ButtonColor::BUTTON_UNKNOWN;
    }
  }

  // -------------------------------------------------------
  void update_match_clock(States state)
  {
    match_clock.update();

    if (state == last_state) return;
    last_state = state;

    switch (state) {
    case States::STATE_RUNNING_MATCH:
      if (match_in_progress) {
        match_clock.resume(); // back from a pause / stop, does nothing if already running
      } else {
        match_clock.set_starting_time(MATCH_LENGTH);
        match_clock.start();
        match_in_progress = true;
      }
      break;

    case States::STATE_PAUSED_MATCH:
    case States::STATE_MATCH_EMERGENCY_STOP: // control can resume from this one too
      match_clock.pause();
      break;

    case States::STATE_UNSTICK_BLUE:
    case States::STATE_UNSTICK_ORANGE:
      break; // control keeps its clock running through an unstick, so we do too

    default: // the match is over, or a new one is being set up
      match_clock.pause();
      match_in_progress = false;
      break;
    }
  }

  // -------------------------------------------------------
  bool match_clock_valid() { return match_in_progress; }

  std::int64_t match_clock_remaining_ms() { return match_clock.remaining_time_ms(); }

}
