
#include <Histomatic.h>
//#include <utils.h>
#include <vector>

#include "TQObject.h"
#include <TROOT.h>
#include <TVirtualPad.h>
#include <TObjString.h>
#include <TH1.h>
#include <TH2.h>
#include <TFrame.h>
#include <THStack.h>
#include <TGraph.h>
#include <TCutG.h>
#include <TF1.h>
#include <TList.h>
#include <TStyle.h>
#include <TPad.h>
#include <TVirtualX.h>
#include <TGLabel.h>
#include <TColor.h>
#include <TGFrame.h>

//#include <GObjectManager.h>
#include <GObjectManager.h>
#include <GCanvas.h>
#include <GH1D.h>
#include <GH2D.h>

#include <GGlobals.h>
#include <GEventTimer.h>

#include <GCommands.h>

#include <GListTree.h>

#include <TEnv.h>
#include <cstring>

extern Histomatic *gHistomatic;

////////////////////

namespace {

TGGC& DrawComboTextGC(){
  static TGGC gc(TGTextLBEntry::GetDefaultGC());
  return gc;
  } 

Pixel_t GetPixelFromEnv(const char *key, const char *fallback) {
  const char *value = gEnv->GetValue(key, fallback);
  if(!value || !*value) {
    value = fallback;
  }

  if(!strcmp(value, "black")) {
    return TGFrame::GetBlackPixel();
  }
  if(!strcmp(value, "white")) {
    return TGFrame::GetWhitePixel();
  }

  Color_t color = value[0] == '#' ? TColor::GetColor(value)
                                  : TColor::GetColorByName(value);
  if(color < 0) {
    color = fallback && fallback[0] == '#'
          ? TColor::GetColor(fallback)
          : TColor::GetColorByName(fallback);
  }

  return color >= 0 ? TColor::Number2Pixel(color) : TGFrame::GetBlackPixel();
}

class LightComboEntry : public TGTextLBEntry {
  public:
    using TGTextLBEntry::TGTextLBEntry;
    Pixel_t GetForeground() const override {return GetPixelFromEnv("Gui.ForegroundColor", "#E8EAED");
    } 
  };


} // namespace

Histomatic *Histomatic::fInstance = 0;

////////////////////
////////////////////

GInfoPanel::GInfoPanel(const TGWindow* parent) 
  : TGGroupFrame(parent,"i am a title!") { //,
  //fObject(0),fPosition(0),fBin(0),fCounts(0),fMarker(0),fMode(0) {

    //fObject   = new TGLabel(this, "Object:");
    //fPosition = new TGLabel(this, "Cursor:");
    //fBin      = new TGLabel(this, "Bin:");
    //fCounts   = new TGLabel(this, "Counts:");
    //fMarker   = new TGLabel(this, "Marker:");
    //fMode     = new TGLabel(this, "Mode:");

    //AddFrame(fObject,   new TGLayoutHints(kLHintsExpandX, 4,4,2,2));
    //AddFrame(fPosition, new TGLayoutHints(kLHintsExpandX, 4,4,2,2));
    //AddFrame(fBin,      new TGLayoutHints(kLHintsExpandX, 4,4,2,2));
    //AddFrame(fCounts,   new TGLayoutHints(kLHintsExpandX, 4,4,2,2));
    //AddFrame(fMarker,   new TGLayoutHints(kLHintsExpandX, 4,4,2,2));
    //AddFrame(fMode,     new TGLayoutHints(kLHintsExpandX, 4,4,2,2));

 AddRow("Object",  "");
  AddRow("Cursor",  "");
  AddRow("Bin",     "");
  AddRow("Counts",  "");
  AddRow("Marker",  "");
  AddRow("Mode",    "");


  }

GInfoPanel::~GInfoPanel() { }

void GInfoPanel::ApplyThemeColors() {
  const Pixel_t background = GetPixelFromEnv("Gui.BackgroundColor", "#e0e0e0");
  const Pixel_t foreground = GetPixelFromEnv("Gui.ForegroundColor", "black");

  SetBackgroundColor(background);
  SetTextColor(foreground);
  for(auto *label : fLabels) {
    if(!label) {
      continue;
    }
    label->SetBackgroundColor(background);
    label->SetForegroundColor(foreground);
  }
}

