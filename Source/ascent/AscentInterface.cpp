#include "AscentInterface.h"
#include "AscentSettings.h"
#include "AscentFrontMode.h"
#include "AscentTestController.h"
#include "InterfaceTheme.h"
#include "GornBatch.h"
#include "ascentPawn.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Engine/Texture2D.h"
#include "EngineUtils.h"
#include "InputMappingContext.h"
#include "InputAction.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
#include "MoviePlayer.h"
#include "UnrealClient.h"
#include "Sound/SoundWave.h"
#include "Widgets/SLeafWidget.h"
#include "Styling/CoreStyle.h"
#include "Rendering/DrawElements.h"
#include "Framework/Application/SlateApplication.h"

AAscentFrontMode::AAscentFrontMode()
{
    PlayerControllerClass = AAscentTestController::StaticClass();
    DefaultPawnClass = nullptr;
    bStartPlayersAsSpectators = true;
}

namespace
{
    enum class EPage { Game, Front, Pause, Settings, Controls, Return, Quit, Loading };
    TAutoConsoleVariable<int32> ThemePreview(TEXT("Ascent.Gold"),0,TEXT("Preview Final Gold"),ECVF_Cheat);
    using V = FVector2D;
    using C = FLinearColor;
    FString KeyName(FKey Key) { return Key.GetDisplayName(false).ToString(); }
    const TArray<FIntPoint> Sizes = {{1280,720},{1600,900},{1920,1080},{2560,1440},{3840,2160}};
    const TArray<int32> Caps = {0,30,60,90,120,144,165,240};

    struct FInk
    {
        const FGeometry& G;
        FSlateWindowElementList& Out;
        int32 Z;
        float Scale;
        float Fade;
        FPaintGeometry Rect(float X,float Y,float W,float H) const
        {
            return G.ToPaintGeometry(FVector2f(W,H),FSlateLayoutTransform(Scale,FVector2f(X*Scale,Y*Scale)));
        }
        void Box(float X,float Y,float W,float H,C Color,float Alpha=1,const FSlateBrush* Brush=nullptr) const
        {
            Color.A *= Alpha*Fade;
            FSlateDrawElement::MakeBox(Out,Z,Rect(X,Y,W,H),Brush ? Brush : FCoreStyle::Get().GetBrush("WhiteBrush"),ESlateDrawEffect::None,Color);
        }
        void Label(float X,float Y,const FString& S,int Size,C Color,bool Bold=false,float Alpha=1) const
        {
            Color.A *= Alpha*Fade;
            FSlateDrawElement::MakeText(Out,Z,Rect(X,Y,1100,100),S,FCoreStyle::GetDefaultFontStyle(Bold?"Bold":"Regular",Size),
                ESlateDrawEffect::None,Color);
        }
        void Line(V A,V B,C Color,float Width=2) const
        {
            TArray<FVector2f> P = {FVector2f(A),FVector2f(B)};
            FSlateDrawElement::MakeLines(Out,Z,Rect(0,0,1,1),P,ESlateDrawEffect::None,Color,true,Width);
        }
    };
}

class SAscentInterface final : public SLeafWidget
{
public:
    friend class AAscentTestController;
    SLATE_BEGIN_ARGS(SAscentInterface) {}
    SLATE_END_ARGS()
    void Construct(const FArguments&, AAscentTestController* InPC, int32 Plate=0);
    virtual bool SupportsKeyboardFocus() const override { return true; }
    virtual FVector2D ComputeDesiredSize(float) const override { return V(1,1); }
    virtual void Tick(const FGeometry&, double, float Dt) override;
    virtual int32 OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
        int32 Layer,const FWidgetStyle&,bool) const override;
    virtual FReply OnKeyDown(const FGeometry&,const FKeyEvent& Event) override;
    virtual FReply OnMouseMove(const FGeometry& G,const FPointerEvent& E) override;
    virtual FReply OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E) override;
    void Open(EPage Next);
    void Activate(int Direction=1);
    void Back();
    void Choose(int Index);
    EPage ControlParent=EPage::Pause;
    EPage Page=EPage::Game;
    int Selected=0;
private:
    TWeakObjectPtr<AAscentTestController> PC;
    TStrongObjectPtr<UTexture2D> Picture, Preload;
    int NextPlate=1;
    FSlateBrush Brush;
    TArray<TStrongObjectPtr<USoundWave>> Clicks;
    bool Front=false, Reduced=false;
    int PlateIndex=0;
    float Fade=0, Highlight=0, LastCheck=0, Prompt=0, Zoom=1, CameraHint=0, EngineHint=0;
    FInterfaceTheme Theme=FInterfaceTheme::ForTier(false);
    TArray<FString> Rows, Values;
    TArray<FVector4> Blocks;
    V Position=V::ZeroVector;
    float Bearing=0;
    bool District=false, Driving=false, Available=false;
    EAscentEngineState State=EAscentEngineState::Off;
    void Sound(int Index);
#if WITH_DEV_AUTOMATION_TESTS
    int TestFrame=0;
    bool Testing=FParse::Param(FCommandLine::Get(),TEXT("TestAscentUI"));
    void Test();
