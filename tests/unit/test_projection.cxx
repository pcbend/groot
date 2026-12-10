#include <cmath>
#include <cstdlib>
#include <iostream>
#include <memory>

#include <GH1D.h>
#include <GH2D.h>
#include <GCanvas.h>
#include <GCommands.h>
#include <KeySymbols.h>
#include <GMarker.h>
#include <TROOT.h>

namespace {

void require(bool condition, const char* message) {
  if(!condition) {
    std::cerr << "FAILED: " << message << '\n';
    std::exit(1);
  }
}

void requireNear(double actual, double expected, double tolerance, const char* message) {
  if(std::abs(actual - expected) > tolerance) {
    std::cerr << "FAILED: " << message << " expected " << expected
              << " got " << actual << '\n';
    std::exit(1);
  }
}

GH2D makeMatrix() {
  GH2D matrix("m", "m", 3, 0.0, 3.0, 3, 0.0, 3.0);
  matrix.SetDirectory(nullptr);
  for(int x = 1; x <= 3; ++x) {
    for(int y = 1; y <= 3; ++y)
      matrix.SetBinContent(x, y, 100.0 * x + 10.0 * y);
  }
  return matrix;
}

void checkLiveProjection() {
  double edges[] = {10, 12, 20};
  GH2D m("live_matrix", "live_matrix", 3, 0., 3., 2, edges);
  for (int x = 1; x <= 3; ++x)
    for (int y = 1; y <= 2; ++y)
      m.SetBinContent(x, y, 10*x + y);

  std::unique_ptr<GH1D> source(m.ProjectionX());
  for (int i = 0; i < 4; ++i) {
    auto* marker = new GMarker;
    marker->SetType(i < 2 ? GMarkerType::kProjection : GMarkerType::kBackground);
    marker->AddTo(source.get(), i);
  }
  GCanvas input("live_source", "source", 500, 350);
  source->Draw();
  auto* live = source->GetLive(0.2, 1.2, 2.2, 2.8);
  require(live && live->GetDirectory() == nullptr, "detached live output");
  require(live->GetParent() == &m && !live->TestBit(GH1D::kProjectionX), "live Y parent and direction");
  require(live->GetNbinsX() == 2 && live->GetXaxis()->GetBinLowEdge(2) == 12, "live Y axis");
  requireNear(live->GetBinContent(2), 2, 1e-12, "live Y gated on X");
  require(GMarker::Get(live).empty(), "source gates stay on source");
  require(source->GetLive(0.2, 1.2) == live, "reuse live spectrum");
  requireNear(live->GetBinContent(2), 34, 1e-12, "live refill without background");

  GCanvas output("live_output", "output", 500, 350);
  live->Draw();
  // Exercise ROOT's picking path, including hits away from the histogram line.
  if (output.GetAutoExec()) output.ToggleAutoExec(); // this test drives canvas picking without interpreter commands
  for (int px = 80; px < 400; px += 17)
    for (int py = 55; py < 260; py += 23)
      output.HandleInput(kMouseMotion, px, py);

  auto* reverse = live->GetLive(12.5, 19.0, 10.2, 11.5);
  require(reverse && reverse->TestBit(GH1D::kProjectionX), "reverse live X");
  requireNear(reverse->GetBinContent(3), 1, 1e-12, "reverse background gate");
}

void checkLiveGateEdits() {
  GH2D matrix("gate_matrix", "", 8, 0, 8, 4, 0, 4);
  for (int x = 1; x <= 8; ++x)
    for (int y = 1; y <= 4; ++y)
      matrix.SetBinContent(x, y, 10*x + y);
  std::unique_ptr<GH1D> source(matrix.ProjectionX());
  GCanvas input("gate_input", "", 600, 400);
  source->SetMinimum(0);
  source->Draw();
  auto key = [&](int code) {
    GInteractionInfo info;
    info.py = code;
    GRootInteractHistKeyPress(source.get(), info);
  };
  auto gate = [&](double low, double high, int code) {
    (new GMarker)->AddTo(source.get(), low);
    (new GMarker)->AddTo(source.get(), high);
    key(code);
  };
  gate(1, 3, kKey_a);
  require(!source->GetLive(), "setting a gate before P is lazy");
  key(kKey_P);
  auto* live = source->GetLive();
  require(live && live->GetBinContent(1) == 93, "P uses current add gate");
  auto* output = static_cast<TCanvas*>(gROOT->GetListOfCanvases()->Last());
  require(output != &input && output->GetListOfPrimitives()->FindObject(live), "live view opened");
  key(kKey_P);
  require(gROOT->GetListOfCanvases()->Last() == output, "P reuses open view");
  gate(5, 6, kKey_c);
  require(live->GetBinContent(1) == -39, "setting subtract gate refills open view");

  input.cd();
  input.Modified();
  input.Update();
  Event_t shift{};
  shift.fType = kButtonPress;
  shift.fState = kKeyShiftMask;
  input.EventProcessed(&shift);
  const int y = input.YtoAbsPixel(30);
  input.HandleInput(kButton1Shift, input.XtoAbsPixel(2.5), y);
  input.HandleInput(kButton1ShiftMotion, input.XtoAbsPixel(3.5), y);
  require(live->GetBinContent(1) == -9, "translated gate refills before mouse release");
  require(gPad == &input, "repainting live view preserves input pad");
  input.HandleInput(kButton1Up, input.XtoAbsPixel(3.5), y);

  shift.fState = 0;
  input.EventProcessed(&shift);
  input.HandleInput(kButton1Down, input.XtoAbsPixel(6), y);
  input.HandleInput(kButton1Motion, input.XtoAbsPixel(7.5), y);
  require(live->GetBinContent(1) == -90, "resizing subtract gate updates counts");
  input.HandleInput(kButton1Up, input.XtoAbsPixel(7.5), y);

  live->Rebin(2);
  gate(2, 3, kKey_c);
  require(live->GetNbinsX() == 2 && live->GetBinContent(1) == 103, "rebinned live view follows new gate");
  live->Unbin();
  require(live->GetBinContent(1) == 51, "unbin uses updated live data");
  key(kKey_m);
  require(live->Integral() == 0, "clearing gates clears open view");
  gate(0, 1, kKey_a);
  require(source->GetLive() == live && live->GetBinContent(1) == 32, "new add gate resumes same live view");
  delete output;
  gate(2, 3, kKey_a);
  require(gROOT->GetListOfCanvases()->Last() == &input, "gate edit leaves closed view closed");
  key(kKey_P);
  require(source->GetLive() == live && live->GetBinContent(1) == 72, "P reopens with current gates");
  delete gROOT->GetListOfCanvases()->Last();
}

} // namespace

