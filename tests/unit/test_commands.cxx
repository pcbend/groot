#include <cmath>
#include <cstdlib>
#include <iostream>

#include <KeySymbols.h>

#include <GCommands.h>
#include <GCanvas.h>
#include <TEnv.h>
#include <TROOT.h>
#include <GH1D.h>
#include <GMarker.h>
#include <GGuiHistory.h>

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

void addPrimaryMarker(TH1* hist, double x) {
  auto* marker = new GMarker;
  marker->AddTo(hist, x);
}

class CountPaints : public TH2D {
public:
  using TH2D::TH2D;
  int paints = 0;
  void Paint(Option_t* opt) override { ++paints; TH2D::Paint(opt); }
};

void checkCanvasUpdates() {
  GCanvas matrixCanvas("matrix_canvas","matrix",400,300);
  TH2D raw("raw","raw",8,0,8,8,0,8);
  raw.SetBinContent(2,3,-5);
  gEnv->SetValue("GH2D.DrawOption","colz2");
  raw.Draw();
  require(std::string(raw.GetDrawOption())=="colz2","use configured option for prompt TH2D");
  raw.Draw("box");
  require(std::string(raw.GetDrawOption())=="box","preserve explicit matrix option");
  raw.SetOption("lego");
  raw.Draw();
  require(std::string(raw.GetDrawOption()).empty(),"defer to histogram's stored option");
  require(raw.GetBinContent(2,3)==-5,"display preserves signed bins");
  GInteractionInfo unused;
  unused.py = kKey_w;
  GRootInteractHistKeyPress(&raw, unused);
  require(!unused.modified,"1D rebin key does not repaint a matrix");

  CountPaints counter("counter","counter",8,0,8,8,0,8);
  counter.Draw("colz2");
  matrixCanvas.Update();
  const int before = counter.paints;
  require(before>0,"matrix was painted");

  GCanvas spectra("spectra","spectra",400,300);
  spectra.Divide(2,1);
  TH1D a("a","a",32,0,32), b("b","b",32,0,32);
  spectra.cd(1);
  a.GetXaxis()->SetRange(1,8);
  a.Draw();
  spectra.cd(2);
  b.Draw();
  spectra.Update();
  spectra.cd(1);
  require(spectra.HandleArrowPress(kArrowKeyPress,kKey_Right,0,0),"pan handled");
  require(a.GetXaxis()->GetFirst()>1 && b.GetXaxis()->GetFirst()==1,"pan active pad");
  spectra.SetLockPads();
  spectra.HandleArrowPress(kArrowKeyPress,kKey_Right,0,0);
  require(a.GetXaxis()->GetFirst()==b.GetXaxis()->GetFirst(),"pan linked pads");
  require(counter.paints==before,"panning does not repaint unrelated matrix");
}

} // namespace

int main() {
  GGuiHistory::SetEnabled(false);
  gROOT->SetBatch();
  checkCanvasUpdates();

  GH1D hist("h", "h", 10, 0.0, 10.0);
  hist.SetDirectory(nullptr);
  for(int bin = 1; bin <= hist.GetNbinsX(); ++bin)
    hist.SetBinContent(bin, bin);

  addPrimaryMarker(&hist, 2.2);
  addPrimaryMarker(&hist, 6.8);
  require(GMarker::Get(&hist, GMarkerType::kPrimary).size() == 2, "markers added");

  GInteractionInfo zoom;
  zoom.py = kKey_e;
  require(GRootInteractHistKeyPress(&hist, zoom), "zoom key dispatch");
  require(zoom.modified, "zoom should mark interaction modified");
  requireNear(hist.GetXaxis()->GetBinLowEdge(hist.GetXaxis()->GetFirst()), 2.0, 1e-12,
              "zoom lower edge");
  requireNear(hist.GetXaxis()->GetBinUpEdge(hist.GetXaxis()->GetLast()), 6.0, 1e-12,
              "zoom upper edge");
  require(GMarker::Get(&hist, GMarkerType::kPrimary).empty(), "zoom should remove markers");

  addPrimaryMarker(&hist, 1.0);
  addPrimaryMarker(&hist, 8.0);
  GInteractionInfo remove;
  remove.py = kKey_m;
  require(GRootInteractHistKeyPress(&hist, remove), "remove marker key dispatch");
  require(remove.modified, "remove markers should mark interaction modified");
  require(GMarker::Get(&hist, GMarkerType::kAll).empty(), "m should remove markers");
  return 0;
}