#endif
    void Refresh();
    void Change(int Dir);
    void Travel(bool ToFront);
    void Map(FInk D,float Bottom) const;
    float Height() const { return Rows.Num()>8 ? 38 : 57; }
    float Top() const { return Rows.Num()>8 ? 110 : Page==EPage::Front ? 396 : 300; }
    float Width() const { return Rows.Num()>8 ? 660 : 350; }
    int Hit(const FGeometry& G,const FPointerEvent& E) const;
    static float Factor(const FGeometry& G)
    {
        return FMath::Max(.01f,FMath::Min(float(G.GetLocalSize().X/1440),float(G.GetLocalSize().Y/810)));
    }
};

void SAscentInterface::Construct(const FArguments&, AAscentTestController* InPC,int32 Plate)
{
    PC=InPC;
    PlateIndex=Plate;
    const TCHAR* Art[]={TEXT("Title"),TEXT("Court"),TEXT("Works"),TEXT("Garage"),TEXT("Fuel")};
    Front=InPC && InPC->GetWorld()->GetMapName().Contains(TEXT("L_Front"));
    if (Front || Plate)
    {
        Picture.Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/UI/Art/%s.%s"),Art[Plate],Art[Plate])));
        Brush.SetResourceObject(Picture.Get());
        Brush.DrawAs=ESlateBrushDrawType::Image;
    }
    Theme=FInterfaceTheme::ForTier(ThemePreview.GetValueOnGameThread()!=0);
    if (!InPC) { Page=EPage::Loading; Fade=1; return; }
    static int Previous=0;
    NextPlate=Previous ? (Previous+FMath::RandRange(0,2))%4+1 : FMath::RandRange(1,4);
    Previous=NextPlate;
    Preload.Reset(LoadObject<UTexture2D>(nullptr,*FString::Printf(TEXT("/Game/UI/Art/%s.%s"),Art[NextPlate],Art[NextPlate])));
    for (auto Name : {TEXT("Hover"),TEXT("Select"),TEXT("Open"),TEXT("Back"),TEXT("Confirm")})
        Clicks.Emplace(LoadObject<USoundWave>(nullptr,*FString::Printf(TEXT("/Game/UI/Audio/UI_%s.UI_%s"),Name,Name)));
    District=InPC->GetWorld()->GetMapName().Contains(TEXT("L_Gorn_District01"));
    if (District)
    {
        // Cache solid building footprints once. Dimensions are in metres.
        for (TActorIterator<AGornBatch> It(InPC->GetWorld());It;++It)
        {
            auto* Mesh=It->Instances.Get();
            if (!Mesh->IsCollisionEnabled() || !Mesh->GetStaticMesh() || Mesh->GetStaticMesh()->GetName()!=TEXT("Cube")) continue;
            for (int i=0;i<Mesh->GetInstanceCount();i++)
            {
                FTransform T;
                Mesh->GetInstanceTransform(i,T,true);
                FVector S=T.GetScale3D().GetAbs();
                if (S.X<3 || S.Y<3 || S.Z<2 || S.X>90 || S.Y>90) continue;
                if (FMath::Abs(T.Rotator().Yaw)>45 && FMath::Abs(T.Rotator().Yaw)<135) Swap(S.X,S.Y);
                Blocks.Emplace(T.GetLocation().X*.01,T.GetLocation().Y*.01,S.X,S.Y);
            }
        }
        UE_LOG(LogTemp,Display,TEXT("ASCENT minimap footprints %d"),Blocks.Num());
    }
}

void SAscentInterface::Sound(int Index)
{
    auto* S=UAscentSettings::Get();
    if (S && PC.IsValid() && Clicks.IsValidIndex(Index) && Clicks[Index].IsValid())
        UGameplayStatics::PlaySound2D(PC.Get(),Clicks[Index].Get(),S->Master*S->Interface*.0001f);
}

void SAscentInterface::Open(EPage Next)
{
    auto* P=PC.Get();
    if (!P) return;
    Page=Next;
    Selected=0;
    Fade=0;
    Highlight=0;
    Refresh();
    const bool Game=Next==EPage::Game;
    SetVisibility(Game ? EVisibility::HitTestInvisible : EVisibility::Visible);
    P->SetShowMouseCursor(!Game);
    P->FlushPressedKeys();
    if (!Game && !Front)
    {
        if (auto* Vehicle=Cast<AascentPawn>(P->GetPawn()))
        {
            Vehicle->DoSteering(0); Vehicle->DoThrottle(0);
            Vehicle->DoBrakeStop(); Vehicle->DoHandbrakeStop();
        }
    }
    if (Game)
    {
        P->SetPause(false);
        P->SetInputMode(FInputModeGameOnly());
        FSlateApplication::Get().SetAllUserFocusToGameViewport();
    }
    else
    {
        if (!Front) P->SetPause(true);
        P->SetInputMode(FInputModeUIOnly().SetWidgetToFocus(AsShared()).SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock));
        FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
    }
    UE_LOG(LogTemp,Display,TEXT("ASCENT page %d paused=%d"),int(Next),UGameplayStatics::IsGamePaused(P));
}

