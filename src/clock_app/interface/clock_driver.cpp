// implemet all the led functions
#include "clock_app/interface/clock_interface.hpp"
#include <cstdint>
#include <cstdlib>
#include <vector>
#include <ws2811/ws2811.h>


ws2811_led_t *robobrawl::led_data_vec; // all off ? idk what this is for realy... ill have to look at how pi libs work.

//------------------------------------------------------------------
// strip config 

int robobrawl::led_count = 0;
int robobrawl::led_per_seg = 0;
bool robobrawl::clock_has_gears = 0;

ws2811_t robobrawl::ledstring;

std::vector<std::string> robobrawl::mapNames = {"dig1", "dig2", "dig3", "dig4", "colonUp", "colonDown", "decimal", "gear1", "gear2"};

std::vector<int> robobrawl::dig_order = {5, 0, 1, 3, 4, 6, 2}
;std::map<std::string, std::vector<int>> robobrawl::base_map = {
    {"dig1",        {6, 1, 2, 4, 5, 7, 3}},
    {"dig2",        {13, 8, 9, 11, 12, 14, 10}},
    {"dig3",        {65, 50, 53, 59, 62, 68, 56}},
    {"dig4",        {86, 71, 74, 80, 83, 89, 77}},
    {"colonUp",     {17}},
    {"colonDown",   {16}},
    {"decimal",     {15}},
};

std::map<std::string, std::vector<int>> robobrawl::dig_map;
// = {
//     {"dig1",        {20, 5, 8, 14, 17, 23, 11}},
//     {"dig2",        {41, 26, 29, 35, 38, 44, 32}},
//     {"dig3",        {65, 50, 53, 59, 62, 68, 56}},
//     {"dig4",        {86, 71, 74, 80, 83, 89, 77}},
//     {"colonUp",     {48}},
//     {"colonDown",   {47}},
//     {"decimal",     {46}},
//     {"gear1",       {1, 2, 3, 4}},
//     {"gear2",       {92, 93, 94, 95}},
// };

std::unordered_map<robobrawl::Colors, std::vector<uint8_t>> robobrawl::color_to_rgb = {
    {robobrawl::Colors::COLOR_BLACK,  {0, 0, 0}},
    {robobrawl::Colors::COLOR_BLUE,   {0, 0, 255}},
    {robobrawl::Colors::COLOR_GREEN,  {0, 255, 0}},
    {robobrawl::Colors::COLOR_ORANGE, {200, 100, 0}},
    {robobrawl::Colors::COLOR_RED,    {255, 0, 0}},
    {robobrawl::Colors::COLOR_WHITE,  {255, 255, 255}},
    {robobrawl::Colors::COLOR_YELLOW, {255, 255, 0}}
};

std::unordered_map<int, std::vector<bool>> robobrawl::digit_to_segment_map = {
    {0, {true, true, true, false, true, true, true}}, // top, br, bott ,mid, tr, tl , bl  ??? wtf
    {1, {false, true, false, false, true, false, false}},
    {2, {true, false, true, true, true, false, true}},
    {3, {true, true, true, true, true, false, false}},
    {4, {false, true, false, true, true, true, false}},
    {5, {true, true, true, true, false, true, false}},
    {6, {true, true, true, true, false, true, true}},
    {7, {true, true, false, false, true, false, false}},
    {8, {true, true, true, true, true, true, true}},
    {9, {true, true, true, true, true, true, false}}
};

std::vector<robobrawl::Colors> robobrawl::leds(96, robobrawl::Colors::COLOR_BLACK);  // start off

namespace robobrawl{