void GInfoPanel::AddRow(const std::string &key, const std::string &value) {
  auto* row = new TGHorizontalFrame(this);

  auto* keyLabel = new TGLabel(row,Form("%s:",key.c_str()));
  auto* valLabel = new TGLabel(row,value.c_str());

  keyLabel->SetTextJustify(kTextLeft);
  valLabel->SetTextJustify(kTextRight);

  row->AddFrame(keyLabel, new TGLayoutHints(kLHintsLeft, 4, 10, 2, 2));
  row->AddFrame(valLabel, new TGLayoutHints(kLHintsExpandX, 4, 4, 2, 2));

  AddFrame(row, new TGLayoutHints(kLHintsExpandX));

  fRows[key] = valLabel;
  fLabels.push_back(keyLabel);
  fLabels.push_back(valLabel);
  ApplyThemeColors();
  return;
}


bool GInfoPanel::SetRow(const std::string &key, const std::string &value) {
  auto it = fRows.find(key);
  if (it == fRows.end()) {
    AddRow(key, value);
  } else {
    if (value == it->second->GetTitle()) return false;
    it->second->SetText(value.c_str());
  }
  return true;
}

void GInfoPanel::Update(const GInteractionInfo &info) {
  const bool valid = info.IsValid();
  bool changed = SetRow("Object", valid ? info.targetName : "");
  changed |= SetRow("Cursor", valid ? Form("x = %.3f", info.x) : "");
  changed |= SetRow("Counts", valid ? Form("%.3f", info.counts) : "");
  changed |= SetRow("Marker", "Primary");
  changed |= SetRow("Mode", "click=marker, Ctrl-click=fit/cut");
  if (changed) Layout();
}




////////////////////
////////////////////

//Histomatic::Histomatic() : TGMainFrame(gClient->GetRoot(),200,600) {   
Histomatic::Histomatic() : TGMainFrame(gClient->GetRoot(),350,780),
                           fVf(0),
                           fThemeTextGCsInitialized(false) {

  int width  = 350;
  int height = 780;

  GCanvas::InstallWindowCloseHandler();
  CreateWindow();
  this->SetWindowName("hist-o-matic");

  int dh = gClient->GetDisplayHeight();
  int dw = gClient->GetDisplayWidth();
  //printf("dh = %i\ndw = %i\n\n",dh,dw);

  Show(width,height);

  fEventTimer = new GEventTimer();
  fEventTimer->Start();

  //this->Move(dw-width*1.1,50);
}

void Histomatic::ApplyThemeColors() {
  const Pixel_t background = GetPixelFromEnv("Gui.BackgroundColor", "#e0e0e0");
  const Pixel_t foreground = GetPixelFromEnv("Gui.ForegroundColor", "black");
  const Pixel_t documentBackground = GetPixelFromEnv("Gui.DocumentBackgroundColor", "white");

  if(fDrawComboBox) {
    DrawComboTextGC().SetForeground(foreground);
    fDrawComboBox->SetBackgroundColor(documentBackground);
    auto* list = fDrawComboBox->GetListBox();
    list->ChangeBackground(documentBackground);
    for(Int_t id : {EDrawOption::eDrawNew, EDrawOption::eDrawSame, EDrawOption::eDrawStacked}) {
      if(auto* entry = list->GetEntry(id)) {
        entry->SetBackgroundColor(documentBackground);
        gClient->NeedRedraw(entry);
      }
    }
    TIter next(fDrawComboBox->GetList());
    while(auto* element = static_cast<TGFrameElement*>(next())) {
      if(auto* entry = dynamic_cast<TGTextLBEntry*>(element->fFrame)) {
        entry->SetBackgroundColor(documentBackground);
        gClient->NeedRedraw(entry);
      }
    }
    gClient->NeedRedraw(fDrawComboBox);
  }

  std::vector<TGFrame*> frames = {
    fVf,
    fButtonContainer,
    fButtonRow1,
    fButtonRow2,
    fDrawOptionContainer
  };
  for(auto *frame : frames) {
    if(frame) {
      frame->SetBackgroundColor(background);
    }
  }

  std::vector<TGTextButton*> buttons = {
    fButton1,
    fButton2,
    fButton3,
    fButton4,
    fButton5,
    fButton6,
    fButton7,
    fButton8,
    fDrawNormalized,
    fDrawColz,
    fLockPads
  };
  for(auto *button : buttons) {
    if(!button) {
      continue;
    }
    button->SetBackgroundColor(background);
    if(!fThemeTextGCsInitialized) {
      button->SetTextColor(foreground);
    } else {
      gVirtualX->SetForeground(button->GetNormGC(), foreground);
      gClient->NeedRedraw(button);
    }
  }
  fThemeTextGCsInitialized = true;

  if(fGListTree) {
    fGListTree->ApplyThemeColors();
  }
  if(fGListTreeCanvas) {
    fGListTreeCanvas->SetBackgroundColor(documentBackground);
    fGListTreeCanvas->GetViewPort()->SetBackgroundColor(documentBackground);
  }
  if(fInfoPanel) {
    fInfoPanel->ApplyThemeColors();
  }
  if(fStatusBar) {
    fStatusBar->SetBackgroundColor(background);
    fStatusBar->SetForegroundColor(foreground);
  }
}

