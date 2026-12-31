#include "interface.hpp"

namespace robobrawl {

  void on_ready_pressed(Button& device)
  {
    device.send_data_message(device.system(), device.color(), true, false, false);
  }

  void on_tapout_pressed(Button& device)
  {
    device.send_data_message(device.system(), device.color(), false, true, false);
  }

  void on_unstick_pressed(Button& device)
  {
    device.send_data_message(device.system(), device.color(), false, false, true);
  }

}
