#include <GH2D.h>
#include <cmath>
#include <memory>
#include <stdexcept>

namespace {
void check(bool ok,const char* message) {
  if (!ok) throw std::runtime_error(message);
}
}

int main() {
  GH2D m("symmetric","",8,0,8,8,0,8);
  TH1D b("continuum","",8,0,8);
  for (int i=1; i<=8; ++i) {
    b.SetBinContent(i,16.);
    for (int j=1; j<=8; ++j) m.SetBinContent(i,j,2.);
  }
  m.SetBinContent(2,6,18.); m.SetBinContent(6,2,18.);
  m.GetXaxis()->SetRange(2,3);
  std::unique_ptr<GH2D> bg(m.GetSymmetricBackground(1,&b));
  std::unique_ptr<GH2D> automatic(m.GetSymmetricBackground(1));
  check(bg && automatic && !bg->GetDirectory(),"both estimators");
  // T=160, P[2]=P[6]=32, b=16. Radford Eq. 3 gives (1024-256)/160.
  check(std::abs(bg->GetBinContent(2,6)-4.8)<1e-10,"expected model value");
  for (int i=1; i<=8; ++i)
    for (int j=1; j<=8; ++j)
      check(bg->GetBinContent(i,j)==bg->GetBinContent(j,i) &&
            bg->GetBinContent(i,j)==automatic->GetBinContent(i,j),"mirror symmetry and SNIP");
  auto pairs=m.CoincidencePairs({{1,2},{5,6},{2,3}},*bg);
  check(pairs.size()==3 && pairs[0].first==0 && pairs[0].second==1,"unordered pairs");
  check(pairs[0].gross==18 && std::abs(pairs[0].net-13.2)<1e-10 &&
        std::abs(pairs[0].countingError-std::sqrt(18.))<1e-10,"single mirror counts and error");
  check(pairs[1].net<0,"retain negative yields");
  check(m.GetBinContent(2,6)==18 && m.GetXaxis()->GetFirst()==2,"untouched matrix and zoom");
  bool rejected=false;
  try { m.CoincidencePairs({{1,2},{1.5,3}},*bg); } catch(const std::invalid_argument&) { rejected=true; }
  check(rejected,"reject overlapping bins");
  m.SetBinContent(6,2,17);
  check(!m.GetSymmetricBackground(1),"reject asymmetric matrix");
}
