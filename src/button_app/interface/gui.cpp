#include "button_app/app.hpp"
#include "interface.hpp"

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include <GLFW/glfw3.h> // Will drag system OpenGL headers

#include <algorithm>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <iostream>
#include <string>

namespace robobrawl {

  namespace {

    GLFWwindow* window = nullptr;
    Button*     button = nullptr;

    // blue / orange / green / red / yellow match control_app
    const ImVec4 black  = ImVec4(0, 0, 0, 1);
    const ImVec4 white  = ImVec4(1, 1, 1, 1);
    const ImVec4 grey   = ImVec4(0.25f, 0.25f, 0.25f, 1);
    const ImVec4 dim    = ImVec4(0.6f, 0.6f, 0.6f, 1);
    const ImVec4 blue   = ImVec4(0, 0, 0.8f, 1);
    const ImVec4 orange = ImVec4(1, 0.3f, 0.03f, 1);
    const ImVec4 green  = ImVec4(0, 0.9f, 0, 1);
    const ImVec4 red    = ImVec4(0.9f, 0, 0, 1);
    const ImVec4 yellow = ImVec4(0.98f, 0.98f, 0.5f, 1);

    // -------------------------------------------------------
    void glfw_error_callback(int error, const char* description)
    {
      fprintf(stderr, "GLFW Error %d: %s\n", error, description);
    }

    ImVec4 side_color(ButtonColor color)
    {
      switch (color) {
      case ButtonColor::BUTTON_BLUE:   return blue;
      case ButtonColor::BUTTON_ORANGE: return orange;
      default:                         return grey;
      }
    }

    const char* side_name(ButtonColor color)
    {
      switch (color) {
      case ButtonColor::BUTTON_BLUE:   return "BLUE";
      case ButtonColor::BUTTON_ORANGE: return "ORANGE";
      default:                         return "NO SIDE SET";
      }
    }

    // -------------------------------------------------------
    // drawing helpers. Positions and sizes are fractions of the screen, so the
    // display can be mounted portrait or landscape.

    void fill_background(const ImVec4& color)
    {
      ImGui::GetWindowDrawList()->AddRectFilled(
        ImVec2(0, 0), ImGui::GetIO().DisplaySize, ImGui::GetColorU32(color));
    }

    // text centered on center, as big as fits in box
    void text_in_box(const std::string& text, ImVec2 center, ImVec2 box, const ImVec4& color)
    {
      ImFont* font = ImGui::GetFont();
      const ImVec2 unit = font->CalcTextSizeA(100.0f, FLT_MAX, 0.0f, text.c_str());
      const float size = 100.0f * std::min(box.x / unit.x, box.y / unit.y);
      const ImVec2 dim_px = font->CalcTextSizeA(size, FLT_MAX, 0.0f, text.c_str());

      ImGui::GetWindowDrawList()->AddText(font, size,
        ImVec2(center.x - dim_px.x / 2, center.y - dim_px.y / 2),
        ImGui::GetColorU32(color), text.c_str());
    }

    // text centered across the screen, y and height as fractions of the screen height
    void centered_text(const std::string& text, float y, float height, const ImVec4& color)
    {
      const ImVec2 screen = ImGui::GetIO().DisplaySize;
      text_in_box(text, ImVec2(screen.x / 2, screen.y * y),
                  ImVec2(screen.x * 0.9f, screen.y * height), color);
    }

    // true when pressed (on finger up, so sliding off cancels it)
    bool big_button(const char* label, ImVec2 pos, ImVec2 size,
                    const ImVec4& color, const ImVec4& text_color, bool enabled = true)
    {
      ImGui::SetCursorScreenPos(pos);
      ImGui::BeginDisabled(!enabled);
      const bool pressed = ImGui::InvisibleButton(label, size);
      const bool held = ImGui::IsItemActive();
      ImGui::EndDisabled();

      ImVec4 fill = enabled ? color : grey;
      if (held) // darken while held, a touch screen has no hover to show
        fill = ImVec4(fill.x * 0.6f, fill.y * 0.6f, fill.z * 0.6f, 1);

      ImGui::GetWindowDrawList()->AddRectFilled(
        pos, ImVec2(pos.x + size.x, pos.y + size.y),
        ImGui::GetColorU32(fill), std::min(size.x, size.y) * 0.12f);
      text_in_box(label, ImVec2(pos.x + size.x / 2, pos.y + size.y / 2),
                  ImVec2(size.x * 0.8f, size.y * 0.5f), enabled ? text_color : dim);
      return pressed;
    }