void SAscentInterface::Refresh()
{
    Rows.Reset(); Values.Reset();
    auto* S=UAscentSettings::Get();
    auto Row=[this](FString Label,FString Value){ Rows.Add(Label); Values.Add(Value); };
    switch(Page)
    {
    case EPage::Front: Rows={TEXT("Начать игру"),TEXT("Настройки"),TEXT("Выход")}; break;
    case EPage::Pause: Rows={TEXT("Продолжить игру"),TEXT("Настройки"),TEXT("Управление"),TEXT("В главное меню"),TEXT("Выход из игры")}; break;
    case EPage::Quit:
    case EPage::Return: Rows={TEXT("Отмена"),TEXT("Подтвердить")}; break;
    case EPage::Settings:
    {
        const auto R=S->GetScreenResolution();
        Row(TEXT("Разрешение"),FString::Printf(TEXT("%d × %d"),R.X,R.Y));
        Row(TEXT("Режим экрана"),S->GetFullscreenMode()==EWindowMode::Windowed?TEXT("Оконный"):S->GetFullscreenMode()==EWindowMode::Fullscreen?TEXT("Полный экран"):TEXT("Без рамки"));
        const TCHAR* Quality[]={TEXT("Низкое"),TEXT("Среднее"),TEXT("Высокое"),TEXT("Эпическое"),TEXT("Кино")};
        int Q=S->GetOverallScalabilityLevel();
        Row(TEXT("Качество"),Q>=0 && Q<5 ? Quality[Q] : TEXT("Свои параметры"));
        Row(TEXT("Вертикальная синхронизация"),S->IsVSyncEnabled()?TEXT("Вкл"):TEXT("Выкл"));
        Row(TEXT("Лимит FPS"),S->GetFrameRateLimit()>0 ? FString::FromInt(S->GetFrameRateLimit()):TEXT("Без лимита"));
        auto Percent=[](int N){return FString::FromInt(N)+TEXT(" %");};
        Row(TEXT("Яркость"),Percent(S->Brightness));
        Row(TEXT("Общая громкость"),Percent(S->Master));
        Row(TEXT("Автомобиль"),Percent(S->Vehicle));
        Row(TEXT("Окружение"),Percent(S->Environment));
        Row(TEXT("Интерфейс"),Percent(S->Interface));
        Row(TEXT("Чувствительность мыши"),Percent(S->Sensitivity));
        Row(TEXT("Сократить анимации"),S->ReducedMotion?TEXT("Вкл"):TEXT("Выкл"));
        Rows.Add(TEXT("Управление"));
        Rows.Add(TEXT("Назад"));
        break;
    }
    case EPage::Controls:
    {
        Row(TEXT("Сесть / выйти"),KeyName(AscentKeys::Interact));
        Row(TEXT("Зажигание"),KeyName(AscentKeys::Ignition));
        Row(TEXT("Смена камеры"),KeyName(AscentKeys::Camera));
        Row(TEXT("Взгляд прямо"),KeyName(AscentKeys::Center));
        Row(TEXT("Обзор"),TEXT("Мышь"));
        auto Keys=[&](UInputMappingContext* Map,FString Match)
        {
            FString Result;
            if (Map) for (const auto& M : Map->GetMappings())
                if (M.Action && M.Action->GetName().Contains(Match) && !M.Key.IsGamepadKey() && !M.Key.IsMouseButton())
                    {
                    const FKey K=M.Key;
                    Result+=K==EKeys::Up ? TEXT("↑ ") : K==EKeys::Down ? TEXT("↓ ") : K==EKeys::Left ? TEXT("← ") :
                        K==EKeys::Right ? TEXT("→ ") : K==EKeys::SpaceBar ? TEXT("Пробел") : KeyName(K)+TEXT("  ");
                }
            return Result;
        };
        Row(TEXT("Ходьба"),Keys(LoadObject<UInputMappingContext>(nullptr,TEXT("/Game/Input/IMC_Default.IMC_Default")),TEXT("Move")));
        auto* Car=PC->DrivingMap();
        Row(TEXT("Разгон"),Keys(Car,TEXT("Throttle")));
        Row(TEXT("Поворот"),Keys(Car,TEXT("Steer")));
        Row(TEXT("Тормоз / задний ход"),Keys(Car,TEXT("_Brake")));
        Row(TEXT("Ручной тормоз"),Keys(Car,TEXT("Handbrake")));
        Row(TEXT("Пауза"),TEXT("Esc"));
        Row(TEXT("Отладка автомобиля"),TEXT("F3"));
        Rows.Add(TEXT("Назад"));
        Selected=Rows.Num()-1;
        break;
    }
    default: break;
    }
}

