
#include<GH2D.h>
#include<GH1D.h>

#include<TVirtualPad.h>

#include<TSpectrum2.h>
#include<TSpectrum.h>

#include<TEnv.h>
#include<algorithm>
#include<array>
#include<memory>
#include<numeric>
#include<stdexcept>
#include<vector>

GH2D::GH2D() : TH2D() { }
GH2D::GH2D(std::string name,int nbinsx,double xlow,double xup
                        ,int nbinsy,double ylow,double yup) :
      GH2D(name.c_str(),name.c_str(),nbinsx,xlow,xup,nbinsy,ylow,yup) { }

GH2D::GH2D(std::string name,int nbinsx,const double *xbins
                        ,int nbinsy,double ylow,double yup) : 
      GH2D(name.c_str(),name.c_str(),nbinsx,xbins,nbinsy,ylow,yup) { }

GH2D::GH2D(std::string name,int nbinsx,double xlow,double xup
                        ,int nbinsy,const double *ybins) : 
      GH2D(name.c_str(),name.c_str(),nbinsx,xlow,xup,nbinsy,ybins) { }

GH2D::GH2D(std::string name,int nbinsx,const double *xbins
                        ,int nbinsy,const double *ybins) : 
      GH2D(name.c_str(),name.c_str(),nbinsx,xbins,nbinsy,ybins) { }

GH2D::GH2D(std::string name,int nbinsx,const float  *xbins
                        ,int nbinsy,const float  *ybins) : 
      GH2D(name.c_str(),name.c_str(),nbinsx,xbins,nbinsy,ybins) { }

GH2D::GH2D(const char *name,const char *title,int nbinsx,double xlow,double xup
                                          ,int nbinsy,double ylow,double yup) :
      TH2D(name,title,nbinsx,xlow,xup,nbinsy,ylow,yup) { }

GH2D::GH2D(const char *name,const char *title,int nbinsx,const double *xbins
                                          ,int nbinsy,double ylow,double yup) : 
      TH2D(name,title,nbinsx,xbins,nbinsy,ylow,yup) { }

GH2D::GH2D(const char *name,const char *title,int nbinsx,double xlow,double xup
                                          ,int nbinsy,const double *ybins) : 
      TH2D(name,title,nbinsx,xlow,xup,nbinsy,ybins) { }

GH2D::GH2D(const char *name,const char *title,int nbinsx,const double *xbins
                                          ,int nbinsy,const double *ybins) : 
      TH2D(name,title,nbinsx,xbins,nbinsy,ybins) { }

GH2D::GH2D(const char *name,const char *title,int nbinsx,const float  *xbins
                                          ,int nbinsy,const float  *ybins) : 
      TH2D(name,title,nbinsx,xbins,nbinsy,ybins) { }

GH2D::GH2D(const TMatrixDBase &m) : TH2D(m) { }
 
//GH2D::GH2D(const GH2D &h2d);
GH2D::GH2D(const TH2D &h2d) : TH2D(h2d) { } 

GH2D::GH2D(const TH2F &h2f) { h2f.Copy(*this); } 

GH2D::GH2D(const TH2 *h2) { if(h2) h2->Copy(*this); }  

GH2D::~GH2D() { }



void GH2D::Draw(Option_t *opt) {
  TH2D::Draw(opt);
} 

TH1* GH2D::DrawCopy(Option_t *opt, const char *name_postfix) const {
  return TH2D::DrawCopy(opt,name_postfix);
} 

TH1* GH2D::DrawNormalized(Option_t *opt, double norm) const {
  return TH2D::DrawNormalized(opt,norm);
} 