    std::string format_time(std::int64_t ms)
    {
      const std::int64_t sec = (ms + 999) / 1000; // round up, so 0:00 means actually done
      char text[16];
      snprintf(text, sizeof(text), "%d:%02d",
               static_cast<int>(sec / 60), static_cast<int>(sec % 60));
      return text;
    }

    // -------------------------------------------------------
    // the screens

    void draw_idle()
    {
      fill_background(black);

      const std::time_t now = std::time(nullptr);
      std::tm local{};
      localtime_r(&now, &local);
      char text[16];
      std::strftime(text, sizeof(text), "%-I:%M", &local);
      centered_text(text, 0.5f, 0.3f, dim);
    }

    void draw_pre_match()
    {
      // @TODO robot / team names go here once control can send them
      fill_background(side_color(button->color()));
      centered_text(side_name(button->color()), 0.5f, 0.4f, white);
    }

    void draw_ready(States state)
    {
      const ImVec2 screen = ImGui::GetIO().DisplaySize;
      const ButtonColor side = button->color();

      const bool both = state == States::STATE_BOTH_READY;
      const bool we_are_ready = both ||
        (state == States::STATE_BLUE_READY && side == ButtonColor::BUTTON_BLUE) ||
        (state == States::STATE_ORANGE_READY && side == ButtonColor::BUTTON_ORANGE);

      if (we_are_ready) {
        fill_background(green);
        centered_text("READY!", 0.45f, 0.35f, black);
        centered_text(both ? "Match starting soon" : "Waiting for opponent", 0.75f, 0.07f, black);
        return;
      }

      fill_background(black);
      centered_text(side_name(side), 0.1f, 0.1f, white);
      if (big_button("READY", ImVec2(screen.x * 0.06f, screen.y * 0.2f),
                     ImVec2(screen.x * 0.88f, screen.y * 0.74f), side_color(side), white))
        on_ready_pressed(*button);
    }

    void draw_in_match(States state)
    {
      const ImVec2 screen = ImGui::GetIO().DisplaySize;
      fill_background(black);

      if (state == States::STATE_COUNTDOWN_3_2_1) {
        const std::int64_t sec = (button->timer_.remaining_time_ms() + 999) / 1000;
        centered_text(std::to_string(std::clamp<std::int64_t>(sec, 1, 3)), 0.5f, 0.7f, white);
        return;
      }

      const bool paused = state == States::STATE_PAUSED_MATCH;

      // thin bar so you can still tell whose screen this is
      ImGui::GetWindowDrawList()->AddRectFilled(ImVec2(0, 0), ImVec2(screen.x, screen.y * 0.03f),
        ImGui::GetColorU32(side_color(button->color())));

      centered_text(match_clock_valid() ? format_time(match_clock_remaining_ms()) : "-:--",
                    0.25f, 0.34f, paused ? yellow : white);

      if (paused)
        centered_text("PAUSED", 0.47f, 0.07f, yellow);
      else if (state == States::STATE_UNSTICK_BLUE)
        centered_text("BLUE UNSTICK", 0.47f, 0.07f, yellow);
      else if (state == States::STATE_UNSTICK_ORANGE)
        centered_text("ORANGE UNSTICK", 0.47f, 0.07f, yellow);

      // side by side in landscape, stacked in portrait
      const float gap = std::min(screen.x, screen.y) * 0.04f;
      const float top = screen.y * 0.53f;
      const float area_w = screen.x - 2 * gap;
      const float area_h = screen.y - top - gap;

      ImVec2 size, second;
      if (screen.x > screen.y) {
        size   = ImVec2((area_w - gap) / 2, area_h);
        second = ImVec2(gap + size.x + gap, top);
      } else {
        size   = ImVec2(area_w, (area_h - gap) / 2);
        second = ImVec2(gap, top + size.y + gap);
      }

      if (big_button("UNSTICK", ImVec2(gap, top), size, yellow, black, !paused))
        on_unstick_pressed(*button);
      if (big_button("TAPOUT", second, size, red, white, !paused))
        on_tapout_pressed(*button);
    }

