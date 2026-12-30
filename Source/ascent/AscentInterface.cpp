#include "AscentInterface.h"
#include "AscentSettings.h"
#include "AscentFrontMode.h"
#include "AscentTestController.h"
#include "InterfaceTheme.h"
#include "Camera/CameraComponent.h"
#include "ChaosWheeledVehicleMovementComponent.h"
#include "GornStreetPlan.h"
#include "TierCrossing.h"
#include "AscentWalkGameMode.h"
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
    enum class EPage { Game, Front, Pause, Atlas, Settings, Controls, Return, Quit, Loading };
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
    TArray<FGornSpan> Streets;
    float LookAhead=0, Altitude=0;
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
    void CityMap(FInk D,float W,float H) const;
    void Speedometer(FInk D,float W,float H) const;
    TWeakObjectPtr<ATierCrossing> Crossing;
    bool Chase=false, Lights=false;
    int32 Speed=0, Gear=0;
    float Height() const { return Rows.Num()>8 ? 36 : 57; }
    float Top() const { return Rows.Num()>8 ? 110 : Page==EPage::Front ? 396 : Page==EPage::Pause ? 270 : 300; }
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
    if (Front || District)
    {
        if (const auto* Atlas=LoadObject<UGornAtlas>(nullptr,TEXT("/Game/Gorn/Maps/DA_GornAtlas.DA_GornAtlas")))
        {
            Streets=Atlas->Streets;
            Blocks=Atlas->Blocks;
        }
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
    case EPage::Front: Rows={TEXT("Free Ride"),TEXT("Настройки"),TEXT("Карта"),TEXT("Выход")}; break;
    case EPage::Pause: Rows={TEXT("Продолжить игру"),TEXT("Настройки"),TEXT("Управление"),TEXT("Карта"),TEXT("В главное меню"),TEXT("Выход из игры")}; break;
    case EPage::Atlas: Rows={TEXT("Назад")}; break;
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
        Row(TEXT("Мягкий переход яруса"),S->GentleCrossing?TEXT("Вкл"):TEXT("Выкл"));
        Rows.Add(TEXT("Управление"));
        Rows.Add(TEXT("Назад"));
        break;
    }
    case EPage::Controls:
    {
        Row(TEXT("Сесть / выйти"),KeyName(AscentKeys::Interact));
        Row(TEXT("Зажигание"),KeyName(AscentKeys::Ignition));
        Row(TEXT("Фары"),KeyName(AscentKeys::Headlights));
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
    case 12: S->GentleCrossing=!S->GentleCrossing; break;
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
    if (Page==EPage::Settings && Selected<13) { Change(Dir); return; }
    Sound(1);
    switch(Page)
    {
    case EPage::Front:
        if (!Selected) Travel(false); else Open(Selected==1?EPage::Settings:Selected==2?EPage::Atlas:EPage::Quit);
        break;
    case EPage::Pause:
        ControlParent=Page;
        Open(Selected==0?EPage::Game:Selected==1?EPage::Settings:Selected==2?EPage::Controls:Selected==3?EPage::Atlas:Selected==4?EPage::Return:EPage::Quit);
        break;
    case EPage::Settings:
        ControlParent=Page;
        if (Selected==13) Open(EPage::Controls); else Back();
        break;
    case EPage::Atlas:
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
    if (Page==EPage::Atlas)
    {
        const V Offset=P-V(G.GetLocalSize())/(2*Factor(G));
        return Offset.X>=275 && Offset.X<=635 && Offset.Y>=290 && Offset.Y<=350 ? 0 : -1;
    }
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
    if (District)
    {
        if (const auto* Mode=PC->GetWorld()->GetAuthGameMode<AAscentWalkGameMode>())
            Crossing=Mode->Crossing;
        if (Crossing.IsValid()) Theme.BlendSlate(Crossing->Slate);
    }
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
    Chase=Car && Car->GetBackCamera()->IsActive();
    Lights=Car && Car->HasHeadlightsOn();
    Speed=Car ? FMath::RoundToInt(Car->GetVelocity().Size2D()*.036) : 0;
    Gear=Car ? Car->GetChaosVehicleMovement()->GetCurrentGear() : 0;
    State=Car ? Car->GetEngineState() : EAscentEngineState::Off;
    Position=V(Pawn->GetActorLocation())*.01;
    Bearing=FMath::DegreesToRadians(Pawn->GetActorRotation().Yaw);
    Altitude=Pawn->GetActorLocation().Z*.01-.006*(Position.Y+100);
    const float Pace=Driving ? FMath::Clamp(float(Pawn->GetVelocity().Size2D()/3000.),0.f,1.f) : 0.f;
    Zoom=FMath::FInterpTo(Zoom,Driving ? .86f-.32f*Pace : 1.04f,Dt,4.f);
    LookAhead=FMath::FInterpTo(LookAhead,Reduced ? 0.f : Pace*37,Dt,4.f);
    LastCheck-=Dt;
    if (LastCheck<=0) { Available=PC->CanInteract(); LastCheck=.10f; }
    Prompt=FMath::Clamp(Prompt+(Available?Step:-Step),0.f,1.f);
    CameraHint=FMath::Clamp(CameraHint+(Driving?Step:-Step),0.f,1.f);
    EngineHint=FMath::Clamp(EngineHint+(Driving && State!=EAscentEngineState::Starting?Step:-Step),0.f,1.f);
}

void SAscentInterface::CityMap(FInk D,float W,float H) const
{
    const auto& T=Theme;
    D.Box(0,0,W,H,T.Background);
    const V Origin(W*.5,H*.5);
    const float X=Origin.X-635,Y=Origin.Y-348;
    const V Center=Origin-V(100,0);
    constexpr double Scale=.305;
    auto ToMap=[&](V World){ return Center+(World-V(140,0))*Scale; };
    D.Box(Center.X-325,Y,650,696,T.Surface);
    ++D.Z;
    for (int I=-10;I<=10;I++)
    {
        D.Box(Center.X+I*32,Y,1,696,T.Block,.6f);
        D.Box(Center.X-325,Center.Y+I*32,650,1,T.Block,.6f);
    }
    for (const auto& B:Blocks)
    {
        const V P=ToMap({B.X-B.Z*.5,B.Y-B.W*.5});
        D.Box(P.X,P.Y,B.Z*Scale,B.W*Scale,T.Border,.74f);
    }
    for (int Level=-1;Level<=1;Level++)
    {
        for (int Pass=0;Pass<2;Pass++)
        {
            ++D.Z;
            for (const auto& S:Streets)
            {
                if (S.Level!=Level) continue;
                V A=ToMap(V(S.Start)),B=ToMap(V(S.End));
                const V Cap=(B-A).GetSafeNormal()*.88;
                const float Width=FMath::Max(2.2f,float(S.Width*Scale));
                if (!Pass) D.Line(A-Cap,B+Cap,T.Background,Width+2);
                else if (Level<0) D.Line(A,B,T.Warning,Width);
                else D.Line(A-Cap,B+Cap,Level ? T.Accent : (S.Width>11 ? T.Icon : T.Secondary),Width);
            }
        }
    }
    ++D.Z;
    D.Label(X,Y+6,TEXT("A R D E N"),27,T.Icon,true);
    D.Label(X,Y+63,TEXT("FREE RIDE   /   01 + 02"),12,T.Accent,true);
    D.Box(X,Y+104,160,2,T.Border);
    D.Label(X,Y+136,TEXT("Схема дорог"),16,T.Text,true);
    auto Legend=[&](int Row,C Color,const TCHAR* Caption)
    {
        D.Box(X,Y+199+Row*36,24,4,Color);
        D.Label(X+35,Y+188+Row*36,Caption,13,T.Text);
    };
    Legend(0,T.Icon,TEXT("Объездная"));
    Legend(1,T.Secondary,TEXT("Улицы"));
    Legend(2,T.Accent,TEXT("Мосты"));
    Legend(3,T.Warning,TEXT("Тоннели"));
    D.Label(Center.X-290,Y+31,TEXT("01   /   GORN"),16,T.Text,true);
    D.Label(Center.X+135,Y+31,TEXT("02   /   BLACKWOOD"),15,T.Accent,true);
    const V Gate=ToMap({600,-100});
    for (int I=-7;I<=7;++I)
        D.Box(Gate.X-1,Gate.Y+I*8,2,4,T.Warning);
    D.Label(X,Y+570,TEXT("↑  N"),17,T.Accent,true);
    D.Label(X,Y+616,TEXT("250 m"),13,T.Secondary);
    D.Box(X,Y+646,250*Scale,3,T.Text);
    D.Box(X,Y+640,2,9,T.Text);
    D.Box(X+250*Scale,Y+640,2,9,T.Text);

    struct FPlace { const TCHAR* Code; const TCHAR* Name; V At; };
    const FPlace Places[]={
        {TEXT("01"),TEXT("Motor Yard"),{-116,-96}},
        {TEXT("02"),TEXT("Garage 17"),{-47,22}},
        {TEXT("03"),TEXT("Gorn Works"),{66,-141}},
        {TEXT("04"),TEXT("Fuel Station"),{100,100}},
        {TEXT("05"),TEXT("Blackwood Gate"),{578,-100}},
        {TEXT("06"),TEXT("The Undercroft"),{27,320}},
        {TEXT("07"),TEXT("St. Jude Hospital"),{-430,-540}},
        {TEXT("08"),TEXT("Ironhold Prison"),{255,557}},
        {TEXT("B01"),TEXT("Furnace"),{-340,-320}},
        {TEXT("B02"),TEXT("Cinder"),{0,320}},
        {TEXT("B03"),TEXT("Rivet"),{-590,0}},
        {TEXT("T04"),TEXT("Salt Pit"),{0,-510}},
        {TEXT("T05"),TEXT("Mourning"),{-340,510}},
        {TEXT("T06"),TEXT("Coal Cut"),{-340,0}},
        {TEXT("T07"),TEXT("Customs"),{453,-100}}
    };
    const FPlace East[]={
        {TEXT("09"),TEXT("Central Square"),{842,-4}},
        {TEXT("10"),TEXT("The Arcade"),{1019,-126}},
        {TEXT("11"),TEXT("Elm Gardens"),{1019,176}},
        {TEXT("12"),TEXT("Motor Court"),{690,55}}
    };
    D.Label(X,Y+339,TEXT("Blackwood"),17,T.Accent,true);
    for (int I=0;I<UE_ARRAY_COUNT(East);++I)
    {
        const auto& Place=East[I];
        D.Label(X,Y+379+I*32,Place.Code,13,T.Accent,true);
        D.Label(X+34,Y+379+I*32,Place.Name,13,T.Text);
        const V Pin=ToMap(Place.At);
        D.Box(Pin.X-14,Pin.Y-10,28,21,T.Background);
        ++D.Z;
        D.Label(Pin.X-9,Pin.Y-9,Place.Code,11,T.Accent,true);
        --D.Z;
    }
    const float List=Origin.X+275;
    D.Label(List,Y+6,TEXT("Ориентиры"),19,T.Text,true);
    D.Label(List,Y+353,TEXT("Мосты и тоннели"),19,T.Text,true);
    for (int I=0;I<UE_ARRAY_COUNT(Places);I++)
    {
        const auto& Place=Places[I];
        const C Color=I<8 ? T.Icon : I<11 ? T.Accent : T.Warning;
        const float Top=Y+(I<8 ? 58+I*34 : 402+(I-8)*30);
        D.Label(List,Top,Place.Code,13,Color,true);
        D.Label(List+58,Top,Place.Name,14,T.Text);
        V At=ToMap(Place.At);
        V Label=At;
        if (I==4) Label+=V(10,-36);
        if (I==14) Label+=V(-9,23);
        if (I==5) Label+=V(35,-25);
        if (I==9) Label+=V(-25,15);
        if ((Label-ToMap(Position)).Size()<22 && !Front) Label.Y-=28;
        if (Label!=At) D.Line(At,Label,Color,2);
        ++D.Z;
        D.Box(Label.X-18,Label.Y-11,36,22,T.Background);
        D.Label(Label.X-(I<8?9:14),Label.Y-9,Place.Code,11,Color,true);
        --D.Z;
    }
    if (!Front)
    {
        ++D.Z;
        const V Here=ToMap(Position),F(FMath::Cos(Bearing),FMath::Sin(Bearing)),R(-F.Y,F.X);
        for (int Sign:{-1,1}) D.Line(Here+F*10,Here-F*8+R*(Sign*8),T.Background,10);
        ++D.Z;
        for (int Sign:{-1,1}) D.Line(Here+F*10,Here-F*8+R*(Sign*8),T.Icon,5);
        D.Box(Here.X-3,Here.Y-3,6,6,T.Warning);
        D.Label(X,Y+519,TEXT("►  Вы здесь"),14,T.Icon,true);
    }
    D.Box(List,Origin.Y+290,360,56,T.Selection);
    D.Label(List+18,Origin.Y+305,TEXT("Esc    /    Назад"),15,T.Icon,true);
}

void SAscentInterface::Speedometer(FInk D,float W,float H) const
{
    const auto& T=Theme;
    const float X=W-302,Y=H-140;
    D.Box(X,Y,260,98,T.Background,.94f);
    D.Box(X,Y,4,98,T.Accent);
    ++D.Z;
    D.Label(X+17,Y+1,FString::Printf(TEXT("%03d"),Speed),42,T.Icon,true);
    D.Label(X+143,Y+38,TEXT("km/h"),14,T.Secondary,true);
    D.Box(X+211,Y+17,35,46,T.Selection);
    D.Label(X+220,Y+22,Gear<0?TEXT("R"):Gear==0?TEXT("N"):FString::FromInt(Gear),20,T.Accent,true);
    if (Lights) D.Label(X+145,Y+12,TEXT("LIGHTS"),10,T.Accent,true);
    for (int I=0;I<29;I++)
        D.Box(X+17+I*8,Y+79,6,6,I*8<Speed ? (I>=23?T.Warning:T.Accent) : T.Block);
}


void SAscentInterface::Map(FInk D,float Bottom) const
{
    const auto& T=Theme;
    constexpr float X=34,W=348,H=222;
    const float Y=Bottom-H-64;
    const V Heading(FMath::Cos(Bearing),FMath::Sin(Bearing)), Right(-Heading.Y,Heading.X);
    const V Center(X+W*.5,Y+H*.5);
    const V Pin=Center-Heading*LookAhead;
    auto Point=[&](V World){ return Pin+(World-Position)*Zoom; };
    D.Box(X-1,Y-1,W+2,H+36,T.Border);
    D.Box(X,Y,W,H,T.Background);
    D.Out.PushClip(FSlateClippingZone(D.Rect(X,Y,W,H)));
    ++D.Z;
    const V Origin=Point(V::ZeroVector);
    for (float I=FMath::Fmod(float(Origin.X-X),50*Zoom); I<W; I+=50*Zoom)
        D.Box(X+I,Y,1,H,T.Surface,.65f);
    for (float I=FMath::Fmod(float(Origin.Y-Y),50*Zoom); I<H; I+=50*Zoom)
        D.Box(X,Y+I,W,1,T.Surface,.65f);
    for (const auto& B:Blocks)
    {
        const V P=Point({B.X-B.Z*.5,B.Y-B.W*.5});
        if (P.X>X+W || P.Y>Y+H || P.X+B.Z*Zoom<X || P.Y+B.W*Zoom<Y) continue;
        D.Box(P.X,P.Y,B.Z*Zoom,B.W*Zoom,T.Block);
        D.Box(P.X,P.Y,B.Z*Zoom,1,T.Road);
        D.Box(P.X,P.Y,1,B.W*Zoom,T.Border);
    }

    // Draw the two edges of each road before the fill so junctions remain continuous.
    const C Bridge=T.Accent, Tunnel=T.Warning;
    for (int Level=-1;Level<=1;Level++)
    {
        for (int Pass=0;Pass<3;Pass++)
        {
            ++D.Z;
            for (const auto& Road:Streets)
            {
                if (Road.Level!=Level) continue;
                V A=Point(V(Road.Start)),B=Point(V(Road.End));
                if (FMath::Max(A.X,B.X)<X-16 || FMath::Min(A.X,B.X)>X+W+16 ||
                    FMath::Max(A.Y,B.Y)<Y-16 || FMath::Min(A.Y,B.Y)>Y+H+16) continue;
                const float Width=FMath::Clamp(Road.Width*Zoom,5.f,15.f);
                // Slate uses flat line caps. Overlap the joins, including curved ring segments.
                const V Cap=(B-A).GetSafeNormal()*(Level==0 ? Width*.32f : 1.15f);
                A-=Cap;
                B+=Cap;
                if (!Pass) D.Line(A,B,T.Background,Width+3);
                else if (Pass==1)
                    D.Line(A,B,Level<0 ? Tunnel : Level>0 ? Bridge : (Road.Width>=9 ? T.Icon : T.Secondary),Width);
                else if (Level<0)
                {
                    D.Line(A,B,T.Background,Width*.56f);
                    const V Mid=(A+B)*.5;
                    D.Line(Mid+(A-Mid)*.53,Mid+(B-Mid)*.53,Tunnel,2);
                }
                else if (Level>0) D.Line(A,B,T.Panel,Width*.36f);
                else if (Road.Width>=13) D.Line(A,B,T.Road,Width*.22f);
            }
        }
    }
    ++D.Z;
    const auto* Mode=PC->GetWorld()->GetAuthGameMode<AAscentWalkGameMode>();
    if (Mode && Mode->Gate.IsValid())
    {
        const V Gate=Point(V(Mode->Gate->GetActorLocation())*.01);
        if (!Mode->Gate->IsClear()) D.Box(Gate.X-2,Gate.Y-10,4,20,T.Warning);
        else for (int S : {-1,1}) D.Box(Gate.X-2,Gate.Y+S*10-2,4,4,T.Accent);
    }
    D.Out.PopClip();

    ++D.Z;
    TArray<V,TInlineAllocator<6>> Used;
    auto Mark=[&](V World,const TCHAR* Caption,float Size,bool Remote)
    {
        const V Delta=Point(World)-Center;
        const double Edge=FMath::Max(FMath::Abs(Delta.X)/(W*.5-Size*.5-9),FMath::Abs(Delta.Y)/(H*.5-19));
        if (Edge>1 && !Remote) return;
        V P=Center+Delta/FMath::Max(1.,Edge);
        if ((P-Pin).Size()<Size*.5+17) P.Y+=P.Y<Pin.Y ? -38 : 38;
        for (int Shift : {0,-1,1,-2,2})
        {
            const V Spot(P.X,P.Y+Shift*26);
            if (Spot.Y<Y+12 || Spot.Y>Y+H-12 || Used.ContainsByPredicate([&](V Q){
                return FMath::Abs(Spot.X-Q.X)<55 && FMath::Abs(Spot.Y-Q.Y)<25;
            })) continue;
            Used.Add(Spot);
            const V Tip=Edge>1 ? Spot+Delta.GetSafeNormal()*14 : Point(World);
            if ((Spot-Tip).Size()>10) D.Line(Spot,Tip,T.Accent,2);
            D.Box(Tip.X-2,Tip.Y-2,4,4,T.Accent);
            ++D.Z;
            D.Box(Spot.X-Size*.5-1,Spot.Y-11,Size+2,22,T.Background);
            D.Box(Spot.X-Size*.5,Spot.Y-10,Size,20,T.Selection);
            D.Box(Spot.X-Size*.5,Spot.Y+9,Size,2,T.Accent);
            D.Label(Spot.X-Size*.5+6,Spot.Y-10,Caption,12,T.Icon,true);
            --D.Z;
            break;
        }
    };
    int32 Number=0;
    for (int32 I=0;I<Streets.Num();++I)
    {
        const auto& Road=Streets[I];
        if (!Road.Level) continue;
        while (Streets.IsValidIndex(I+1) && Streets[I].End.Equals(Streets[I+1].Start)
               && Road.Level==Streets[I+1].Level) ++I;
        ++Number;
        const V Along=(V(Road.End)-V(Road.Start)).GetSafeNormal();
        const V Mid=(V(Road.Start)+V(Streets[I].End))*.5;
        const V Badge=Mid+V(Along.Y,-Along.X)*(25/Zoom);
        if ((Point(Badge)-Pin).Size()>44)
            Mark(Badge,*FString::Printf(TEXT("%s%02d"),Road.Level>0 ? TEXT("B") : TEXT("T"),Number),48,false);
    }
    Mark({842,-4},TEXT("SQUARE"),76,false);
    Mark({1019,-126},TEXT("ARCADE"),76,false);
    Mark({1019,176},TEXT("ELM"),46,false);
    Mark({690,55},TEXT("P"),28,false);
    Mark({27,320},TEXT("PARK"),60,false);
    Mark({-430,-540},TEXT("ST. JUDE"),84,false);
    Mark({255,557},TEXT("PRISON"),74,false);
    Mark({-47,22},TEXT("17"),32,Position.X<580);
    Mark({100,100},TEXT("GAS"),49,Position.X<580);
    Mark({578,-100},TEXT("GATE"),58,Position.X>165 && Position.X<790 && FMath::Abs(Position.Y+100)<140);
    Mark({66,-141},TEXT("WORKS"),74,false);
    Mark({-116,-96},TEXT("YARD"),59,false);
    D.Z+=2;
    // Keep the car legible over the lightest road and the darkest building alike.
    for (int I=0;I<16;I++)
    {
        const double A=I*UE_DOUBLE_PI/8, B=(I+1)*UE_DOUBLE_PI/8;
        D.Line(Pin+V(FMath::Cos(A),FMath::Sin(A))*15,
            Pin+V(FMath::Cos(B),FMath::Sin(B))*15,T.Warning,3);
    }
    for (int S : {-1,1})
        D.Line(Pin+Heading*11,Pin-Heading*8+Right*(9*S),T.Background,11);
    ++D.Z;
    for (int S : {-1,1})
        D.Line(Pin+Heading*11,Pin-Heading*8+Right*(9*S),T.Icon,5);
    D.Line(Pin+Heading*6,Pin-Heading*4,T.Warning,5);

    ++D.Z;
    const float Bar=Y+H;
    D.Box(X,Bar,W,34,T.Panel);
    const TCHAR* Area=Position.X>600 ? TEXT("BLACKWOOD") : Position.X>230 && FMath::Abs(Position.Y+100)<18 && Altitude>-3 ? TEXT("GATE 02") :
        Position.Y<-265 ? TEXT("NORTH") : Position.Y>265 ? TEXT("SOUTH") :
        Position.X<-265 ? TEXT("WEST") : Position.X>265 ? TEXT("EAST") : TEXT("CORE");
    D.Label(X+9,Bar+6,Area,Position.X>600?9:13,T.Text,true);
    D.Box(X+94,Bar+15,14,4,Bridge);
    D.Label(X+113,Bar+8,TEXT("BRIDGE"),10,T.Secondary,true);
    for (int I=0;I<3;I++) D.Box(X+167+I*6,Bar+15,4,3,Tunnel);
    D.Label(X+188,Bar+8,TEXT("TUNNEL"),10,T.Secondary,true);
    D.Label(X+263,Bar+4,TEXT("25 m"),10,T.Text);
    D.Box(X+264,Bar+23,25*Zoom,2,T.Secondary);
    D.Label(X+309,Bar+7,TEXT("N"),12,T.Icon,true);
    D.Line({X+328,Bar+20},{X+332,Bar+11},T.Accent);
    D.Line({X+332,Bar+11},{X+336,Bar+20},T.Accent);
}

int32 SAscentInterface::OnPaint(const FPaintArgs&,const FGeometry& G,const FSlateRect&,FSlateWindowElementList& Out,
    int32 Layer,const FWidgetStyle&,bool) const
{
    const float Scale=Factor(G);
    float W=G.GetLocalSize().X/Scale,H=G.GetLocalSize().Y/Scale;
    const auto& T=Theme;
    FInk D{G,Out,Layer,Scale,1};
    if (Page==EPage::Atlas)
    {
        CityMap(D,W,H);
        return Layer+24;
    }
    if (Page==EPage::Game)
    {
        D.Fade=Fade;
        if (Crossing.IsValid() && Crossing->Elapsed<3.25f)
        {
            const auto* Region=Crossing->Current();
            const float Age=Crossing->Elapsed;
            const bool Gentle=Reduced || UAscentSettings::Get()->GentleCrossing;
            const float Phase=FMath::Clamp(Age/Crossing->Seconds,0.f,1.f);
            if (Phase<1 && !Gentle)
            {
                const float FrontX=W*((Crossing->bAcross?Phase:1-Phase)*1.6f-.3f);
                TArray<FSlateGradientStop> Stops;
                for (int I=-4;I<=4;++I)
                {
                    const float Taper=1-FMath::Abs(I*.25f);
                    C Glow=T.Icon;
                    Glow.A=.115f*Taper*Taper*FMath::Sin(Phase*PI);
                    Stops.Emplace(FVector2f((I+4)*W*.075f,(I+4)*H*.125f),Glow);
                }
                FSlateDrawElement::MakeGradient(Out,D.Z,D.Rect(FrontX-W*.3f,0,W*.6f,H),MoveTemp(Stops),Orient_Vertical);
            }
            const float Reveal=FMath::SmoothStep(.72f,1.08f,Age)*(1-FMath::SmoothStep(2.55f,3.25f,Age));
            D.Box(W/2-145,66,290,86,T.Background,.79f*Reveal);
            ++D.Z;
            D.Box(W/2-145,66,3,86,T.Accent,Reveal);
            D.Label(W/2-119,74,Region->City,23,T.Icon,true,Reveal);
            D.Label(W/2-118,119,FString::Printf(TEXT("ARDEN   /   TIER %02d"),Region->Tier),12,T.Accent,true,Reveal);
        }
        if (District) Map(D,H);
        const bool ShowSpeed=Chase && PC.IsValid() && !PC->IsDebugVisible();
        if (ShowSpeed) Speedometer(D,W,H);
        float Y=H-(ShowSpeed ? 196 : 82);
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
            Hint(AscentKeys::Headlights,Lights ? TEXT("Выключить фары") : TEXT("Включить фары"),CameraHint);
        }
        return Layer+20;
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
        D.Label(84,H-115,TEXT("GORN"),27,T.Text,true);
        const TCHAR* Tips[]={TEXT(""),TEXT("Gorn — первый ярус Republic of Arden."),TEXT("Для посадки подойдите к борту остановившегося автомобиля."),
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
        D.Label(164,181,TEXT("R E P U B L I C    O F    A R D E N"),12,T.Accent,true);
        D.Label(104,224,TEXT("A S C E N T"),62,T.Text,true);
        D.Label(110,H-70,TEXT("G O R N    /    0 1"),12,T.Secondary,true);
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
        case 38: Choose(2); Key(EKeys::Enter); break;
        case 41: Check(Page==EPage::Atlas && !Streets.IsEmpty(),TEXT("front map")); Shot(TEXT("AtlasFront")); break;
        case 43: Key(EKeys::Escape); break;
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
        case 104: Choose(13); Key(EKeys::Enter); break;
        case 128: Shot(TEXT("Keys")); break;
        case 131: Key(EKeys::Escape); Key(EKeys::Escape); break;
        case 155: Key(EKeys::Enter); Shot(TEXT("Loading")); break;
        }
        return;
    }
    auto* Car=Cast<AascentPawn>(P->GetPawn());
    switch(F)
    {
    case 60:
        Check(District && Blocks.Num()>=130 && !Streets.IsEmpty(),TEXT("district"));
        // Offscreen window capture can rotate the test pawn before the first scripted input.
        P->SetIgnoreLookInput(true);
        P->SetControlRotation(FRotator(0,-90,0));
        P->ConsoleCommand(TEXT("Input.+key W 1"));
        break;
    // Approach for 1.33 s at 30 Hz. Entry range includes the vertical distance to the chassis origin.
    case 100: P->ConsoleCommand(TEXT("Input.-key W")); break;
    case 139: Shot(TEXT("Foot")); Check(Available && FMath::IsNearlyEqual(Bearing,-HALF_PI,.02f),TEXT("entry")); break;
    case 146: P->SetIgnoreLookInput(false); P->ConsoleCommand(TEXT("Input.+key E 1")); break;
    case 149: P->ConsoleCommand(TEXT("Input.-key E")); break;
    case 185: Shot(TEXT("Driver")); Check(Car && Available && FMath::Abs(Bearing)<.03f,TEXT("driver")); break;
    case 194: P->ConsoleCommand(TEXT("Input.+key I 1")); break;
    case 197: P->ConsoleCommand(TEXT("Input.-key I")); break;
    case 204: P->ConsoleCommand(TEXT("Input.+key L 1")); break;
    case 210: P->ConsoleCommand(TEXT("Input.-key L")); break;
    case 217: Check(Lights && !Chase,TEXT("headlights")); Shot(TEXT("Lamps")); break;
    case 223: P->ConsoleCommand(TEXT("Input.+key C 1")); break;
    case 227: P->ConsoleCommand(TEXT("Input.-key C")); break;
    case 243: P->ConsoleCommand(TEXT("Input.+key Escape 1")); break;
    case 248: P->ConsoleCommand(TEXT("Input.-key Escape")); break;
    case 278: Shot(TEXT("Pause")); Check(Page==EPage::Pause && UGameplayStatics::IsGamePaused(P),TEXT("pause")); break;
    case 280: Choose(3); Key(EKeys::Enter); break;
    case 283: Check(Page==EPage::Atlas && UGameplayStatics::IsGamePaused(P),TEXT("pause map")); Shot(TEXT("Atlas")); break;
    case 285: Key(EKeys::Escape); break;
    case 286: Key(EKeys::Escape); break;
    case 307: Check(Car && State==EAscentEngineState::Running && !UGameplayStatics::IsGamePaused(P),TEXT("resume")); P->ConsoleCommand(TEXT("Input.+key W 1")); break;
    case 410: Check(Chase && Lights && Speed>20,TEXT("chase speed")); Shot(TEXT("Speed")); break;
    case 412: P->ConsoleCommand(TEXT("Input.+key C 1")); P->ConsoleCommand(TEXT("Input.+key L 1")); break;
    case 416: P->ConsoleCommand(TEXT("Input.-key C")); P->ConsoleCommand(TEXT("Input.-key L")); break;
    case 427: Check(!Chase && !Lights,TEXT("hood")); Shot(TEXT("Road")); P->ConsoleCommand(TEXT("Input.-key W")); Check(Position.X>-100,TEXT("movement")); break;
    case 441: P->PauseMenu(); break;
    case 461: Choose(4); Key(EKeys::Enter); break;
    case 482: Shot(TEXT("Confirm")); break;
    case 495: Returning=true; Choose(1); Key(EKeys::Enter); Shot(TEXT("LoadingBack")); break;
    }
}
#endif