void SAscentInterface::Change(int Dir)
{
    auto* S=UAscentSettings::Get();
    auto Cycle=[Dir](int I,int Count){return (I+Dir+Count)%Count;};
    auto Step=[Dir](int32& N,int Low=0,int High=100){N=FMath::Clamp(N+Dir*5,Low,High);};
    switch(Selected)
    {
    case 0:
        if (S->GetFullscreenMode()==EWindowMode::WindowedFullscreen) S->SetFullscreenMode(EWindowMode::Windowed);
        S->SetScreenResolution(Sizes[Cycle(Sizes.IndexOfByKey(S->GetScreenResolution()),Sizes.Num())]);
        break;
    case 1: S->SetFullscreenMode(EWindowMode::Type(Cycle(int(S->GetFullscreenMode()),3))); break;
    case 2: S->SetOverallScalabilityLevel(Cycle(S->GetOverallScalabilityLevel(),5)); break;
    case 3: S->SetVSyncEnabled(!S->IsVSyncEnabled()); break;
    case 4: S->SetFrameRateLimit(Caps[Cycle(Caps.IndexOfByKey(int(S->GetFrameRateLimit())),Caps.Num())]); break;
    case 5: Step(S->Brightness,65,135); GEngine->DisplayGamma=2.2f*S->Brightness*.01f; break;
    case 6: Step(S->Master); break;
    case 7: Step(S->Vehicle); break;
    case 8: Step(S->Environment); break;
    case 9: Step(S->Interface); break;
    case 10: Step(S->Sensitivity,15,250); break;
    case 11: S->ReducedMotion=!S->ReducedMotion; break;
    default: return;
    }
    if (Selected<5) { S->ConfirmVideoMode(); S->ApplySettings(false); }
    else S->SaveSettings();
    Refresh();
    Sound(1);
}

void SAscentInterface::Travel(bool ToFront)
{
    if (!PC.IsValid()) return;
    Page=EPage::Loading;
    PlateIndex=NextPlate;
    TSharedRef<SAscentInterface> Screen=SNew(SAscentInterface,nullptr,PlateIndex);
    FLoadingScreenAttributes Attr;
    Attr.bAutoCompleteWhenLoadingCompletes=true;
    Attr.WidgetLoadingScreen=Screen;
    if (IsMoviePlayerEnabled() && PC->GetWorld()->WorldType!=EWorldType::PIE)
        GetMoviePlayer()->SetupLoadingScreen(Attr);
    // Also cover the game frame before travel and PIE, where MoviePlayer is disabled.
    Picture=Screen->Picture;
    Brush.SetResourceObject(Picture.Get());
    Brush.DrawAs=ESlateBrushDrawType::Image;
    UE_LOG(LogTemp,Display,TEXT("ASCENT load %s ready=%d"),*GetNameSafe(Picture.Get()),Picture.IsValid() && Picture->GetResource()!=nullptr);
    Fade=1;
    SetVisibility(EVisibility::Visible);
    PC->SetShowMouseCursor(false);
    const FName Map=ToFront ? FName("/Game/UI/Menus/L_Front") : FName("/Game/Gorn/Maps/L_Gorn_District01");
    FTSTicker::GetCoreTicker().AddTicker(FTickerDelegate::CreateLambda([Owner=PC,Map,StartFrame=GFrameCounter](float)
    {
        if (GFrameCounter<=StartFrame+1) return true; // Present the loading surface before blocking travel.
        if (Owner.IsValid()) UGameplayStatics::OpenLevel(Owner.Get(),Map);
        return false;
    }));
}

void SAscentInterface::Back()
{
    if (Page==EPage::Loading || Page==EPage::Game) return;
    Sound(3);
    if (Page==EPage::Controls) Open(ControlParent);
    else if (Page==EPage::Pause) Open(EPage::Game);
    else if (Page==EPage::Front) Open(EPage::Quit);
    else Open(Front?EPage::Front:EPage::Pause);
}

void SAscentInterface::Activate(int Dir)
{
    if (Page==EPage::Settings && Selected<12) { Change(Dir); return; }
    Sound(1);
    switch(Page)
    {
    case EPage::Front:
        if (!Selected) Travel(false); else Open(Selected==1?EPage::Settings:EPage::Quit);
        break;
    case EPage::Pause:
        ControlParent=Page;
        Open(Selected==0?EPage::Game:Selected==1?EPage::Settings:Selected==2?EPage::Controls:Selected==3?EPage::Return:EPage::Quit);
        break;
    case EPage::Settings:
        ControlParent=Page;
        if (Selected==12) Open(EPage::Controls); else Back();
        break;
    case EPage::Controls: Back(); break;
    case EPage::Quit:
    case EPage::Return:
        if (!Selected) Back();
        else
        {
            Sound(4);
            if (Page==EPage::Return) Travel(true);
            else UKismetSystemLibrary::QuitGame(PC.Get(),PC.Get(),EQuitPreference::Quit,false);
        }
        break;
    default: break;
    }
}

void SAscentInterface::Choose(int Index)
{
    if (Rows.IsValidIndex(Index) && Index!=Selected && Page!=EPage::Controls)
    {
        Selected=Index;
        Highlight=0;
        Sound(0);
    }
}