    void draw_post_match(States state)
    {
      const ButtonColor winner = winner_for_state(state);

      if (winner != ButtonColor::BUTTON_UNKNOWN) {
        fill_background(side_color(winner));
        centered_text(side_name(winner), 0.35f, 0.3f, white);
        centered_text("WINS!", 0.65f, 0.25f, white);
        if (state == States::STATE_TAPOUT_BLUE)
          centered_text("Blue tapped out", 0.88f, 0.07f, white);
        else if (state == States::STATE_TAPOUT_ORANGE)
          centered_text("Orange tapped out", 0.88f, 0.07f, white);
        return;
      }

      fill_background(red);
      if (state == States::STATE_MATCH_EMERGENCY_STOP) {
        centered_text("STOPPED", 0.5f, 0.35f, white);
      } else {
        centered_text("TIME'S UP", 0.45f, 0.35f, white);
        centered_text("No winner", 0.75f, 0.1f, white);
      }
    }

  } // namespace

  // -------------------------------------------------------
  int gui_setup(Button* device)
  {
    button = device;

    glfwSetErrorCallback(glfw_error_callback);

#ifdef GLFW_PLATFORM_X11
    // GLFW has no touch support on Wayland. Through X11 (XWayland) touches show
    // up as mouse clicks, witch is all we need.
    if (glfwPlatformSupported(GLFW_PLATFORM_X11))
      glfwInitHint(GLFW_PLATFORM, GLFW_PLATFORM_X11);
#endif

    if (!glfwInit()) {
      std::cerr << "Failed to initialize GLFW." << std::endl;
      return 1;
    }

    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    const GLFWvidmode* mode = monitor ? glfwGetVideoMode(monitor) : nullptr;
    if (mode == nullptr) {
      std::cerr << "No display found." << std::endl;
      glfwTerminate();
      return 1;
    }

    // GL 3.0 + GLSL 130, same as control_app
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);

    window = glfwCreateWindow(mode->width, mode->height, "Robobrawl Button", monitor, nullptr);
    if (window == nullptr) {
      std::cerr << "Failed to create the GLFW window." << std::endl;
      glfwTerminate();
      return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1); // Enable vsync
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_HIDDEN);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.IniFilename = nullptr;                             // nothing worth saving
    io.ConfigFlags |= ImGuiConfigFlags_NoMouseCursorChange; // or imgui un-hides the cursor

    // copied next to the binary by cmake, keep going with the built in font if its missing
    if (std::filesystem::exists("font.ttf"))
      io.Fonts->AddFontFromFileTTF("font.ttf");
    else
      std::cerr << "font.ttf not found, using the default font" << std::endl;

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 130");
    return 0;
  }

  // -------------------------------------------------------
  void gui_main_loop()
  {
    if (window == nullptr) return;

    glfwPollEvents();
    if (glfwWindowShouldClose(window)) {
      done = true;
      return;
    }

    // imgui only learns the position from movement, so without this a first touch right
    // where the pointer already sits (the center of the screen) gets ignored
    double x, y;
    glfwGetCursorPos(window, &x, &y);
    ImGui::GetIO().AddMousePosEvent(static_cast<float>(x), static_cast<float>(y));

    // read once, a dds thread can change it half way through a frame
    const States state = button->current_state;
    update_match_clock(state);

    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(0, 0));
    ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
    ImGui::Begin("button", nullptr,
      ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoBackground |
      ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoScrollWithMouse);

    switch (screen_for_state(state)) {
    case Screen::IDLE:       draw_idle();            break;
    case Screen::PRE_MATCH:  draw_pre_match();       break;
    case Screen::READY:      draw_ready(state);      break;
    case Screen::IN_MATCH:   draw_in_match(state);   break;
    case Screen::POST_MATCH: draw_post_match(state); break;
    }

    ImGui::End();
    ImGui::Render();

    int display_w, display_h;
    glfwGetFramebufferSize(window, &display_w, &display_h);
    glViewport(0, 0, display_w, display_h);
    glClearColor(0, 0, 0, 1);
    glClear(GL_COLOR_BUFFER_BIT);
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
    glfwSwapBuffers(window);
  }

  // -------------------------------------------------------
  void gui_cleanup()
  {
    if (window == nullptr) return;

    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();
    window = nullptr;
  }

}
