#pragma once

#include "button_app/roles/button.hpp"


// I need a rpi touch display 2 lib for this


namespace robobrawl{
    
    // all of the polling / isr fuctions 
    //all of the gui functions 

    // for the screens, I need to have some seperationinto ReadyScreen and MatchScreen and AfterScreen 
    // Cool idea: have the robot names get put on the screens for load in... 

    void draw_button_ready_wait_screen();
    // ect for in match, match over, just idle. ipl in gui.cpp 
    // my guesss is button pressses are handled where gui gets drawn

    // check current state of the device, update gui (send messages if button press)
    void refresh_button(Button* device);

}