FReply SAscentInterface::OnKeyDown(const FGeometry&,const FKeyEvent& Event)
{
    FKey K=Event.GetKey();
    if (Page==EPage::Loading || Rows.IsEmpty()) return FReply::Handled();
    if (K==EKeys::Down || K==EKeys::S) Choose((Selected+1)%Rows.Num());
    if (K==EKeys::Up || K==EKeys::W) Choose((Selected+Rows.Num()-1)%Rows.Num());
    if (Page==EPage::Settings && (K==EKeys::Left || K==EKeys::Right)) Change(K==EKeys::Left?-1:1);
    if (!Event.IsRepeat() && K==EKeys::Enter) Activate();
    if (!Event.IsRepeat() && K==EKeys::Escape) Back();
    return FReply::Handled();
}

int SAscentInterface::Hit(const FGeometry& G,const FPointerEvent& E) const
{
    const V P=G.AbsoluteToLocal(E.GetScreenSpacePosition())/Factor(G);
    int I=FMath::FloorToInt((P.Y-Top())/Height());
    if (P.X<106 || P.X>106+Width() || !Rows.IsValidIndex(I) || (Page==EPage::Controls && I!=Selected)) return -1;
    return I;
}

FReply SAscentInterface::OnMouseMove(const FGeometry& G,const FPointerEvent& E)
{
    if (!E.GetCursorDelta().IsNearlyZero()) Choose(Hit(G,E));
    return FReply::Handled();
}

FReply SAscentInterface::OnMouseButtonDown(const FGeometry& G,const FPointerEvent& E)
{
    const int I=Hit(G,E);
    if (I>=0 && E.GetEffectingButton()==EKeys::LeftMouseButton)
    {
        Choose(I);
        const float X=G.AbsoluteToLocal(E.GetScreenSpacePosition()).X/Factor(G);
        Activate(Page==EPage::Settings && X<540?-1:1);
    }
    return FReply::Handled();
}

void SAscentInterface::Tick(const FGeometry&,double,float Dt)
{
#if WITH_DEV_AUTOMATION_TESTS
    if (PC.IsValid() && Testing) Test();
#endif
    if (Page==EPage::Loading || !PC.IsValid()) return;
    Theme=FInterfaceTheme::ForTier(ThemePreview.GetValueOnGameThread()!=0);
    Reduced=UAscentSettings::Get()->ReducedMotion;
    const float Step=Reduced?1.f:Dt/Theme.Transition;
    if (Page!=EPage::Game && !HasKeyboardFocus() && FSlateApplication::Get().GetKeyboardFocusedWidget()==FSlateApplication::Get().GetGameViewport())
        FSlateApplication::Get().SetKeyboardFocus(AsShared(),EFocusCause::SetDirectly);
    Fade=FMath::Min(1.f,Fade+Step);
    Highlight=FMath::Min(1.f,Highlight+Step);
    if (Page!=EPage::Game) return;
    APawn* Pawn=PC->GetPawn();
    if (!Pawn) return;
    auto* Car=Cast<AascentPawn>(Pawn);
    if (Driving!=(Car!=nullptr)) { Prompt=0; LastCheck=0; }
    Driving=Car!=nullptr;
    State=Car ? Car->GetEngineState() : EAscentEngineState::Off;
    Position=V(Pawn->GetActorLocation())*.01;
    Bearing=FMath::DegreesToRadians(Pawn->GetActorRotation().Yaw);
    Zoom=FMath::FInterpTo(Zoom,Driving?.69f:1.04f,Dt,9.f);
    LastCheck-=Dt;
    if (LastCheck<=0) { Available=PC->CanInteract(); LastCheck=.10f; }
    Prompt=FMath::Clamp(Prompt+(Available?Step:-Step),0.f,1.f);
    CameraHint=FMath::Clamp(CameraHint+(Driving?Step:-Step),0.f,1.f);
    EngineHint=FMath::Clamp(EngineHint+(Driving && State!=EAscentEngineState::Starting?Step:-Step),0.f,1.f);
}