Bool_t Histomatic::HandleConfigureNotify(Event_t *event) {
  Bool_t handled = TGMainFrame::HandleConfigureNotify(event);
  ApplyThemeColors();
  return handled;
}

Histomatic *Histomatic::Get() {
  if(!fInstance) fInstance = new Histomatic();
  gHistomatic = fInstance;
  return fInstance;
}

void Histomatic::Show(int width, int height) {
  //MoveResize(1,1,200,600);
  this->Resize(width,height);
  //SetWMPosition(1,1);
  //this->Resize(200,600);
  this->MapWindow();
}

Histomatic::~Histomatic() {
  if(gHistomatic == this)
    gHistomatic = 0;

  if(fEventTimer) {
    fEventTimer->Stop();
    delete fEventTimer;
  }

  delete fLH0;
  delete fLH1;
  delete fLH2;

  //TGMenuBar *fMenuBar;
  //TGHorizontalFrame *fTopMenuFrame;               
  //TGHorizontalFrame *fPreMenuFrame; 

  //TGPopupMenu       *fMenuFile;
  //TGPopupMenu       *fMenuHelp;     

  delete fButton1; 
  delete fButton2; 
  delete fButton3; 
  delete fButton4; 
  delete fButton5; 
  delete fButton6; 
  delete fButton7; 
  delete fButton8; 

  delete fDrawComboBox;
  delete fDrawColz;
  delete fDrawNormalized;

  delete fGListTree;
  delete fGListTreeCanvas;

  delete fInfoPanel;
  //delete fStatusBar;

  delete fButtonRow1;
  delete fButtonRow2;
  delete fButtonContainer;
  delete fDrawOptionContainer;

  delete fVf;
}