namespace {

std::unique_ptr<GH2D> EmptyBackground(const GH2D& source, const char* suffix) {
  TDirectory::TContext detached(nullptr);
  auto result = std::make_unique<GH2D>(static_cast<const TH2D&>(source));
  result->SetName(Form("%s_%s", source.GetName(), suffix));
  result->Reset();
  if (!result->GetSumw2N()) result->Sumw2(); // The model has no independent Poisson variance.
  return result;
}

double LocalMedian(const std::vector<double*>& columns, int ny, int x, int y) {
  std::array<double,9> neighbors;
  auto end = neighbors.begin();
  for (int dx = -1; dx <= 1; ++dx) {
    int ix = std::clamp(x + dx, 0, static_cast<int>(columns.size()) - 1);
    for (int dy = -1; dy <= 1; ++dy) {
      double value = columns[ix][std::clamp(y + dy, 0, ny - 1)];
      if (value != 0) *end++ = value;
    }
  }
  if (end == neighbors.begin()) return 0;
  auto mid = neighbors.begin() + (end - neighbors.begin()) / 2;
  std::nth_element(neighbors.begin(), mid, end);
  return *mid;
}

bool SameEnergyAxis(const TAxis& a, const TAxis& b) {
  if (a.GetNbins() != b.GetNbins()) return false;
  for (int i = 1; i <= a.GetNbins()+1; ++i)
    if (a.GetBinLowEdge(i) != b.GetBinLowEdge(i)) return false;
  return true;
}

bool MirrorCountsAgree(double a, double b) {
  return std::isfinite(a) && std::isfinite(b) &&
         std::abs(a-b) <= 1e-10 * std::max({1., std::abs(a), std::abs(b)});
}

} // namespace

GH2D *GH2D::GetBackground(int nIterX,int nIterY,bool doSmoothing) const {
  const int nx = GetNbinsX(), ny = GetNbinsY();
  if (nIterX < 1 || nIterY < 1 || nIterX > (nx-1)/2 || nIterY > (ny-1)/2) {
    Error("GetBackground", "SNIP windows must be positive and fit within each axis");
    return nullptr;
  }
  // TSpectrum2 indexes the first dimension by X, including on rectangular matrices.
  std::vector<double> data(static_cast<size_t>(nx) * ny);
  std::vector<double*> columns(nx);
  for (int x = 0; x < nx; ++x) {
    columns[x] = data.data() + static_cast<size_t>(x) * ny;
    for (int y = 0; y < ny; ++y) columns[x][y] = GetBinContent(x+1,y+1);
  }
  TSpectrum2 estimator;
  if (const char* error = estimator.Background(columns.data(), nx, ny, nIterX, nIterY,
                           TSpectrum2::kBackIncreasingWindow, TSpectrum2::kBackSuccessiveFiltering)) {
    Error("GetBackground", "%s", error);
    return nullptr;
  }
  auto result = EmptyBackground(*this, "background");
  for (int y = 0; y < ny; ++y)
    for (int x = 0; x < nx; ++x)
      result->SetBinContent(x+1, y+1, doSmoothing ? LocalMedian(columns,ny,x,y) : columns[x][y]);
  return result.release();
}

GH2D *GH2D::GetSymmetricBackground(int iterations, const TH1 *continuum) const {
  const int n = GetNbinsX();
  if (!SameEnergyAxis(*GetXaxis(), *GetYaxis()) ||
      (continuum && (continuum->GetDimension() != 1 ||
                     !SameEnergyAxis(*GetXaxis(), *continuum->GetXaxis())))) {
    Error("GetSymmetricBackground", "Matrix and continuum must share the same energy bin edges");
    return nullptr;
  }
  if (!continuum && (iterations < 1 || iterations > (n-1)/2)) {
    Error("GetSymmetricBackground", "Invalid projection SNIP window");
    return nullptr;
  }
  std::vector<double> projection(n, 0.);
  for (int y = 0; y < n; ++y) {
    for (int x = 0; x <= y; ++x) {
      double a = GetBinContent(x+1,y+1), b = GetBinContent(y+1,x+1);
      if (a < 0 || b < 0 || !MirrorCountsAgree(a,b)) {
        Error("GetSymmetricBackground", "Expected finite nonnegative, mirrored counts at (%d,%d)", x+1,y+1);
        return nullptr;
      }
      projection[x] += a;
      if (x != y) projection[y] += b;
    }
  }
  double total = std::accumulate(projection.begin(), projection.end(), 0.);
  if (!(total > 0) || !std::isfinite(total)) {
    Error("GetSymmetricBackground", "Expected a positive finite matrix integral");
    return nullptr;
  }
  auto base = projection;
  if (continuum) {
    for (int i = 0; i < n; ++i) base[i] = continuum->GetBinContent(i+1);
  } else {
    TSpectrum estimator;
    const char* error = estimator.Background(base.data(), n, iterations, TSpectrum::kBackIncreasingWindow,
        TSpectrum::kBackOrder2, false, TSpectrum::kBackSmoothing3, false);
    if (error) {
      Error("GetSymmetricBackground", "%s", error);
      return nullptr;
    }
  }
  for (int i = 0; i < n; ++i) {
    if (!std::isfinite(base[i]) || base[i] < 0 || base[i] > projection[i]) {
      Error("GetSymmetricBackground", "Continuum outside the measured projection in bin %d", i+1);
      return nullptr;
    }
  }
  auto result = EmptyBackground(*this, "symmetric_background");
  // Radford, NIM A361 (1995), Eq. 3: continuum-continuum plus both peak-continuum terms.
  for (int y = 0; y < n; ++y) {
    for (int x = 0; x <= y; ++x) {
      double value = base[x]*(projection[y]/total) + (projection[x]-base[x])*(base[y]/total);
      result->SetBinContent(x+1,y+1,value);
      if (x != y) result->SetBinContent(y+1,x+1,value);
    }
  }
  return result.release();
}

