#ifndef __GH2D_H__
#define __GH2D_H__

#include<TH2D.h>
#include<TObjArray.h>
#include <cmath>
#include <utility>
#include <vector>

class GH1D;

struct GCoincidencePair {
  int first, second; // Zero-based indices in the supplied list of energy windows
  double gross, background, net, countingError;
};

class GH2D : public TH2D {
  public:
    GH2D();
    GH2D(std::string name,int nbinsx,double xlow,double xup
                         ,int nbinsy,double ylow,double yup);
    GH2D(std::string name,int nbinsx,const double *xbins
                         ,int nbinsy,double ylow,double yup);
    GH2D(std::string name,int nbinsx,double xlow,double xup
                         ,int nbinsy,const double *ybins);
    GH2D(std::string name,int nbinsx,const double *xbins
                         ,int nbinsy,const double *ybins);
    GH2D(std::string name,int nbinsx,const float  *xbins
                         ,int nbinsy,const float  *ybins);
    
    GH2D(const char *name,const char *title,int nbinsx,double xlow,double xup
                                           ,int nbinsy,double ylow,double yup);
    GH2D(const char *name,const char *title,int nbinsx,const double *xbins
                                           ,int nbinsy,double ylow,double yup);
    GH2D(const char *name,const char *title,int nbinsx,double xlow,double xup
                                           ,int nbinsy,const double *ybins);
    GH2D(const char *name,const char *title,int nbinsx,const double *xbins
                                           ,int nbinsy,const double *ybins);
    GH2D(const char *name,const char *title,int nbinsx,const float  *xbins
                                           ,int nbinsy,const float  *ybins);
    
    GH2D(const TMatrixDBase &m);
    //GH2D(const GH2D &h2d);
    GH2D(const TH2D &h2d);
    GH2D(const TH2F &h2f);
    GH2D(const TH2  *h2);
    virtual ~GH2D();
    
    
    void Draw(Option_t *opt="") override;
    TH1* DrawCopy(Option_t *opt="", const char *name_postfix="_copy") const override; 
    TH1* DrawNormalized(Option_t *opt="", double norm=1) const override; 
    
    GH2D *GetBackground(int nIterX=32,int nIterY=32,bool doSmoothing =true) const;
    GH2D *GetSymmetricBackground(int iterations=10, const TH1 *continuum=nullptr) const;
    std::vector<GCoincidencePair> CoincidencePairs(
        const std::vector<std::pair<double,double>>& windows, const TH2& background) const;
                        

    void Paint(Option_t *opt="") override;

    //TH1D* ProjectionX(const char *name="_px",int firstybin=0,int lastybin=-1, Option_t *option="") const;    
    //TH1D* ProjectionY(const char *name="_py",int firstybin=0,int lastybin=-1, Option_t *option="") const;    
    GH1D* ProjectionX(double low=sqrt(-1),double high=sqrt(-1), Option_t *option="");    
    GH1D* ProjectionX(double low, double up, double bg_low, double bg_high, Option_t *opt="");
    GH1D* ProjectionY(double low=sqrt(-1),double high=sqrt(-1), Option_t *option="");    
    GH1D* ProjectionY(double low, double up, double bg_low, double bg_high, Option_t *opt="");

    bool  FillProjectionX(GH1D &dest, double low, double high, 
                                      double bgLow=sqrt(-1), double bgHigh=sqrt(-1), Option_t *opt="") const;
    bool  FillProjectionY(GH1D &dest, double low, double high, 
                                      double bgLow=sqrt(-1), double bgHigh=sqrt(-1), Option_t *opt="") const;


    GH1D* Next(const GH1D*) const;
    GH1D* Previous(const GH1D*) const;

  private:
    TObjArray fProjections;    

  ClassDefOverride(GH2D,100)
};


#endif