int main() {
  gROOT->SetBatch();
  checkLiveProjection();
  checkLiveGateEdits();
  GH2D matrix = makeMatrix();

  std::unique_ptr<GH1D> px(matrix.ProjectionX(0.25, 1.75));
  require(px != nullptr, "ProjectionX should return a histogram");
  require(px->GetParent() == &matrix, "ProjectionX should remember parent");
  require(px->TestBit(GH1D::kProjectionX), "ProjectionX should mark axis bit");
  requireNear(px->GetBinContent(1), 230.0, 1e-12, "ProjectionX bin 1");
  requireNear(px->GetBinContent(2), 430.0, 1e-12, "ProjectionX bin 2");
  requireNear(px->GetBinContent(3), 630.0, 1e-12, "ProjectionX bin 3");

  std::unique_ptr<GH1D> py(matrix.ProjectionY(1.25, 2.75));
  require(py != nullptr, "ProjectionY should return a histogram");
  require(py->GetParent() == &matrix, "ProjectionY should remember parent");
  require(!py->TestBit(GH1D::kProjectionX), "ProjectionY should clear axis bit");
  requireNear(py->GetBinContent(1), 520.0, 1e-12, "ProjectionY bin 1");
  requireNear(py->GetBinContent(2), 540.0, 1e-12, "ProjectionY bin 2");
  requireNear(py->GetBinContent(3), 560.0, 1e-12, "ProjectionY bin 3");

  std::unique_ptr<GH1D> bgsub(matrix.ProjectionX(0.25, 1.75, 2.25, 2.75));
  require(bgsub != nullptr, "background-subtracted ProjectionX should return a histogram");
  requireNear(bgsub->GetBinContent(1), 100.0, 1e-12, "ProjectionX bgsub bin 1");
  requireNear(bgsub->GetBinContent(2), 200.0, 1e-12, "ProjectionX bgsub bin 2");
  requireNear(bgsub->GetBinContent(3), 300.0, 1e-12, "ProjectionX bgsub bin 3");
  return 0;
}