std::vector<GCoincidencePair> GH2D::CoincidencePairs(
    const std::vector<std::pair<double,double>>& windows, const TH2& background) const {
  const auto& axis = *GetXaxis();
  if (!SameEnergyAxis(axis,*GetYaxis()) || !SameEnergyAxis(axis,*background.GetXaxis()) ||
      !SameEnergyAxis(axis,*background.GetYaxis()))
    throw std::invalid_argument("CoincidencePairs requires matching calibrated energy axes");

  std::vector<std::pair<int,int>> bins;
  for (const auto& [low,high] : windows) {
    if (!(axis.GetXmin() <= low && low < high && high <= axis.GetXmax()))
      throw std::invalid_argument("Energy window outside the matrix or empty");
    int first = axis.FindFixBin(low), last = axis.FindFixBin(std::nextafter(high,low));
    for (const auto& [start,end] : bins)
      if (first <= end && start <= last) throw std::invalid_argument("Energy windows share bins");
    bins.emplace_back(first,last);
  }
  std::vector<GCoincidencePair> pairs;
  for (size_t i = 0; i < bins.size(); ++i) {
    for (size_t j = i+1; j < bins.size(); ++j) {
      GCoincidencePair pair{static_cast<int>(i),static_cast<int>(j),0.,0.,0.,0.};
      double variance = 0.;
      for (int y = bins[j].first; y <= bins[j].second; ++y) {
        for (int x = bins[i].first; x <= bins[i].second; ++x) {
          double counts = GetBinContent(x,y), bg = background.GetBinContent(x,y);
          if (!MirrorCountsAgree(counts,GetBinContent(y,x)) || !MirrorCountsAgree(bg,background.GetBinContent(y,x)))
            throw std::invalid_argument("Pair window contains asymmetric or nonfinite matrix data");
          pair.gross += counts;
          pair.background += bg;
          double error = GetBinError(x,y);
          variance += error*error;
        }
      }
      pair.net = pair.gross - pair.background;
      pair.countingError = std::sqrt(variance);
      pairs.push_back(pair);
    }
  }
  return pairs;
}




void GH2D::Paint(Option_t *opt) {
  TString sopt(opt);
  if(sopt.Length()==0)  
    sopt.Append(gEnv->GetValue("GH2D.DrawOption", ""));
  TH2D::Paint(sopt.Data());
  return;
}

GH1D* GH2D::ProjectionX(double low,double up,Option_t *option) { 
  GH1D* projection=0;
  if(low>up) std::swap(low,up);
  //current x-range ;
  double first = GetXaxis()->GetBinLowEdge(GetXaxis()->GetFirst());
  double last  = GetXaxis()->GetBinUpEdge(GetXaxis()->GetLast());
 
  //unzoom y - otherwise the projection will be truncated.
  if(gPad)
    GetXaxis()->UnZoom();

  int blow,bup;
  if(low!=low) 
    blow = GetYaxis()->GetFirst();
  else 
    blow = GetYaxis()->FindBin(low);
  if(up!=up) 
    bup  = GetYaxis()->GetLast();
  else
    bup  = GetYaxis()->FindBin(up);

  std::string pname      = Form("%s_x_%i_%i",GetName(),blow,bup);
  std::string pname_temp = Form("%s_x_%i_%i_temp",GetName(),blow,bup);
  //projection = new GH1D(*(dynamic_cast<TH2D*>(this)->ProjectionX(pname.c_str(),blow,bup)));
  TH1D* temp = TH2D::ProjectionX(pname_temp.c_str(),blow,bup);
  projection = new GH1D(*temp);
  projection->SetNameTitle(pname.c_str(),pname.c_str());
  temp->Delete();
  projection->SetParent(this);  
  projection->SetBit(GH1D::kProjectionX,true);

  if(gPad) {
  //reset x axis.
    GetXaxis()->SetRangeUser(first,last);        
    projection->GetXaxis()->SetRangeUser(first,last);        
  }
  fProjections.Add(projection);
  return projection;
}    