void Histomatic::CreateWindow() {

  if(fVf) {
    Show();
    return;
  }


  fVf = new TGVerticalFrame(this,100,100);

  fLH0 = new TGLayoutHints(kLHintsExpandX,0,0,0,0);
  fLH1 = new TGLayoutHints(kLHintsExpandX | kLHintsExpandY, 0, 0, 0, 0);
  fLH2 = new TGLayoutHints(kLHintsCenterX,5,5,3,4);

  //fTopMenuFrame = new TGHorizontalFrame(fVf,100,20);

  //fPreMenuFrame = new TGHorizontalFrame(fTopMenuFrame,0,20,kRaisedFrame);
  //fMenuBar  = new TGMenuBar(fPreMenuFrame,10,10,kHorizontalFrame);
  //fMenuFile = new TGPopupMenu(gClient->GetDefaultRoot());
  //fMenuFile->AddEntry("thing1",kThing1);
  //fMenuFile->AddEntry("thing2",kThing2);

  //fMenuHelp = new TGPopupMenu(fClient->GetRoot());
  //fMenuHelp->AddEntry("Send Help", kSendHelp);

  //fPreMenuFrame->AddFrame(fMenuBar, fLH1);
  //fTopMenuFrame->AddFrame(fPreMenuFrame, fLH0);

  fButtonContainer = new TGVerticalFrame(fVf,200,200);

  fButtonRow1 = new TGHorizontalFrame(fButtonContainer,10,10);
  fButton1 = new TGTextButton(fButtonRow1,"button1");
  fButton1->Connect("Clicked()","Histomatic",this,"buttonAction()");
  fButton2 = new TGTextButton(fButtonRow1,"button2");
  fButton2->Connect("Clicked()","Histomatic",this,"buttonAction()");
  fButton3 = new TGTextButton(fButtonRow1,"button3");
  fButton3->Connect("Clicked()","Histomatic",this,"buttonAction()");
  fButton4 = new TGTextButton(fButtonRow1,"CloseAll");
  fButton4->Connect("Clicked()","Histomatic",this,"closeAllCanvases()");
  fButtonRow1->AddFrame(fButton1,fLH1);
  fButtonRow1->AddFrame(fButton2,fLH1);
  fButtonRow1->AddFrame(fButton3,fLH1);
  fButtonRow1->AddFrame(fButton4,fLH1);

  fButtonRow2 = new TGHorizontalFrame(fButtonContainer,10,10);
  fButton5 = new TGTextButton(fButtonRow2,"button5");
  fButton5->Connect("Clicked()","Histomatic",this,"buttonAction()");
  fButton6 = new TGTextButton(fButtonRow2,"button6");
  fButton6->Connect("Clicked()","Histomatic",this,"buttonAction()");
  fButton7 = new TGTextButton(fButtonRow2,"button7");
  fButton7->Connect("Clicked()","Histomatic",this,"buttonAction()");
  fButton8 = new TGTextButton(fButtonRow2,"do Draw");
  fButton8->Connect("Clicked()","Histomatic",this,"doDraw()");


  fButtonRow2->AddFrame(fButton5,fLH1);
  fButtonRow2->AddFrame(fButton6,fLH1);
  fButtonRow2->AddFrame(fButton7,fLH1);
  fButtonRow2->AddFrame(fButton8,fLH1);

  fButtonContainer->AddFrame(fButtonRow1,fLH1);  
  fButtonContainer->AddFrame(fButtonRow2,fLH1);  

  fDrawOptionContainer = new TGHorizontalFrame(fVf,100,40);

//  fDrawComboBox = new TGComboBox(fDrawOptionContainer,100);
//  fDrawComboBox->AddEntry("new canvas ",EDrawOption::eDrawNew);
//  fDrawComboBox->AddEntry("same canvas",EDrawOption::eDrawSame);
//  fDrawComboBox->AddEntry("stacked    ",EDrawOption::eDrawStacked);
//  fDrawComboBox->Select(0);
  fDrawComboBox = new TGComboBox(fDrawOptionContainer, 100);

  auto addDrawEntry = [&](const char* text, Int_t id) {
    auto* entry = new LightComboEntry(fDrawComboBox->GetListBox()->GetContainer(),new TGString(text),id,DrawComboTextGC()());
    fDrawComboBox->AddEntry(entry, new TGLayoutHints(kLHintsExpandX));
  };
  
  addDrawEntry("new canvas",  EDrawOption::eDrawNew);
  addDrawEntry("same canvas", EDrawOption::eDrawSame);
  addDrawEntry("stacked",     EDrawOption::eDrawStacked);
  
  auto* topEntry = new LightComboEntry(fDrawComboBox,new TGString("new canvas"),EDrawOption::eDrawNew,DrawComboTextGC()());
  
  fDrawComboBox->SetTopEntry(topEntry, new TGLayoutHints(kLHintsExpandX | kLHintsExpandY));
  fDrawComboBox->Select(EDrawOption::eDrawNew);

  fDrawNormalized = new TGCheckButton(fDrawOptionContainer,"normalized",1);
  fDrawNormalized->SetState(kButtonUp);

  fDrawColz = new TGCheckButton(fDrawOptionContainer,"colz",1);
  fDrawColz->SetState(kButtonDown);

  fLockPads = new TGCheckButton(fDrawOptionContainer,"lock pads",1);
  fLockPads->SetState(kButtonUp);
  fLockPads->Connect("Clicked()","Histomatic",this,"doLockPads(TPad*)");
  //Connect("doLockPads()","Histomatic",this,"doLockPads()");
  //Connect("TCanvas","Picked()",this,"doLockPads()");
  TQObject::Connect("TCanvas","Picked(TPad*,TObject*,Int_t)","Histomatic",this,"doLockPads(TPad*)");
  /*
     Connect (const char *sender_class, 
     const char *signal, 
     const char *receiver_class, 
     void *receiver, c
     onst char *slot) */

  Pixel_t canvasBG = GetPixelFromEnv("Gui.DocumentBackgroundColor", "white");
  Pixel_t canvasFG = GetPixelFromEnv("Gui.DocumentForegroundColor", "black");


  fDrawOptionContainer->AddFrame(fDrawComboBox,fLH1);
  fDrawOptionContainer->AddFrame(fDrawNormalized,fLH1);
  fDrawOptionContainer->AddFrame(fDrawColz,fLH0);
  fDrawOptionContainer->AddFrame(fLockPads,fLH0);

  fGListTreeCanvas = new GListTreeCanvas(fVf,10,10);
  
  fGListTree = new GListTree(fGListTreeCanvas); 
  fGListTree->SetBackgroundColor(canvasBG);
  fGListTree->SetForegroundColor(canvasFG);

  //fGListTree->SetContainer(fGListTree);
  fGListTreeCanvas->GetViewPort()->SetBackgroundColor(canvasBG);


  fInfoPanel = new GInfoPanel(fVf);

  fStatusBar = new TGStatusBar(fVf,100,50);
  fStatusBar->SetParts(4);
  {
    //fStatusBar->SetText("I AM A STATUS BAR");
    SetStatusText("some junk",0);
  }

  fVf->AddFrame(fButtonContainer,fLH0);
  fVf->AddFrame(fDrawOptionContainer,fLH0);
  fVf->AddFrame(fGListTreeCanvas,fLH1);
  fVf->AddFrame(fInfoPanel,new TGLayoutHints(kLHintsExpandX,2,2,4,4));
  fVf->AddFrame(fStatusBar,fLH0);

  ApplyThemeColors();

  this->AddFrame(fVf,fLH1);
  this->MapSubwindows();
  this->Resize(this->GetDefaultSize());
}

