#include <GH1D.h>
#include <GH2D.h>
#include <GCommands.h>
#include <GGuiHistory.h>
#include <KeySymbols.h>
#include <TCanvas.h>
#include <TBufferFile.h>
#include <TROOT.h>
#include <TSpectrum2.h>
#include <cmath>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
void check(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}

void key(GH1D& h, int symbol) {
  GInteractionInfo info;
  info.py = symbol;
  check(GRootInteractHistKeyPress(&h,info) && info.modified,"histogram key dispatch");
}

void backgroundKeys() {
  GGuiHistory::SetEnabled(false);
  GH1D h("key_test","",129,0,129);
  for (int i=0; i<h.GetNcells(); ++i) {
    h.SetBinContent(i,10+i%5+(i>=33 && i<=37 ? 58 : 0));
    h.SetBinError(i,2.+0.1*i);
  }
  h.SetBackground(2);
  h.SetBit(GH1D::kProjectionX);
  TH1D raw(static_cast<const TH1D&>(h));
  key(h,kKey_B);
  TH1D net(static_cast<const TH1D&>(h));
  TH1D coarse(net);
  coarse.Rebin(2);
  auto matches = [&](const TH1D& expected, bool removed) {
    check(h.GetNbinsX()==expected.GetNbinsX() && h.TestBit(GH1D::kBackgroundRemoved)==removed,
          "binning and subtraction state");
    check(h.TestBit(GH1D::kProjectionX),"keep projection axis");
    for (int i=0; i<h.GetNcells(); ++i)
      check(std::abs(h.GetBinContent(i)-expected.GetBinContent(i))<1e-9 &&
            std::abs(h.GetBinError(i)-expected.GetBinError(i))<1e-9,"key counts and errors");
  };
  key(h,kKey_q);
  matches(net,true);
  h.GetXaxis()->SetRangeUser(16.,80.);
  key(h,kKey_w);
  key(h,kKey_w);
  key(h,kKey_q);
  matches(coarse,true);
  key(h,kKey_q);
  matches(net,true);
  check(h.GetXaxis()->GetFirst()==17 && h.GetXaxis()->GetLast()==80,"unbin keeps zoom");
  key(h,kKey_w);
  key(h,kKey_B);
  TH1D coarseRaw(raw);
  coarseRaw.Rebin(2);
  matches(coarseRaw,false);

  // Start subtraction at coarse resolution, then return to original channels.
  key(h,kKey_B);
  key(h,kKey_q);
  matches(net,true);
  key(h,kKey_B);
  matches(raw,false);
}

void rectangular(int nx, int ny) {
  GH2D m("rect","",nx,0,nx,ny,0,ny);
  std::vector<std::vector<double>> reference(nx,std::vector<double>(ny));
  std::vector<double*> columns;
  for (int x=0; x<nx; ++x) {
    columns.push_back(reference[x].data());
    for (int y=0; y<ny; ++y) {
      reference[x][y] = 1+(7*x+3*y*y)%19;
      m.SetBinContent(x+1,y+1,reference[x][y]);
    }
  }
  TSpectrum2 estimator;
  check(!estimator.Background(columns.data(),nx,ny,2,1,0,0),"ROOT reference");
  std::unique_ptr<GH2D> bg(m.GetBackground(2,1,false)), smooth(m.GetBackground(2,1,true));
  check(bg && smooth && !bg->GetDirectory(),"detached background");
  bool different = false;
  for (int x=0; x<nx; ++x)
    for (int y=0; y<ny; ++y) {
      check(bg->GetBinContent(x+1,y+1)==reference[x][y],"rectangular axes");
      different |= smooth->GetBinContent(x+1,y+1)!=reference[x][y];
    }
  check(different,"smoothing switch");
  check(!m.GetBackground(nx,1,false),"invalid window");
}
}

int main() {
  gROOT->SetBatch();
  TCanvas canvas;
  GH1D h("spectrum","",128,0,128);
  for (int i=1; i<=128; ++i) h.SetBinContent(i, i>=55 && i<=66 ? 80 : 10);
  h.Rebin(2);
  h.GetXaxis()->SetRange(10,45);
  h.Draw();
  h.SetBackground(1,"BackIncreasingWindow nosmoothing");
  TH1* configured = h.GetBackground();
  check(configured && configured->GetBinContent(30)==160,"one-iteration plateau");
  h.ShowBackground();
  check(h.GetBackground()==configured && canvas.GetListOfPrimitives()->FindObject(configured),"show configured");
  h.ShowBackground();
  check(!canvas.GetListOfPrimitives()->FindObject(configured),"hide overlay");
  h.SetBinContent(0,5);
  h.SetBinError(30,2.3);
  TH1D before(static_cast<const TH1D&>(h));
  h.ToggleBackground();
  check(h.TestBit(GH1D::kBackgroundRemoved) && h.GetBinContent(30)==0,"subtract configured");
  TBufferFile output(TBuffer::kWrite);
  output.WriteObject(&h);
  TBufferFile input(TBuffer::kRead,output.Length(),output.Buffer(),false);
  std::unique_ptr<GH1D> saved(static_cast<GH1D*>(input.ReadObjectAny(GH1D::Class())));
  check(saved && saved->TestBit(GH1D::kBackgroundRemoved),"read subtracted spectrum");
  saved->ToggleBackground();
  check(saved->GetBinContent(30)==160 && saved->GetBinError(30)==before.GetBinError(30),
        "restore after ROOT round trip");
  h.ToggleBackground();
  check(!h.TestBit(GH1D::kBackgroundRemoved) && h.GetNbinsX()==64 &&
        h.GetXaxis()->GetFirst()==10 && h.GetXaxis()->GetLast()==45,"restore binning and zoom");
  check(h.GetEntries()==before.GetEntries(),"restore entries");
  for (int i=0; i<h.GetNcells(); ++i)
    check(h.GetBinContent(i)==before.GetBinContent(i) && h.GetBinError(i)==before.GetBinError(i),
          "restore filled counts and errors");
  h.SetBinContent(1,4);
  h.ShowBackground();
  check(h.GetBackground()->GetBinContent(1)==4 && h.GetBackground()->GetBinContent(30)==160,
        "updated counts retain configured window");
  rectangular(15,7);
  rectangular(7,15);
  backgroundKeys();
}