void SAscentInterface::Map(FInk D,float Bottom) const
{
    const auto& T=Theme;
    const float X=42,Y=Bottom-232,W=250,H=158;
    D.Box(X-1,Y-1,W+2,H+34,T.Border,.82f);
    D.Box(X,Y,W,H,T.Background,T.Opacity);
    ++D.Z;
    auto Point=[&](double A,double B){return V(X+W*.5,Y+H*.5)+(V(A,B)-Position)*Zoom;};
    auto Footprint=[&](float A,float B,float L,float Depth,C Ink)
    {
        const V P=Point(A-L*.5,B-Depth*.5);
        if (P.X<X+W && P.Y<Y+H && P.X+L*Zoom>X && P.Y+Depth*Zoom>Y)
            {
            float Left=FMath::Max(float(P.X),X), Upper=FMath::Max(float(P.Y),Y);
            D.Box(Left,Upper,FMath::Min(X+W,float(P.X)+L*Zoom)-Left,FMath::Min(Y+H,float(P.Y)+Depth*Zoom)-Upper,Ink);
        }
    };
    for (float A:{-190.f,0.f,190.f})
    {
        Footprint(A,0,7,386,T.Road);
        Footprint(0,A,386,7,T.Road);
    }
    for (float A:{-100.f,100.f})
    {
        Footprint(-95,A,190,A<0?4.4f:5.8f,T.Road);
        Footprint(95,A,190,5.8f,T.Road);
    }
    for (float A:{-124.f,-65.f}) Footprint(A,-143,4.22f,55,T.Road);
    for (float A:{37.f,85.f,115.f,157.f})
        for (float B:{-144.f,-54.f}) Footprint(B,A,B<-100?62:65,5.97f,T.Road);
    for (const auto& B:Blocks) Footprint(B.X,B.Y,B.Z,B.W,T.Block);
    ++D.Z;
    V LastMarker=V::ZeroVector;
    auto Mark=[&](double A,double B,FString Name)
    {
        V P=Point(A,B);
        const V Center(X+W*.5,Y+H*.5), Delta=P-Center;
        if (Delta.Size()<18) return;
        const double Edge=FMath::Max(FMath::Abs(Delta.X)/(W*.5-17),FMath::Abs(Delta.Y)/(H*.5-13));
        if (Edge>1)
        {
            if (Name==TEXT("Д") || Name==TEXT("04")) return;
            P=Center+Delta/Edge;
            if (Name==TEXT("АЗС") && (P-LastMarker).Size()<32) P.X=FMath::Clamp(P.X+34.,X+18.,X+W-18.);
        }
        LastMarker=P;
        D.Box(P.X-15,P.Y-10,30,20,T.Surface);
        if (Edge>1) D.Line(P+Delta.GetSafeNormal()*9,P+Delta.GetSafeNormal()*13,T.Accent,2);
        D.Box(P.X-15,P.Y+9,30,1,T.Accent);
        D.Label(P.X-Name.Len()*4,P.Y-8,Name,10,T.Accent,true);
    };
    Mark(-47,22,TEXT("17")); Mark(100,100,TEXT("АЗС")); Mark(66,-141,TEXT("04")); Mark(-116,-96,TEXT("Д"));
    V P=Point(Position.X,Position.Y), A(FMath::Cos(Bearing),FMath::Sin(Bearing)), B(-A.Y,A.X);
    for (int Sign:{-1,1})
    {
        D.Line(P+A*10,P-A*6+B*7*Sign,T.Background,6);
        D.Line(P+A*10,P-A*6+B*7*Sign,T.Icon,3);
    }
    D.Box(X,Y+H,W,32,T.Panel);
    D.Label(X+12,Y+H+6,TEXT("Г О Р Н   /   01"),11,T.Text,true);
    D.Label(X+213,Y+H+6,TEXT("N"),11,T.Icon,true);
    D.Line({X+232,Y+H+19},{X+235,Y+H+10},T.Accent);
    D.Line({X+235,Y+H+10},{X+238,Y+H+19},T.Accent);
}

