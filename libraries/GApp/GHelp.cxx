#include <GHelp.h>

#include <algorithm>
#include <cctype>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string Trim(std::string value) {
  auto isSpace = [](unsigned char c) { return std::isspace(c); };
  value.erase(value.begin(), std::find_if(value.begin(), value.end(),
                                          [&](unsigned char c) { return !isSpace(c); }));
  value.erase(std::find_if(value.rbegin(), value.rend(),
                           [&](unsigned char c) { return !isSpace(c); }).base(),
              value.end());
  return value;
}

std::string Lower(std::string value) {
  std::transform(value.begin(), value.end(), value.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return value;
}

std::vector<std::string> Tokens(std::string line) {
  line = Trim(line);
  if(line.rfind("#line", 0) == 0) {
    const auto newline = line.find('\n');
    if(newline != std::string::npos)
      line = Trim(line.substr(newline + 1));
  }

  while(!line.empty() && line.back() == ';')
    line.pop_back();
  line = Trim(line);

  std::vector<std::string> tokens;
  std::istringstream stream(line);
  std::string token;
  while(stream >> token)
    tokens.push_back(Lower(token));
  return tokens;
}

std::string Topic(const std::string& line) {
  const auto tokens = Tokens(line);
  if(tokens.empty())
    return "";
  if(tokens[0] == "?") {
    return tokens.size() > 1 ? tokens[1] : "";
  }
  if(tokens[0] == "help") {
    return tokens.size() > 1 ? tokens[1] : "";
  }
  return "";
}

void PrintOverview(std::ostream& out) {
  out
    << "groot help\n"
    << "\n"
    << "Canvas:\n"
    << "  click        add marker\n"
    << "  ctrl-click   add fit/cut marker in GCanvas\n"
    << "  e            expand between markers\n"
    << "  m            remove markers\n"
    << "  o            unzoom\n"
    << "  l,z          toggle log scale\n"
    << "\n"
    << "1D:\n"
    << "  g            gaussian fit between markers\n"
    << "  f            photopeak fit\n"
    << "  w/q          rebin/unbin\n"
    << "  b/B          show/toggle background\n"
    << "  r            toggle residuals\n"
    << "  s            show searched peaks\n"
    << "\n"
    << "2D:\n"
    << "  x/y          project onto X/Y\n"
    << "  c            start a 2D cut\n"
    << "  g            create cut from cut markers\n"
    << "\n"
    << "Projection:\n"
    << "  p            project parent matrix through marker range\n"
    << "  a / c        set the add / optional subtract gate from two primary markers\n"
    << "  P            open the live projection, then drag a gate to update it\n"
    << "\n"
    << "Try: help commands, help markers, help fitting, help projections, help journal, help root\n";
}

void PrintCommands(std::ostream& out) {
  out
    << "groot command summary\n"
    << "\n"
    << "Mouse:\n"
    << "  click                primary marker\n"
    << "  ctrl-click           fit marker on 1D, cut marker on 2D in GCanvas\n"
    << "  drag gate edge       resize the gate\n"
    << "  Shift-drag in fill   move the whole gate, keeping its width in bins\n"
    << "  option/alt-click     draw-copy in a new canvas\n"
    << "\n"
    << "Keys:\n"
    << "  a                    set the live add gate from two primary markers\n"
    << "  b/B                  show/toggle background on GH1D\n"
    << "  c                    projection background range, or 2D cut mode\n"
    << "  e                    expand/zoom between markers\n"
    << "  f                    photopeak fit on 1D\n"
    << "  g                    gaussian fit on 1D, or TCutG creation on 2D\n"
    << "  l,z                  toggle log Y/Z\n"
    << "  m                    remove markers\n"
    << "  n                    clear fits, markers, residuals, shown peaks\n"
    << "  o                    unzoom\n"
    << "  p                    make a one-time projection through two primary markers\n"
    << "  P                    open the live projection using the add gate and optional subtract gate\n"
    << "  q/w                  unbin/rebin on GH1D\n"
    << "  r                    toggle residual display\n"
    << "  s                    show searched peaks\n"
    << "  x/y                  make GH2D X/Y projection\n"
    << "  X                    use ROOT TH2::SetShowProjectionX\n";
}

void PrintRoi(std::ostream& out) {
  out
    << "groot ROI help\n"
    << "\n"
    << "ROI support currently exists as a GROI object/API feature, not as a\n"
    << "key-bound interactive mode. The active 1D keyboard workflow is fitting and\n"
    << "residual inspection: g/f create fits, and r toggles residual display.\n"
    << "\n"
    << "Useful API entry points:\n"
    << "  GROI roi(xlow, xhigh)\n"
    << "  GROI::CreateFromMarkers(hist)\n"
    << "  GROI::RemoveAll(hist)\n";
}

void PrintMarkers(std::ostream& out) {
  out
    << "groot marker help\n"
    << "\n"
    << "  click                add a primary marker\n"
    << "  ctrl-click on 1D     add a fit marker in GCanvas\n"
    << "  ctrl-click on 2D     add a cut marker in GCanvas\n"
    << "  m                    remove markers\n"
    << "\n"
    << "Primary markers usually define ranges for zooming, fitting, gates, and\n"
    << "projections. Fit markers are used for double-Gaussian fits. On a projection,\n"
    << "press a or c to turn two primary markers into an add or subtract gate.\n"
    << "Drag an edge to resize, or Shift-drag the shaded fill to move both edges.\n";
}

void PrintFitting(std::ostream& out) {
  out
    << "groot fitting help\n"
    << "\n"
    << "  1. Place two primary markers around a 1D peak.\n"
    << "  2. Press g for GausFit(), or f for PhotoPeakFit().\n"
    << "  3. Use r to toggle residual display on GH1D.\n"
    << "\n"
    << "For a double-Gaussian fit, place four fit markers with Ctrl-click in a\n"
    << "GCanvas and press g.\n";
}

void PrintProjections(std::ostream& out) {
  out
    << "groot projection help\n"
    << "\n"
    << "On a GH2D matrix, press x or y to draw a 1D projection.\n"
    << "In that 1D window, set gates for a projection onto the opposite axis.\n\n"
    << "Live projection (uppercase P)\n"
    << "  1. Click both ends of the add gate and press a.\n"
    << "  2. For background subtraction, click both ends of a second gate and press c.\n"
    << "  3. Press P once to open the live spectrum.\n"
    << "  4. In the source window, drag an edge to resize a gate or Shift-drag its\n"
    << "     shaded fill to move both edges. The live spectrum updates bin by bin.\n\n"
    << "Use a or c with two new primary markers to replace a gate. Press m to clear\n"
    << "the gates and empty the live view. Set a new add gate to resume.\n\n"
    << "One-time projection (lowercase p)\n"
    << "  Place two primary markers around the interval and press p.\n"
    << "  Both p and P subtract the counts in the optional c gate at unit weight.\n";
}

void PrintRoot(std::ostream& out) {
  out
    << "groot in a normal ROOT session\n"
    << "\n"
    << "Load the libraries, draw a histogram, and add the interaction TExec:\n"
    << "\n"
    << "  gSystem->Load(\"libGTOOLS\");\n"
    << "  gSystem->Load(\"libGROOTLIB\");\n"
    << "  auto c = new TCanvas;\n"
    << "  h->Draw();\n"
    << "  c->AddExec(\"groot_interact\", \"GRootInteract()\");\n"
    << "\n"
    << "GCanvas adds this exec automatically. Arrow keys, space, and modifier-key\n"
    << "tracking are GCanvas behavior, not plain TExec behavior.\n";
}

void PrintJournal(std::ostream& out) {
  out
    << "groot GUI history help\n"
    << "\n"
    << "Semantic GUI actions are appended to .gui_history as JSON Lines by default. This is\n"
    << "separate from .gint_history, which records prompt input.\n"
    << "\n"
    << "Useful controls:\n"
    << "  GGuiHistory::SetEnabled(false)\n"
    << "  GGuiHistory::SetEnabled(true)\n"
    << "  GGuiHistory::SetPath(\"my.gui_history\")\n"
    << "  GGuiHistory::Clear()\n"
    << "  GGuiHistory::Print(20)\n"
    << "  gui_history(\"fit\")\n"
    << "\n"
    << "Configuration keys:\n"
    << "  Gui.HistSize: 10000\n"
    << "  GGuiHistory.File: .gui_history\n";
}

} // namespace