GH1D* GH2D::ProjectionX(double low, double up, double bg_low, double bg_high, Option_t *opt) {
  if(low > up) std::swap(low,up);
  if(bg_low > bg_high) std::swap(bg_low,bg_high);

  int blow,bup,bbglow,bbgup;
  blow = GetYaxis()->FindBin(low);
  bup  = GetYaxis()->FindBin(up);
  bbglow = GetYaxis()->FindBin(bg_low);
  bbgup  = GetYaxis()->FindBin(bg_high);
  GH1D *add = ProjectionX(low,up,opt);
  GH1D *sub = ProjectionX(bg_low,bg_high,opt);
  
  std::string pname = Form("%s_x_%i_%i_%i_%i",GetName(),blow,bup,bbglow,bbgup);
  add->SetNameTitle(pname.c_str(),pname.c_str());
  // Projection construction preserves the user-defined gates. A future,
  // explicit background-normalization option can scale this subtraction.
  add->Add(sub,-1.0);
  fProjections.Remove(sub);
  delete sub;

  return add;
}

bool GH2D::FillProjectionX(GH1D& dest,double low, double up, double bgLow, double bgHigh, Option_t *opt) const {
  
  const auto* yAxis = GetYaxis();
  
  const int nx = GetNbinsX();
  if (!std::isfinite(low) || !std::isfinite(up) || dest.GetNbinsX() != nx) return false;


  if(low > up) std::swap(low,up);

  const int addFirst = GetYaxis()->FindFixBin(low);
  const int addLast  = GetYaxis()->FindFixBin(up);
 
  int subFirst = 1;
  int subLast  = 0;
  if (std::isfinite(bgLow) && std::isfinite(bgHigh)) {
    if (bgLow > bgHigh) std::swap(bgLow, bgHigh);
    subFirst = yAxis->FindFixBin(bgLow);
    subLast  = yAxis->FindFixBin(bgHigh);
  }
  
  if (dest.GetSumw2N() == 0) dest.Sumw2();

  for (int bx = 0; bx <= nx + 1; ++bx) {
    double counts = 0.0;
    double variance = 0.0;

    auto accumulate = [&](int by, double sign) {
      const int bin = GetBin(bx, by);
      counts += sign * GetBinContent(bin);
      const double error = GetBinError(bin);
      variance += error * error;
    };

    // Shared bins cancel in both counts and variance.
    for (int by = addFirst; by <= addLast; ++by) {
      if (by < subFirst || by > subLast)
        accumulate(by, +1.0);
    }
    for (int by = subFirst; by <= subLast; ++by) {
      if (by < addFirst || by > addLast)
        accumulate(by, -1.0);
    }

    dest.SetBinContent(bx, counts);
    dest.SetBinError(bx, std::sqrt(variance));
  }

  dest.ResetStats();
  return true;
}