void Histomatic::doLockPads(TPad *pad) {
  if(!gPad)
    return;
  if(!gPad->GetCanvas()->InheritsFrom(GCanvas::Class())) 
    return;

  //printf("pad = 0x%p\n",pad);
  //printf("gPad = 0x%p\n",gPad);


  if(pad!=gPad) { // in a new pad - set the button
    if(pad && pad->GetCanvas()->InheritsFrom(GCanvas::Class())) {
      fLockPads->SetState(((GCanvas*)pad->GetCanvas())->GetLockPads() ? kButtonDown : kButtonUp);
    }
  }

  //TODO -the feedback below is just broken.  need to fix
  return;


  //the pad and the gPad are always the same...(?) 
  if(((GCanvas*)gPad->GetCanvas())->GetLockPads()) {
    fLockPads->SetState(kButtonDown);
  } else {
    fLockPads->SetState(kButtonUp);
  }

  //if(fLockPads->GetState() == kButtonDown) {
  //  ((GCanvas*)gPad->GetCanvas())->SetLockPads(true);
  //} else {
  //  ((GCanvas*)gPad->GetCanvas())->SetLockPads(false);
  //}
}


void Histomatic::CloseWindow() {
  gVirtualX->UnmapWindow(fId);
  //fMainWindow->CloseWindow();  
  //  DeleteWindow();
}


void Histomatic::buttonAction() {

  printf("button ACTION!!! \n");

}

void Histomatic::doDraw() {
  doDraw(fGListTree->GetSelected(),"");
}

