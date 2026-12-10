#include <GOptions.h>
#include <TEnv.h>
#include <stdexcept>

int main() {
  char app[] = "groot", flag[] = "-g", longFlag[] = "--gui", file[] = "data.root";
  char* args[] = {app, flag, file, nullptr};
  GOptions options;
  if (!options.Parse(1,args) || !options.StartGui()) throw std::runtime_error("default GUI");
  for (const char* setting : {"true","false"}) {
    gEnv->SetValue("Gui.StartOnLaunch",setting);
    if (!options.Parse(1,args) || options.StartGui() != (std::string(setting) == "true"))
      throw std::runtime_error("GUI resource");
    for (char* option : {flag,longFlag}) {
      args[1] = option;
      if (!options.Parse(3,args) || !options.StartGui() || options.Inputs().size() != 1 ||
          options.Inputs()[0].value != file) throw std::runtime_error("explicit GUI flag");
    }
  }
}
