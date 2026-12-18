// Project the interface in the same 1672 x 941 safe area as the chapter.
{
    const FLinearColor Coral(1,.19,.105), Mint(.29,1,.59);
    auto Buttons=PadLabels::Current();
#if !UE_BUILD_SHIPPING
    if (Menu) Buttons=PadLabels::For(Walker.Pads.One.PlayStation);
#endif
    const TCHAR* UseKey=Pad ? Buttons.A : TEXT("E");
    const TCHAR* MenuKey=Pad ? Buttons.Menu : TEXT("Tab");
    const TCHAR* RetryKey=Pad ? Buttons.Y : TEXT("R");
    if (Story && G.State!=PumpRoom::Playing)
    {
        const bool Enter=G.State==PumpRoom::Arrival, Won=G.State==PumpRoom::Won;
        const auto& Gear=Walker.Night.Gear;
        const FLinearColor Accent=Enter ? Gold : Won ? Ice : Coral;
        Veil(.18f);
        Box(0,660,1672,281,Ink);
        Box(0,660,1672,3,Accent);
        Tile(22,30,590,350,350,White,0,0,.5,.5);
        Label(TEXT("FLOOR 01    /    THE UNDERWORKS"),396,686,27,604,Accent);
        Label(FString::Printf(TEXT("Jack    /    %s    /    Constitution %d"),
            Gear.Equipped() ? TEXT("Winter jacket") : TEXT("Thermal shirt"),Gear.Constitution()),
            1060,686,26,558,White);
        Label(Enter ? TEXT("Clear the pump floor") : Won ? TEXT("Passage cleared") : TEXT("Knocked out"),
            392,722,54,1130,White);
        const auto& Cue=Enter ? NightCast::Mark : Won ? NightCast::Clear : NightCast::Retry;
        Label(FString::Printf(TEXT("Duchess    /    %s"),UTF8_TO_TCHAR(Cue.Words)),
            396,791,32,1200,Ice);
        Label(Enter ? FString::Printf(TEXT("%s   Begin       /       %s   Quick       /       %s   Power       /       %s   Roll"),
            UseKey,Pad ? Buttons.X : TEXT("F"),Pad ? Buttons.Power : TEXT("G"),Pad ? Buttons.B : TEXT("Space")) :
            Won ? FString::Printf(TEXT("%s   Continue to the landing       /       %s   Replay encounter"),UseKey,RetryKey) :
            FString::Printf(TEXT("%s   Retry encounter"),RetryKey),
            396,870,28,1200,Accent);
        return;
    }
    if (Menu)
    {
        Veil(.48f);
        Box(225,100,1222,741,Ink);
        Box(225,100,1222,4,Gold);
        Label(TEXT("UNDERCAST"),289,149,28,600,Gold);
        Label(TEXT("Choose where to play"),287,186,55,997,White);
        const TCHAR* Place=InRoom ? TEXT("Sump") : Walker.InDrill ?
            Walker.Drill.Preview ? TEXT("preview") : Walker.Drill.StoryRoom ? TEXT("Underworks") : TEXT("Spillway")
            : TEXT("story");
        Label(FString::Printf(TEXT("%s   Resume %s"),MenuKey,Place),1093,149,26,292,Ice);
        auto Row=[&](int Y,const TCHAR* Key,const TCHAR* Name,const TCHAR* Detail,FLinearColor Accent) {
            Box(288,Y,1095,1,{.15,.16,.21});
            Box(290,Y+22,73,53,Accent);
            Label(Key,326,Y+31,34,64,Ink,true);
            Label(Name,398,Y+29,33,309,White);
            Label(Detail,729,Y+32,27,652,White);
        };
        Row(268,Pad ? Buttons.X : TEXT("F"),TEXT("Continue story"),
            Walker.InDrill && Walker.Drill.StoryRoom && !Walker.Drill.Preview ?
                TEXT("Return to the landing. Your progress is saved.") :
                TEXT("Follow Jack and Duchess. Progress is saved."),Gold);
        Label(TEXT("EXTRAS     /     Start fresh each time. Gear and rewards stay here."),290,389,26,1091,Ice);
        Row(435,Pad ? Buttons.RB : TEXT("G"),TEXT("Dungeon preview"),
            *FString::Printf(TEXT("All five rooms      /      %s   Counterweights"),Pad ? Buttons.LB : TEXT("3")),Ice);
        Row(531,UseKey,TEXT("Sump survival"),TEXT("Survive six waves solo and open the chest."),Ice);
        Row(627,Pad ? Buttons.B : TEXT("I"),TEXT("Spillway training"),TEXT("Try four loaner weapons. Targets respawn."),Ice);
        Box(288,723,1095,1,{.15,.16,.21});
#if (PLATFORM_MAC || PLATFORM_WINDOWS) && !UE_BUILD_SHIPPING
        const auto& Pads=Walker.Pads;
        FString Status=!Pads.One.Device && !Pads.Two.Device ?
            PLATFORM_WINDOWS ? TEXT("No controller detected. Connect an Xbox-compatible controller.") :
                TEXT("No controller detected. Pair one in Mac Bluetooth settings.") :
            !Pads.One.Device ? TEXT("Jack on keyboard    /    Duchess on controller") :
            !Pads.Two.Device ? Walker.InDrill ? TEXT("1 controller    /    J    Resume with Jack on keyboard") :
                TEXT("1 controller    /    J    Start Spillway with Jack on keyboard and Duchess on controller") :
            Walker.Second ? TEXT("2 controllers    /    Jack and Duchess playing") :
            FString::Printf(TEXT("2 controllers    /    Press %s on pad 2 to join the preview or training."),
                PadLabels::For(Pads.Two.PlayStation).Menu);
        Label(Status,289,763,25,1092,Ice);
#endif
        return;
    }
    if (G.State!=PumpRoom::Playing)
    {
        const bool Won=G.State==PumpRoom::Won;
        const FLinearColor Accent=Won ? Ice : Coral;
        Veil(.26f);
        Box(0,651,1672,290,Ink);
        Box(0,651,1672,3,Accent);
        Tile(3,23,579,362,362,White);
        Tile(22,1334,605,336,336,White,0,0,.5,.5);
        FString Title=Won ? TEXT("Room cleared") : TEXT("Knocked out");
        FString Detail=Won ? FString::Printf(TEXT("Chest opened   +10 scrap      /      %d scrap total      /      %d:%02d"),
            G.Scrap,int(T)/60,int(T)%60) :
            FString::Printf(TEXT("Wave %d   /   %d scrap      Dodge sideways or put a pump between you and a charge."),G.Wave,G.Scrap);
        FString Actions=FString::Printf(TEXT("%s   Play again          %s   Choose mode"),RetryKey,MenuKey);
        Label(TEXT("SUMP SURVIVAL    /    PRACTICE"),392,681,26,930,Accent);
        Label(Title,390,712,64,949,White);
        Label(Detail,392,791,30,956,White);
        Label(Actions,392,863,29,956,Accent);
        return;
    }

    // A short wash on the edges leaves the incoming attack visible.
    if (G.Hurt>0 || G.Healing>0)
    {
        float Strength=FMath::Max(float(G.Hurt/G.HurtDuration),float(G.Healing/G.HealDuration));
        FLinearColor Wash=G.Healing>0 ? Mint : Coral;
        Wash.A=.61f*Strength*Strength;
        for (int Side : {0,1672}) Soft(Side,470,540,1760,Wash);
    }

    // Jack's gauge is divided into quarters. The thinner line under Duchess
    // fills until she can draw attention again.
    Box(38,34,359,90,Ink);
    Tile(23,28,13,111,111,White);
    Box(38,123,359,2,Gold);
    Label(TEXT("JACK"),143,39,25,120,Gold);
    Label(FString::Printf(TEXT("%d / %d"),G.Health,G.MaxHealth),274,39,25,113,White);
    Box(141,66,243,21,G.Healing>0 ? Mint : Ink);
    Box(144,69,237,15,{.14,.03,.037});
    const float Life=237.f*G.Health/G.MaxHealth;
    Box(144,69,Life,15,{.96,.035,.06});
    Box(144,69,Life,3,{1,.91,.68,.56});
    // The health a confirmed hit just removed lingers as a pale segment.
    if (G.Hurt>0 && G.Healing<=0 && G.Wound>0)
        Box(144+Life,69,237.f*G.Wound/G.MaxHealth,15,{1,.91,.68,.85f*float(G.Hurt/G.HurtDuration)});

    const bool Drawing=G.Lure>0;
    const float Ready=Drawing ? 1 : FMath::Clamp(float(1-G.LureWait/G.LureCooldown()),0.f,1.f);
    Tile(6,337,85,51,37,White,0,0,.5,.36);
    Label(Drawing ? TEXT("Royal distraction!") : G.LureWait>0 ? TEXT("Duchess resting") : TEXT("Duchess ready"),
        144,86,24,190,Drawing ? Gold : Ice);
    Box(144,114,187,4,{.028,.12,.18});
    Box(144,114,187*Ready,4,Drawing ? Gold : Ice);

    const int Remaining=G.Alive();
    Box(1315,34,319,90,Ink);
    Box(1631,34,3,90,Gold);
    Label(Story ? FString(TEXT("UNDERWORKS    /    FLOOR 01")) :
        FString::Printf(TEXT("SUMP SURVIVAL    /    %d OF %d"),G.Wave,G.Waves),1334,44,25,280,Gold);
    Label(Remaining ? FString::Printf(TEXT("%d remaining"),Remaining) : FString(TEXT("Clear")),1334,80,28,145,White);
    if (Story) Label(FString::Printf(TEXT("CON  %d"),Walker.Night.Gear.Constitution()),1500,80,28,113,Ice);
    else Label(FString::Printf(TEXT("%d scrap"),G.Scrap),1500,80,28,113,G.Pickup>0 && !G.GotTonic ? Gold : White);

    if (Remaining && G.Bonus>=0)
    {
        const TCHAR* Active[]={TEXT("Fast strikes"),TEXT("+1 tonic supplied"),TEXT("Faster distractions")};
        Box(1360,124,274,37,Ink);
        Label(Active[G.Bonus],1497,128,24,254,Ice,true);
    }

    // Keep the button order fixed across input devices and during cooldowns.
    auto Action=[&](float Left,float Width,const TCHAR* Key,FString Name,FLinearColor Tint,float Fill=1.f){
        if (Story) Left+=95;
        Box(Left,856,Width,56,Ink);
        Label(Key,Left+13,869,26,71,Tint);
        Label(Name,Left+Width-67,869,26,118,Fill>=1 ? White : FLinearColor(.59,.63,.69),true);
        Box(Left,909,Width*FMath::Clamp(Fill,0.f,1.f),3,Tint);
    };
    const float StrikeReady=1-G.StrikeWait/(G.StrikeCooldown()*(G.Power ? 2 : 1));
    Action(130,202,Pad ? TEXT("L3") : TEXT("Shift"),TEXT("Sprint"),Gold);
    Action(335,198,Pad ? Buttons.X : TEXT("F"),TEXT("Quick"),Coral,StrikeReady);
    Action(536,198,Pad ? Buttons.Power : TEXT("G"),TEXT("Power"),Gold,StrikeReady);
    Action(737,189,Pad ? Buttons.B : TEXT("Space"),TEXT("Roll"),Ice,1-G.DodgeWait/G.DodgeDelay);
    Action(929,212,Pad ? Buttons.LB : TEXT("Q"),FString::Printf(TEXT("Heal x%d"),G.Tonics),Mint,G.Tonics>0 ? 1 : 0);
    Action(1144,188,RetryKey,TEXT("Retry"),Gold);
    if (!Story) Action(1335,198,MenuKey,Pad ? TEXT("Pause") : TEXT("Menu"),Gold);

    FString Prompt;
    if (!Remaining)
    {
        const int Near=G.Nearby();
        if (G.Wave==G.Waves)
            Prompt=Near==3 ? FString::Printf(TEXT("%s     Open the chest"),UseKey) :
                FString(TEXT("Claim the chest at the north wall"));
        else
        {
            const TCHAR* Options[]={TEXT("West   /   Faster strikes"),TEXT("East   /   Extra tonic"),
                TEXT("South   /   More distractions")};
            const int Order[]={0,2,1};
            for (int J=0;J<3;++J)
            {
                bool Here=Near==Order[J];
                int X=251+J*391;
                Box(X,796,388,46,Ink);
                if (Here) Box(X,796,388,3,Gold);
                FString Text=Here ? FString::Printf(TEXT("%s    %s"),UseKey,Options[Order[J]]) :
                    FString(Options[Order[J]]);
                Label(Text,X+194,805,26,360,Here ? Gold : White,true);
            }
            if (Near<0)
            {
                Box(705,749,262,43,Ink);
                Label(TEXT("Choose a pump"),836,757,26,237,Gold,true);
            }
        }
    }
    else if (G.Healing>0) Prompt=TEXT("Tonic used");
    else if (G.Pickup>0) Prompt=G.GotTonic ? TEXT("Tonic collected") : TEXT("Scrap collected");
    else if (Story)
    {
        bool Lane=false, Ring=false;
        for (const auto& E:G.Enemies)
            if (E.HP && E.Action==PumpRoom::Warn)
            {
                Lane |= E.Type==PumpRoom::Cindermaw;
                Ring |= E.Type==PumpRoom::Puffball;
            }
        if (Lane && Ring) Prompt=TEXT("Dodge clear of the arrows and the violet ring!");
        else if (Lane) Prompt=TEXT("Sidestep the orange arrows or take cover behind a pump.");
        else if (Ring) Prompt=TEXT("Leave the violet ring before the spores burst!");
        else if (Drawing) Prompt=TEXT("Duchess drew the marked creature away. Move in and strike.");
        else if (G.Health<=G.MaxHealth/3 && G.Tonics>0) Prompt=TEXT("Low health. Drink a tonic.");
        else Prompt=TEXT("Move close to strike. Clear both creatures.");
    }
    else if (T<6) Prompt=TEXT("Stay close to strike. Dodge out of marked areas.");
    else if (G.Health<=G.MaxHealth/3 && G.Tonics>0)
        Prompt=FString::Printf(TEXT("%s    Drink a tonic"),Pad ? Buttons.LB : TEXT("Q"));
    if (!Prompt.IsEmpty())
    {
        float Width=FMath::Clamp(Prompt.Len()*14.f+36,240.f,1220.f);
        Box(836-Width/2,796,Width,46,Ink);
        Label(Prompt,836,805,27,Width-28,White,true);
    }
}