void Histomatic::doDraw(std::vector<TGListTreeItem*> selected, Option_t *opt) const {


  TList hList;

  std::vector<TH1*>    hists1D;
  std::vector<TH2*>    hists2D;
  std::vector<TGraph*> graphs;
  std::vector<TF1*>    functions;

  int drawables = 0;
  for(auto item=selected.begin();item!=selected.end();item++) {

    TKey          *key = fGListTree->GetKey(*item);  
    if(!key && !GObjectManager::HasSource(fGListTree->GetFileName(*item))) continue;
    std::string fullPath = fGListTree->GetFullPath(*item);

    TObject *obj = fGListTree->GetObject(*item);
    if(!obj) continue;

    if(obj->InheritsFrom(TH2::Class())) {
      hists2D.push_back(static_cast<TH2*>(obj));
      drawables++;
    } else if(obj->InheritsFrom(TH1::Class())) {
      hists1D.push_back(static_cast<TH1*>(obj));
      drawables++;
    } else if(obj->InheritsFrom(TGraph::Class())) {
      graphs.push_back(static_cast<TGraph*>(obj));
      drawables++;
    } else if(obj->InheritsFrom(TF1::Class())) {
      functions.push_back(static_cast<TF1*>(obj));
      drawables++;
    } else {
      //pass;
    }
  }

  //printf("\n\nnum drawables: %i\n",drawables);
  //printf("found  %lu TH1 to draw.\n",    hists1D.size());
  //printf("found  %lu TH2 to draw.\n",    hists2D.size());
  //printf("found  %lu TGraph to draw.\n", graphs.size());
  //printf("found  %lu TF1    to draw.\n", functions.size());
  //printf("\n\n");

  if(drawables<1) return;

  //TODO - do something with the opt....

  //if(hList.GetSize()<1) return;

  //printf("doDraw\n");
  //printf("draw option: %i\n",fDrawComboBox->GetSelected());
  //printf("normalized:  %i\n",fDrawNormalized->GetState());
  //printf("colz:        %i\n",fDrawColz->GetState());

  TCanvas *g = 0;

  if(hists1D.size()>0 || hists2D.size()>0) {
    switch (fDrawComboBox->GetSelected()) {
      case EDrawOption::eDrawNew:
        g = gROOT->MakeDefCanvas();
        break;
      case EDrawOption::eDrawSame:
        if(gPad)
          g = gPad->GetCanvas();
        else
          g = gROOT->MakeDefCanvas();  //new GCanvas;
      case EDrawOption::eDrawStacked:
        if(gPad)
          g = gPad->GetCanvas();
        else
          g = gROOT->MakeDefCanvas();  //new GCanvas;
        break;
    }
  }

  if(hists1D.size()>0) {

    for(auto it=hists1D.begin();it!=hists1D.end();it++) {
      if((*it)->InheritsFrom(GH1D::Class())) {
        GH1D *current = static_cast<GH1D*>(*it);
        if(fDrawNormalized->GetState() == kButtonDown) {
          if(!current->IsNormalized()) {
            current->Normalize();
          }
        } else {
          if(current->IsNormalized()) {
            current->Normalize(); // this will un-normalize the histogram.
          }
        }
      }
    }
    drawHists(hists1D,g);

    /*
       if(hists1D.size()==1) {
       hists1D.at(0)->Draw();
       } else {
       if(hists1D.size()<=5) {
       g->Divide(1,hists1D.size(),0.01,0);
       int padN=1;
       for(auto it=hists1D.begin();it!=hists1D.end();it++) {
       g->cd(padN++);
       (*it)->Draw();
       }
       } else {
       THStack hs;
       for(auto it=hists1D.begin();it!=hists1D.end();it++) 
       hs.Add(*it);

       if(fDrawComboBox->GetSelected() == EDrawOption::eDrawSame)
       hs.Draw();
    //hs.DrawNormalized();
    else
    hs.Draw("pads");
    //hs.DrawNormalized("pads");

    }
    }
     */
  }
  if(hists2D.size()==1) {
    GH2D *current = static_cast<GH2D*>(hists2D[0]);
    if(fDrawComboBox->GetSelected() == EDrawOption::eDrawNew) {
      if(!g)
        g = gROOT->MakeDefCanvas();//new GCanvas;
      g->cd();

      current->Draw();
    }else if(fDrawComboBox->GetSelected() == EDrawOption::eDrawSame) {
      g = g->GetCanvas(); // let's make sure we are not starting from a subpad.

      std::map<int,std::vector<TObject*> > fPadMap;

      int nPad = 0;
      int mPad = 0;
      TVirtualPad *cpad = g->cd(0);
      TVirtualPad *lastPad = cpad;
      do {
        TList *prim = cpad->GetListOfPrimitives();
        for(int i=0;i<prim->GetSize();i++) {
          TObject *obj = prim->At(i);
          if(obj  && (obj->InheritsFrom(TH1::Class()) || obj->InheritsFrom(TGraph::Class()))) {
            printf("found obj %s\n",obj->GetName());
            fPadMap[mPad].push_back(obj);
          }
        }
        nPad++;
        printf("fPadMap[%i].size() = %lu\n",mPad,fPadMap[mPad].size());
        if(mPad==0 || fPadMap[mPad].size()>0)
          mPad++;
        lastPad = cpad;
        cpad = g->cd(nPad);
      } while(cpad!=lastPad);

      nPad=mPad;

      if(nPad==1 && fPadMap[0].size()>0) {
        g->Clear();
        g->DivideSquare(2);
        g->cd(1); 
        for(auto obj : fPadMap[0]) 
          obj->Draw("same");
        g->cd(2);
      } else if(nPad>1) {
        g->Clear();
        g->DivideSquare(nPad);
        for(int i=1;i<=nPad;i++) {
          g->cd(i); 
          for(size_t j=0;j<fPadMap[i].size();j++) { 
            fPadMap[i][j]->Draw("same");
            //printf("pad[%i]: %s\n",i,fPadMap[i][j]->GetName());
          }
        }
        g->cd(nPad+1);
      }

      current->Draw();
      g->cd();
    }
  } else if(hists2D.size()>1) {

    //ignoring combo box for the momenet.
    if(!g)
      g = gROOT->MakeDefCanvas(); //new GCanvas;
    g->DivideSquare(hists2D.size());
    for(int i=0;i<(int)hists2D.size();i++) {
      g->cd(i+1);
      hists2D[i]->Draw();
    }
    g->cd(1);

    //if(fDrawComboBox->GetSelected() != EDrawOption::eDrawNew)
    //  g = gROOT->MakeDefCanvas(); //new GCanvas;
    //THStack hs;
    //for(auto it=hists1D.begin();it!=hists1D.end();it++) 
    //  hs.Add(*it);
    //hs.Draw("pads");
  }

  if(graphs.size()>0) {
    for(int i=0;i<(int)graphs.size();i++) {
      if(graphs[i]->InheritsFrom(TCutG::Class()))
        graphs[i]->Draw("same");
      else 
        graphs[i]->Draw("A*");
    }
  }

  doUpdate(); 
}