namespace GHelp {

bool IsHelpCommand(const std::string& line) {
  const auto tokens = Tokens(line);
  if(tokens.empty())
    return false;
  return tokens[0] == "?" || tokens[0] == "help";
}

void Print(const std::string& line, std::ostream& out) {
  const std::string topic = Topic(line);
  if(topic.empty() || topic == "overview" || topic == "short") {
    PrintOverview(out);
  } else if(topic == "commands" || topic == "keys" || topic == "key") {
    PrintCommands(out);
  } else if(topic == "markers" || topic == "marker") {
    PrintMarkers(out);
  } else if(topic == "fitting" || topic == "fits" || topic == "fit") {
    PrintFitting(out);
  } else if(topic == "roi" || topic == "rois" || topic == "region") {
    PrintRoi(out);
  } else if(topic == "projections" || topic == "projection" || topic == "2d") {
    PrintProjections(out);
  } else if(topic == "journal" || topic == "history" || topic == "gui_history") {
    PrintJournal(out);
  } else if(topic == "root" || topic == "texec" || topic == "tcanvas") {
    PrintRoot(out);
  } else {
    out << "Unknown help topic: " << topic << "\n\n";
    PrintOverview(out);
  }
}

void Print(const std::string& line) {
  Print(line, std::cout);
}

} // namespace GHelp