int32 SAscentInterface::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
    int32 Layer,const FWidgetStyle&,bool) const
{
    const float Scale=Factor(G);
    float W=G.GetLocalSize().X/Scale,H=G.GetLocalSize().Y/Scale;
    const auto& T=Theme;
    FInk D{G,Out,Layer,Scale,1};
    if (Page==EPage::Game)
    {
        D.Fade=Fade;
        if (District) Map(D,H);
        float Y=H-82;
        auto Hint=[&](FKey Key,const TCHAR* Caption,float Alpha)
        {
            if (Alpha<=0) return;
            D.Box(W-302,Y,260,40,T.Panel,Alpha*T.Opacity);
            D.Box(W-294,Y+6,28,28,T.Selection,Alpha);
            D.Label(W-285,Y+8,KeyName(Key),14,T.Accent,true,Alpha);
            D.Label(W-252,Y+8,Caption,14,T.Text,false,Alpha);
            Y-=44;
        };
        Hint(AscentKeys::Interact,Driving?TEXT("Выйти"):TEXT("Сесть за руль"),Prompt);
        if (Driving)
        {
            if (State!=EAscentEngineState::Starting)
                Hint(AscentKeys::Ignition,State==EAscentEngineState::Running?TEXT("Заглушить двигатель"):TEXT("Запустить двигатель"),EngineHint);
            Hint(AscentKeys::Camera,TEXT("Сменить камеру"),CameraHint);
        }
        return Layer+5;
    }
    if (Front || Page==EPage::Loading)
    {
        D.Box(0,0,W,H,T.Background);
        const float AW=FMath::Max(W,H*16/9), AH=AW*9/16;
        ++D.Z;
        D.Box((W-AW)*.5,(H-AH)*.5,AW,AH,C::White,1,&Brush);
    }
    else D.Box(0,0,W,H,T.Background,.67f);
    ++D.Z;
    if (Page==EPage::Loading)
    {
        D.Box(0,H-158,W,158,T.Background,.88f);
        D.Box(84,H-130,46,3,T.Accent);
        D.Label(84,H-115,TEXT("ГОРН"),27,T.Text,true);
        const TCHAR* Tips[]={TEXT(""),TEXT("Горн — первый ярус Республики Арден."),TEXT("Для посадки подойдите к борту остановившегося автомобиля."),
            TEXT("Перед выходом полностью остановите автомобиль."),TEXT("Из салона можно осмотреться мышью.")};
        D.Label(84,H-62,Tips[PlateIndex],15,T.Secondary);
        D.Label(W-240,H-104,TEXT("A S C E N T"),18,T.Text,true);
        D.Box(W-240,H-55,140,2,T.Border);
        D.Box(W-240+float(.5+.5*FMath::Sin(FPlatformTime::Seconds()*4))*106,H-56,34,4,T.Accent);
        return Layer+5;
    }
    const bool Big=Rows.Num()>8;
    if (Page!=EPage::Front) D.Box(68,Big?24:152,Width()+76,Big?748:526,T.Panel,T.Opacity);
    ++D.Z;
    D.Fade=.55f+.45f*Fade;
    if (Page==EPage::Front)
    {
        D.Line({110,199},{121,183},T.Accent,3);
        D.Line({122,199},{133,183},T.Accent,3);
        D.Line({133,183},{144,199},T.Accent,3);
        D.Label(164,181,TEXT("Р Е С П У Б Л И К А    А Р Д Е Н"),12,T.Accent,true);
        D.Label(104,224,TEXT("A S C E N T"),62,T.Text,true);
        D.Label(110,H-70,TEXT("Г О Р Н    /    0 1"),12,T.Secondary,true);
        D.Label(W-168,H-70,TEXT("v 0.03.4"),12,T.Secondary);
    }
    else
    {
        FString Title=Page==EPage::Settings?TEXT("Настройки"):Page==EPage::Controls?TEXT("Управление"):
            Page==EPage::Quit?TEXT("Выйти из игры?"):Page==EPage::Return?TEXT("В главное меню?"):TEXT("Пауза");
        D.Label(106,Big?46:186,Title,26,T.Text,true);
        if (Page==EPage::Return || Page==EPage::Quit)
            D.Label(106,246,TEXT("Текущая сессия завершится."),14,T.Warning);
        if (Page==EPage::Settings) D.Label(106,685,TEXT("Изменения сохраняются автоматически"),13,T.Secondary);
        D.Label(106,Big?724:624,TEXT("Esc    /    Назад"),12,T.Secondary);
    }
    for (int I=0;I<Rows.Num();++I)
    {
        const float Y=Top()+Height()*I;
        const bool On=Selected==I;
        D.Box(106,Y,Width(),1,T.Border,.47f);
        if (On)
        {
            D.Box(106,Y,Width(),Height(),T.Selection,.52+.34*Highlight);
            D.Box(106,Y,3,Height(),T.Accent);
        }
        D.Label(124+(On?5*Highlight:0),Y+(Big?7:13),Rows[I],Big?14:18,On?T.Icon:T.Text,On);
        if (Values.IsValidIndex(I))
        {
            if (Page==EPage::Settings)
            {
                D.Label(493,Y+6,TEXT("‹"),15,T.Accent);
                D.Label(732,Y+6,TEXT("›"),15,T.Accent);
            }
            D.Label(526,Y+7,Values[I],14,On?T.Accent:T.Secondary);
        }
        else if (On) D.Label(106+Width()-34,Y+(Big?6:13),TEXT("›"),18,T.Accent,true);
    }
    return Layer+5;
}

void AAscentTestController::BeginPlay()
{
    Super::BeginPlay();
    if (!IsLocalController() || !GetWorld()->GetGameViewport() || !FApp::CanEverRender()) return;
    if (auto* S=UAscentSettings::Get()) GEngine->DisplayGamma=2.2f*S->Brightness*.01f;
    if (GetWorld()->WorldType==EWorldType::Game) GAreScreenMessagesEnabled=false;
    Interface=SNew(SAscentInterface,this);
    GetWorld()->GetGameViewport()->AddViewportWidgetContent(Interface.ToSharedRef(),20);
    const bool Front=GetWorld()->GetMapName().Contains(TEXT("L_Front"));
    Interface->Open(Front?EPage::Front:EPage::Game);
}

void AAscentTestController::PauseMenu()
{
    if (Interface && Interface->Page==EPage::Game)
    {
        Interface->Open(EPage::Pause);
        Interface->Sound(2);
    }
}

void DetachInterface(AAscentTestController& PC,TSharedPtr<SAscentInterface>& Widget)
{
    if (!Widget) return;
    if (auto* View=PC.GetWorld()->GetGameViewport()) View->RemoveViewportWidgetContent(Widget.ToSharedRef());
    Widget.Reset();
}