void Histomatic::drawHists(std::vector<TH1*> hists, TCanvas *g) const {

  if(fDrawComboBox->GetSelected() == EDrawOption::eDrawSame ||
      fDrawComboBox->GetSelected() == EDrawOption::eDrawStacked) {
    TList *found = GrabHists(gPad->GetCanvas());
    if(found->GetEntries() > 0 ) { 
      TIter iter(found);
      while(TH1 *hist = (TH1*)iter.Next()) {
        hists.push_back(hist);
      }
      g->Clear();
    }
  }

  if(hists.size()==1) {   
    if(!g) 
      g = gROOT->MakeDefCanvas(); //new GCanvas;
    hists.at(0)->Draw();
    return;
  } 

  int ic;
  switch(fDrawComboBox->GetSelected()) {
    case EDrawOption::eDrawNew:
      for (auto it=hists.begin();it!=hists.end();it++) {
        drawHists(std::vector<TH1*>(it,it+1),0);
      } 
      break;
    case EDrawOption::eDrawStacked:
      //case EDrawOption::eDrawSame:
      //THStack *hs = new THStack("hs","");
      //ic = gStyle->GetColorPalette(0); 
      for(auto it=hists.begin();it!=hists.end();it++) {
        //gPad->IncrementPaletteColor(ic,"plc");
        (*it)->SetLineColor(ic++);
        if(GrabHist()) 
          (*it)->Draw("same");
        else 
          (*it)->Draw("");
      }
      gPad->BuildLegend(0.75,0.75,0.95,0.95,"");
      break;  
    case EDrawOption::eDrawSame:
      //case EDrawOption::eDrawStacked:
      if(hists.size()<=5) {
        g->Divide(1,hists.size(),0.01,0);
        int padN=1;
        for(auto it=hists.begin();it!=hists.end();it++) {
          g->cd(padN++);
          (*it)->Draw();
        }
        g->cd(1);
      } else {
        THStack *hs = new THStack(Form("hs_%s",gPad->GetTitle()),"");
        for(auto it=hists.begin();it!=hists.end();it++) 
          hs->Add(*it);
        //printf("hs.GetNhists() = %i\n",hs.GetNhists());
        hs->Draw("pads");
        g->cd(1);
      }
      break;
    default:
      break;
  };
}


void Histomatic::closeAllCanvases() {
  auto* canvases = gROOT->GetListOfCanvases();
  std::vector<TCanvas*> open;
  for (auto* obj : *canvases)
    if (auto* canvas = dynamic_cast<TCanvas*>(obj)) open.push_back(canvas);
  for (auto* canvas : open)
    if (canvases->FindObject(canvas)) canvas->Close();
}


void Histomatic::doUpdate() const {
  if(gPad) {
    gPad->Modified();
    gPad->Update();
  }
}



//TList *Histomatic::GetAllActive() { return fGListTree->GetAllActive(); } 
