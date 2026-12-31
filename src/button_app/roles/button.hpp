#pragma once

#include "robobrawl.hh"
#include "robobrawl/components/robobrawl_context.hpp"
#include "robobrawl/device/robobrawl_button.hpp"

namespace robobrawl {

  

  class Button : public Robobrawl_Button {
  public:
    void init(RobobrawlContext& context, const robobrawl::Identity& dev_id);

    void init_device_info() override;  // called by init() to configure device specific DeviceInfo

    void update_state() override;

    void handle_claim_system(const robobrawl::ClaimSystem& claim) override;

    void handle_state_change(const robobrawl::StateChange& req) override;

    void handle_button_config(const robobrawl::ButtonConfig& comm) override;

    void handle_timer_expired(const CountdownTimer::Id& id) override;


    void send_data_message( SystemId system, 
                            ButtonColor color,
                            bool readyPress, 
                            bool tapoutPress, 
                            bool unstickPress); // called in gui or wherever polling happens... idealy. 

    void do_continuous() override;

    // which side of the arena this button is on
    void set_color(ButtonColor color) { color_ = color; }
    [[nodiscard]] ButtonColor color() const { return color_; }
    [[nodiscard]] SystemId system() const { return device_info_.system(); }

  protected:
    robobrawl::String32 serial_num_{};
    ButtonColor color_ = ButtonColor::BUTTON_UNKNOWN;


  };

};


