// Replay the real saved routes in separate unattended Mac processes.
void ASnowWalker::GalleryTest(APlayerController& PC,QuietNight::Input& Keys)
{
    using G=PumpGallery;
    const int Frame=GalleryStep;
    const bool Quick=FParse::Param(FCommandLine::Get(),TEXT("GalleryPreview"));
    const bool Reload=FParse::Param(FCommandLine::Get(),TEXT("GalleryReload"));
    const bool Film=FParse::Param(FCommandLine::Get(),TEXT("GalleryFilm"));
    auto Button=[&](FKey Key,bool Down) {
        PC.InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,Key,
            Down ? IE_Pressed : IE_Released,FPlatformTime::Cycles64()));
    };
    auto Fail=[&]() {
        UE_LOG(LogTemp,Error,TEXT("Gallery failure frame %d step %d room %d pair %d at %.1f %.1f stage %d gem %d"),
            Frame,Journey,int(InDrill),int(Second),Drill.Jack.At.X,Drill.Jack.At.Y,int(Drill.Progress.Stage),int(Drill.Progress.Gem));
        FPlatformMisc::RequestExitWithStatus(false,1);
    };
    if (Journey==99)
    {
        if (InDrill || RoomLine || Speaking || (Quick ? Night.Scene!=QuietNight::Prologue || Night.Drain!=Drainage{} :
            Night.Scene!=QuietNight::Landing || Night.Drain.Stage!=Drainage::Running)) return Fail();
        UE_LOG(LogTemp,Display,TEXT("Gallery test passed (scouted %d reload %d preview %d)"),int(Drill.Scout),int(Reload),int(Quick));
        FPlatformMisc::RequestExit(false);
        return;
    }
    if (Frame==10 || Frame==11) Button(Quick ? EKeys::Tab : EKeys::E,Frame==10);
    if (Quick && (Frame==24 || Frame==25)) Button(EKeys::G,Frame==24);
    if (!Quick && Frame==24) Keys.Use=true;
    if (Frame<32) return;
    if (!InDrill || !Drill.StoryRoom || Drill.Preview!=Quick || Frame>10000 || (Frame==46 && !Second) ||
        (Frame==75 && Second) || Drill.Scout==FParse::Param(FCommandLine::Get(),TEXT("Mechanical"))) return Fail();
    auto Shot=[&](const TCHAR* Name){ FScreenshotRequest::RequestScreenshot(Name,false,true); };
    if (Film)
    {
        // Capture the first seal of each room and the full gallery.
        if (Frame%2==0 && (!Drill.Seal || Drill.Zone==G::Gallery)) Shot(TEXT("GalleryFilm"));
    }
    else if (Frame==33) Shot(Reload ? TEXT("GalleryRestart") : TEXT("GalleryEntry"));
    else if (Frame==53) Shot(TEXT("GalleryPair"));
    if (Quick && (Frame==82 || Frame==83 || Frame==105 || Frame==106))
        Button(EKeys::Tab,Frame==82 || Frame==105);
    if (Quick && Frame==100 && (!Menu || Drill.Time>1.04 || !VoicePaused ||
        Speaking!=&NightCast::Intake || CaptionTime<=0)) return Fail();
    if (Quick && Frame==109 && (Menu || VoicePaused || Speaking!=&NightCast::Intake)) return Fail();
    if (Frame<(Quick ? 109 : 76)) return;
    if (Drill.Defeated) return Fail();
    if (Drill.Progress.Stage==Drainage::Running)
    {
        if (Drill.Progress.Rooms!=4 || Drill.Progress.Badges!=31) return Fail();
        if (Drill.Scout ? (!Reload && !Drill.Tricks) :
            (!Drill.Progress.Learned || !Drill.Progress.Active(Night.Gear))) return Fail();
        if (Drill.RestoredFor<1.35) return;
        Journey=99;
        Keys.Retry=true;
        return;
    }
    if (Reload) return Fail();
    if (Drill.Zone!=G::Gallery)
    {
        auto Move=DriveUnderworks(Drill,Keys.Use);
        Keys.X=Move.Stick.X;
        Keys.Y=Move.Stick.Y;
        if (Move.Dodge || PC.IsInputKeyDown(EKeys::SpaceBar)) Button(EKeys::SpaceBar,Move.Dodge);
        double Sample=Drill.Zone==G::Scales ? 4.02 : 3.36;
        if (!Film && Drill.Seal==0 && Drill.Time>=Sample && Drill.Time<Sample+.08)
        {
            const TCHAR* Names[]={TEXT("RunIntake"),TEXT("RunNursery"),TEXT("RunScales"),TEXT("RunConfluence")};
            Shot(Names[Drill.Zone]);
        }
        if (!Film && Drill.Cleared && Drill.Zone==G::Nursery &&
            G::Gap(Drill.Jack.At,G::Arch)>300 && G::Gap(Drill.Jack.At,G::Arch)<318) Shot(TEXT("RunCrossing"));
        return;
    }
    auto Go=[&](G::Point P) {
        if (G::Gap(Drill.Jack.At,P)<5) return true;
        auto V=PumpRoom::Unit(G::To(Drill.Jack.At,P));
        Keys.X=V.X;
        Keys.Y=V.Y;
        return false;
    };
    if (Drill.Scout)
    {
        if (Journey==0 && Go(G::Catch)) { Keys.Use=true; ++Journey; }
        else if (Journey==1) Go({866,542});
    }
    else
    {
        G::Point Stops[]={{1357,439},{1450,228},G::Bench,{1450,228},{1357,439},{856,494},{560,472},G::Plate};
        if (Journey<8 && Go(Stops[Journey]))
        {
            if (!Film && Journey==2) Shot(TEXT("GalleryWorkshop"));
            Keys.Use=Journey==2 || Journey==4 || Journey==6;
            if (Journey==7) { Keys.X=1; Keys.Y=.68; Button(EKeys::SpaceBar,true); }
            ++Journey;
        }
        if (Journey==8 && Drill.Jack.Dodge) { Button(EKeys::SpaceBar,false); ++Journey; }
    }
    if (!Film && Drill.Rush==G::Aiming && Drill.Mobs[0].Pulse>.5 && Drill.Mobs[0].Pulse<=.517) Shot(TEXT("GalleryLane"));
    if (!Film && Drill.Decoy>1.86 && Drill.Decoy<1.88) Shot(TEXT("GalleryEcho"));
}
