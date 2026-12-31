

#include "app.hpp"

#include <cstdio>
#include <csignal>
#include <cstdlib>
#include <string>


// ---------------------------------------------------------------

static std::string qos_file = "file:///mil-std-3071_qos_library.xml";
static std::string baseDeviceId;
// static std::string serialNum;
static uint32_t    domain_id = 0;

static std::string system_name_base = "Test System";

static robobrawl::Button button;

// ---------------------------------------------------------------
void handle_sig(int sig)
{
  if (sig == SIGINT)
    robobrawl::done = true;
}

// ---------------------------------------------------------------
static int install_sig_handlers()
{
  struct sigaction int_action{};
  int_action.sa_handler = handle_sig;
  sigemptyset(&int_action.sa_mask);
  sigaddset(&int_action.sa_mask, SIGINT);
  int_action.sa_flags = 0;

  sigaction(SIGINT, &int_action, nullptr);
  return 0;
}

// ---------------------------------------------------------------
static void print_usage(int argc, char* argv[])
{
  fprintf(stderr, "Usage: %s \n", argv[0]);
  fprintf(stderr, "   -h                   : this help messaage\n");
  fprintf(stderr, "   -p  <port>           : specify active load port ( ac / dc )\n");
  fprintf(stderr, "   -d <domain_id>       : specify the DDS DomainId to join [default: %d]\n", domain_id);
  fprintf(stderr, "   -q <url_to_qos_xml>  : specify the path to the QoS XML file [default: %s]\n", qos_file.c_str());
  fprintf(stderr, "   -c <blue|orange>     : which side of the arena this button is on\n");
  fprintf(stderr, "   -s <System>          : specify the system to use at startup\n");
}

// ---------------------------------------------------------------
static int parse_args(int argc, char* argv[])
{
  int opt;
  while ((opt = toc_getopt(argc, argv, "q:hd:s:c:p:-")) != -1) {
    switch (opt) {
      
    default: /* '?' */
      print_usage(argc, argv);
      printf("Invalid option : 0x%02x\n", opt);
      return -1;
      break;
      
          
    case 'd':
      domain_id = static_cast<uint32_t>(atoi(toc_optarg));
      break;

    case 'q':
      qos_file = toc_optarg;
      break;

    case 's':
      system_name_base = toc_optarg;
      break;

    case 'c':
      if (std::string(toc_optarg) == "blue") {
        button.set_color(robobrawl::ButtonColor::BUTTON_BLUE);
      } else if (std::string(toc_optarg) == "orange") {
        button.set_color(robobrawl::ButtonColor::BUTTON_ORANGE);
      } else {
        fprintf(stderr, "Invalid side '%s', expected blue or orange\n", toc_optarg);
        return -1;
      }
      break;

    case 'h':
      print_usage(argc, argv);
      return -1;
      break;

    }
  }
  return 0;
}

// ---------------------------------------------------------------
void robobrawl::init(int argc, char* argv[])
{

  try {

    install_sig_handlers();

    if (parse_args(argc, argv) < 0) {
      exit(-1);
    }

    /* check that license is available */
    if (DDS_DomainParticipantFactory_get_instance() == nullptr) {
      fprintf(stderr, "Failed to initialize CoreDX DDS: missing license?\n");
      exit(1);
    }

    baseDeviceId = "ROBOBRAWL";
    if (system_name_base.empty())
      system_name_base = "Test System";

    robobrawl_context.init(domain_id, qos_file, baseDeviceId);

    active_mc.init(robobrawl_context);
    known_devices.init(robobrawl_context);

    // each side needs its own id, or everyone else sees the two buttons as one device
    std::string side = "UNKNOWN";
    if (button.color() == ButtonColor::BUTTON_BLUE)
      side = "BLUE";
    else if (button.color() == ButtonColor::BUTTON_ORANGE)
      side = "ORANGE";

    button.init(robobrawl_context, baseDeviceId + "-BUTTON-" + side);

    robobrawl_devices.push_back(&button);
  
    // init all DDS entities:
    robobrawl_context.subscriber().enable();
    robobrawl_context.publisher().enable();

    if (button.color() == ButtonColor::BUTTON_UNKNOWN)
      std::cerr << "No side given (-c blue / -c orange), control will ignore our presses" << std::endl;

    if (gui_setup(&button) != 0) {
      std::cerr << "GUI initialization failed; stopping the application." << std::endl;
      done = true;
    }

  }
  catch (const std::exception& e) {
    std::cerr << e.what() << std::endl;
  }
}

