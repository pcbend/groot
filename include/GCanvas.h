#ifndef __GCANVAS_H__
#define __GCANVAS_H__

#include <TCanvas.h>

class GCanvas : public TCanvas {
  public:
    GCanvas(bool build=true);
    GCanvas(const char* name, const char* title, int wtopx, int wtopy, int ww, int wh);
    GCanvas(const char* name, const char* title, int ww, int wh);
    GCanvas(const char* name, const char* title="",int form=1);
    GCanvas(const char* name, int ww, int wh, int winid);
    virtual ~GCanvas(); 

    static TCanvas *MakeDefCanvas();// override;
    static void InstallWindowCloseHandler();
    static void HandleWindowClose();

    void Add(TObject *obj, Option_t *opt="", Bool_t modified=kTRUE) override;
    void Divide(int nx=1,int ny=1,float xmargin=0.01,float ymargin=0.01,int color=0) override;


    //void ProcessedEvent(int event, int x, int y, TObject *selected) override;
    void ShowGrootHelp(Int_t id);
    void EventProcessed(Event_t *event);

    void HandleInput(EEventType event, int px, int py) override; 
    //bool HandleMouseButton1(EEventType event, int px, int py);
    //bool HandleMouseButton1_2d(EEventType event, int px, int py);
    //bool HandleKeyPress_1d(EEventType event, int px, int py);
    //bool HandleKeyPress_2d(EEventType event, int px, int py);
    bool HandleArrowPress(EEventType event, int px, int py,int mask);
    //bool HandleArrowPress_2d(EEventType event, int px, int py,int mask);

    void UpdateAllPads();
    static void PrepareForShutdown();
    static bool IsShuttingDown();

    void SetLockPads(bool flag=true) { fLockPads = flag; }
    bool GetLockPads() const { return fLockPads; }

    


  //private:
    void Init(const char* name="",const char* title="");
    TVirtualPad* GetSelectedPad() const override;

    //void doSelected(TVirtualPad *pad, TObject *obj, Int_t event);

    void Close(Option_t *opti="") override;

    static UInt_t PointerModifiers(TVirtualPad* pad);
    static Event_t GetCurrentEvent() { return fCurrentEvent; }

  private:
    ECursor CursorForSelected(TObject *selected) const;
    void UpdateCursorForSelected(EEventType event);

    static Event_t fCurrentEvent;
    static bool    fShuttingDown;

    EEventType fEvent;
    int        fEventX;
    int        fEventy;

    bool fLockPads;
    bool fManagedCursorActive;
    ECursor fManagedCursor;

    static int fCanvasNumber;


  ClassDefOverride(GCanvas,0)
};

#endif