bool GH2D::FillProjectionY(GH1D& dest,double low, double up, double bgLow, double bgHigh, Option_t *opt) const {

  const auto* xAxis = GetXaxis();

  const int ny = GetNbinsY();
  if (!std::isfinite(low) || !std::isfinite(up) || dest.GetNbinsX() != ny) return false;


  if(low > up) std::swap(low,up);

  const int addFirst = xAxis->FindFixBin(low);
  const int addLast  = xAxis->FindFixBin(up);

  int subFirst = 1;
  int subLast  = 0;
  if (std::isfinite(bgLow) && std::isfinite(bgHigh)) {
    if (bgLow > bgHigh) std::swap(bgLow, bgHigh);
    subFirst = xAxis->FindFixBin(bgLow);
    subLast  = xAxis->FindFixBin(bgHigh);
  }
  
  if (dest.GetSumw2N() == 0) dest.Sumw2();

  for (int by = 0; by <= ny + 1; ++by) {
    double counts = 0.0;
    double variance = 0.0;

    auto accumulate = [&](int bx, double sign) {
      const int bin = GetBin(bx, by);
      counts += sign * GetBinContent(bin);
      const double error = GetBinError(bin);
      variance += error * error;
    };
  
    // Shared bins cancel in both counts and variance.
    for (int bx = addFirst; bx <= addLast; ++bx) {
      if (bx < subFirst || bx > subLast)
        accumulate(bx, +1.0);
    }
    for (int bx = subFirst; bx <= subLast; ++bx) {
      if (bx < addFirst || bx > addLast)
        accumulate(bx, -1.0);
    }

    dest.SetBinContent(by, counts);
    dest.SetBinError(by, std::sqrt(variance));
  }

  dest.ResetStats();
  return true;
}





GH1D* GH2D::ProjectionY(double low,double up,Option_t *option) { 
  GH1D* projection=0;
  if(low>up) std::swap(low,up);
  //current y-range ;
  double first = GetYaxis()->GetBinLowEdge(GetYaxis()->GetFirst());
  double last  = GetYaxis()->GetBinUpEdge(GetYaxis()->GetLast());
 
  //unzoom y - otherwise the projection will be truncated.
  GetYaxis()->UnZoom();

  int blow,bup;
  if(low!=low) 
    blow = GetXaxis()->GetFirst();
  else 
    blow = GetXaxis()->FindBin(low);
  if(up!=up) 
    bup  = GetXaxis()->GetLast();
  else
    bup  = GetXaxis()->FindBin(up);

  std::string pname = Form("%s_y_%i_%i",GetName(),blow,bup);
  projection = new GH1D(*(dynamic_cast<TH2D*>(this)->ProjectionY(pname.c_str(),blow,bup)));
  projection->SetParent(this);  
  projection->SetBit(GH1D::kProjectionX,false);

  //reset y axis.
  GetYaxis()->SetRangeUser(first,last);        
  projection->GetXaxis()->SetRangeUser(first,last);        
  fProjections.Add(projection);

  return projection;
} 

GH1D* GH2D::ProjectionY(double low, double up, double bg_low, double bg_high, Option_t *opt) {
  if(low > up) std::swap(low,up);
  if(bg_low > bg_high) std::swap(bg_low,bg_high);

  int blow,bup,bbglow,bbgup;
  blow = GetXaxis()->FindBin(low);
  bup  = GetXaxis()->FindBin(up);
  bbglow = GetXaxis()->FindBin(bg_low);
  bbgup  = GetXaxis()->FindBin(bg_high);

  GH1D *add = ProjectionY(low,up,opt);
  GH1D *sub = ProjectionY(bg_low,bg_high,opt);
  
  std::string pname = Form("%s_y_%i_%i_%i_%i",GetName(),blow,bup,bbglow,bbgup);
  add->SetNameTitle(pname.c_str(),pname.c_str());
  // Projection construction preserves the user-defined gates. A future,
  // explicit background-normalization option can scale this subtraction.
  add->Add(sub,-1.0);
  fProjections.Remove(sub);
  delete sub;

  return add;
}



GH1D* GH2D::Next(const GH1D* current) const { 
  printf("in Next, current = %p\n",current);

 if(!current)
  return 0;
 if(fProjections.GetEntries()==0)
   return 0;
 TObject *obj = fProjections.FindObject(current);
 if(!obj) 
   return 0;
 obj = fProjections.After(current);
 if(!obj)
   obj = fProjections.First();
 return dynamic_cast<GH1D*>(obj); 

}


GH1D* GH2D::Previous(const GH1D* current) const {

  if(!current)
    return 0;

 if(fProjections.GetEntries()==0)
   return 0;
 TObject *obj = fProjections.FindObject(current);
 if(!obj) 
   return 0;
 obj = fProjections.Before(current);
 if(!obj)
   obj = fProjections.Last();
 return dynamic_cast<GH1D*>(obj); 


  }