    int leds_init(uint32_t led_per_seg_, bool clock_has_gears_){
        led_per_seg = led_per_seg_;
        clock_has_gears = clock_has_gears_;
        if(led_per_seg < 1){
            return -1;
        }
    
        led_count = SEG_COUNT * led_per_seg + LED_IN_COLON_DEC + clock_has_gears * GEAR_LED_COUNT;
        
        ledstring.freq = TARGET_FREQ;
        ledstring.dmanum = DMA_CHANNEL;
        ledstring.channel[0] = {
                .gpionum = GPIO_PIN,
                .invert = 0,
                .count = led_count,
                .strip_type = WS2811_STRIP_GRB,         // WS2812 usually uses GRB order
                .brightness = LED_BRIGHTNESS,
            };
        ledstring.channel[1] = {
                .gpionum = 0,                           // Channel 1 unused
                .count = 0,
            };
        
        


        //ledvec
        led_data_vec = static_cast<ws2811_led_t *>(calloc(led_count, sizeof(uint32_t)));
        
        if (ws2811_init(&ledstring) != WS2811_SUCCESS){
            std::cerr << "LED init failed" << std::endl;
            return 1;
        }

        //setup map... haa
        int place_count = 0;
        if(clock_has_gears){
            // add gear at start
            dig_map["gear1"] = {0,1,2,3}; // should make this GEARLEDCOUNT consist... but eh
            place_count+=4;
        }

        //dig 1
        // we do form this num to + sed per seg -1, need seg > 0
        //construct list: 
        std::vector<int> num_list; 
        for(int i = 0; i < 7; i++){
            num_list[dig_order[i]] = place_count;
            place_count += led_per_seg; 
        }
        dig_map["dig1"] = num_list;

        //dig 2
        for(int i = 0; i < 7; i++){
            num_list[dig_order[i]] = place_count;
            place_count += led_per_seg; 
        }
        dig_map["dig2"] = num_list;

        // colon & de, may need some kind of flag for has colon or has dec or smoething, depends on what the dpd clock does. 
        dig_map["decimal"] = {place_count++};
        dig_map["colonDown"] = {place_count++};
        dig_map["colonUp"] = {place_count++};

        //dig 3
        for(int i = 0; i < 7; i++){
            num_list[dig_order[i]] = place_count;
            place_count += led_per_seg; 
        }
        dig_map["dig3"] = num_list;

        //dig4
        for(int i = 0; i < 7; i++){
            num_list[dig_order[i]] = place_count;
            place_count += led_per_seg; 
        }
        dig_map["dig4"] = num_list;
        
        //append gear
        if(clock_has_gears){
            dig_map["gear2"] = {place_count, place_count+1, place_count+2, place_count+3};
        }

        //

        return 0;
    }



    std::vector<bool> getSevenSegmentDisplay(int digit){ // this is a nessisarty funtion trust me. 
        return digit_to_segment_map[digit];
    }



    int ledShow(){ // render 
        // display / update the whole thing
        // idk how to do this yet... 
        if(ws2811_render(&ledstring) != WS2811_SUCCESS){
            std::cerr << "LED render fail" << std::endl;
            return 1;
        }
        return 0;

    } 

    static void setPixel(int idx, Colors c){
        if (idx < 0 || idx >= led_count) return;
        auto &v = color_to_rgb[c];
        ledstring.channel[0].leds[idx] = (uint32_t(v[0]) << 16) | (uint32_t(v[1]) << 8) | uint32_t(v[2]);
    }

    void changeNumLed(const std::vector<bool>& ledVec, const std::string& digit_name, Colors mainColor){
        const auto& segs = dig_map[digit_name];
        for (size_t i = 0; i < 7 && i < ledVec.size(); i++){
            Colors c = ledVec[i] ? mainColor : Colors::COLOR_BLACK;
            for(int off = 0; off < led_per_seg; off++ ){
                setPixel(segs[i] + off, c);
            }
        }
        // no ledShow() here; writeTime calls it once at the end
    }

    std::vector<int> formatTime(int sec, int min, int doColon){
        if (sec < 0) sec = 0;
        if (min < 0) min = 0;
        min += sec / 60;          // in case total seconds were passed in
        sec %= 60;
        if (min > 99) min = 99;
        return { min / 10, min % 10, doColon ? 1 : 0, sec / 10, sec % 10 };
    }

    void writeSolid(Colors color){
        auto colorVals = color_to_rgb[color];

        for (std::string name : mapNames)
        {
            if (name != "gear1" && name != "gear2" && name != "colonUp" && name != "colonDown" && name != "decimal")
            { // let the grars be probably...

            for (auto num : dig_map[name])
            {
                for(int off = 0; off < led_per_seg; off++)
                    setPixel(num, color);
                

            }
            }
        }

        ledShow();

    }

    void writeGear(Colors color, bool leftGear){
        if(!clock_has_gears) return;
        auto colorVals = color_to_rgb[color];
        std::string gear = "gear1"; // no clue witch one is left / right, or blue / orange.
        if (leftGear)
        {
            gear = "gear2";
        }
        for (auto num : dig_map[gear])
        {
            
            setPixel(num, color);

        }

        ledShow();

    }

    void writeTime(Colors color, int minuets, int seconds, int doColon){

        std::vector<int> vecTime = formatTime(seconds, minuets, doColon); 

        std::vector<bool> num1leds = getSevenSegmentDisplay(vecTime[0]); 
        std::vector<bool> num2leds = getSevenSegmentDisplay(vecTime[1]); 
        std::vector<bool> num3leds = getSevenSegmentDisplay(vecTime[3]); 
        std::vector<bool> num4leds = getSevenSegmentDisplay(vecTime[4]); 


        changeNumLed(num1leds, "dig4", color);
        changeNumLed(num2leds, "dig3", color);
        changeNumLed(num3leds, "dig2", color);
        changeNumLed(num4leds, "dig1", color);
        ledShow();

    }


}