#if WITH_DEV_AUTOMATION_TESTS
void SAscentInterface::Test()
{
    static bool Returning=false, Passed=true;
    const int F=++TestFrame;
    auto* P=PC.Get();
    auto Check=[](bool Ok,const TCHAR* Name)
    {
        Passed &= Ok;
        UE_LOG(LogTemp,Display,TEXT("UITest %s %s"),Name,Ok?TEXT("PASS"):TEXT("FAIL"));
    };
    auto Shot=[](const TCHAR* Name)
    {
        const FString Dir=FPaths::ProjectSavedDir()/TEXT("UI");
        IFileManager::Get().MakeDirectory(*Dir,true);
        FScreenshotRequest::RequestScreenshot(Dir/(FString(Name)+TEXT(".png")),true,false);
    };
    auto Key=[this](FKey K){ OnKeyDown(FGeometry(),FKeyEvent(K,FModifierKeysState(),0,false,0,0)); };
    if (Front)
    {
        if (Returning)
        {
            if (F==30)
            {
                Check(Page==EPage::Front && !UGameplayStatics::IsGamePaused(P),TEXT("return"));
                Check(Passed,TEXT("result"));
                FPlatformMisc::RequestExit(false);
            }
            return;
        }
        switch(F)
        {
        case 36: Check(HasKeyboardFocus(),TEXT("focus")); Shot(TEXT("Front")); Check(Picture.IsValid(),TEXT("art")); break;
        case 45: ThemePreview.AsVariable()->Set(1,ECVF_SetByCode); break;
        case 62: Check(Theme.Accent==FInterfaceTheme::ForTier(true).Accent,TEXT("theme")); Shot(TEXT("Gold")); break;
        case 74: ThemePreview.AsVariable()->Set(0,ECVF_SetByCode); Key(EKeys::Down); Key(EKeys::Enter); break;
        case 99: Shot(TEXT("Settings")); break;
        case 101:
            if (FParse::Param(FCommandLine::Get(),TEXT("CheckUISettings")))
            {
                auto* S=UAscentSettings::Get();
                for (int I=5;I<=11;I++) { Choose(I); Key(EKeys::Left); }
                S->LoadSettings(true);
                Check(S->Master==95 && S->Vehicle==95 && S->Environment==95 && S->Interface==65
                    && S->ReducedMotion && S->Sensitivity==95 && S->Brightness==95,TEXT("persistence"));
                Check(FMath::IsNearlyEqual(GEngine->DisplayGamma,2.09f) && FMath::IsNearlyEqual(UAscentSettings::SoundScale(true),.9025f),TEXT("settings"));
                for (int I=5;I<=11;I++) { Choose(I); Key(EKeys::Right); }
                const bool Sync=S->IsVSyncEnabled();
                Choose(3); Key(EKeys::Right);
                Check(S->IsVSyncEnabled()!=Sync,TEXT("vsync")); Key(EKeys::Left);
                Choose(4); Key(EKeys::Right);
                Check(S->GetFrameRateLimit()==30,TEXT("limit")); Key(EKeys::Left);
            }
            break;
        case 104: Choose(12); Key(EKeys::Enter); break;
        case 128: Shot(TEXT("Keys")); break;
        case 131: Key(EKeys::Escape); Key(EKeys::Escape); break;
        case 155: Key(EKeys::Enter); Shot(TEXT("Loading")); break;
        }
        return;
    }
    auto* Car=Cast<AascentPawn>(P->GetPawn());
    switch(F)
    {
    case 60: Check(District && Blocks.Num()>=130,TEXT("district")); P->ConsoleCommand(TEXT("Input.+key W 1")); break;
    // Approach for 1.33 s at 30 Hz. Entry range includes the vertical distance to the chassis origin.
    case 100: P->ConsoleCommand(TEXT("Input.-key W")); break;
    case 139: Shot(TEXT("Foot")); Check(Available && FMath::IsNearlyEqual(Bearing,-HALF_PI,.02f),TEXT("entry")); break;
    case 146: P->ConsoleCommand(TEXT("Input.+key E 1")); break;
    case 149: P->ConsoleCommand(TEXT("Input.-key E")); break;
    case 185: Shot(TEXT("Driver")); Check(Car && Available && FMath::Abs(Bearing)<.03f,TEXT("driver")); break;
    case 194: P->ConsoleCommand(TEXT("Input.+key I 1")); break;
    case 197: P->ConsoleCommand(TEXT("Input.-key I")); break;
    case 243: P->ConsoleCommand(TEXT("Input.+key Escape 1")); break;
    case 248: P->ConsoleCommand(TEXT("Input.-key Escape")); break;
    case 278: Shot(TEXT("Pause")); Check(Page==EPage::Pause && UGameplayStatics::IsGamePaused(P),TEXT("pause")); break;
    case 286: Key(EKeys::Escape); break;
    case 307: Check(Car && State==EAscentEngineState::Running && !UGameplayStatics::IsGamePaused(P),TEXT("resume")); P->ConsoleCommand(TEXT("Input.+key W 1")); break;
    case 427: Shot(TEXT("Road")); P->ConsoleCommand(TEXT("Input.-key W")); Check(Position.X>-100,TEXT("movement")); break;
    case 441: P->PauseMenu(); break;
    case 461: Choose(3); Key(EKeys::Enter); break;
    case 482: Shot(TEXT("Confirm")); break;
    case 495: Returning=true; Choose(1); Key(EKeys::Enter); Shot(TEXT("LoadingBack")); break;
    }
}
#endif
