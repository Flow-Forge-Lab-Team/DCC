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
    auto Go=[&](G::Point P) {
        if (G::Gap(Drill.Jack.At,P)<5) return true;
        auto V=PumpRoom::Unit(G::To(Drill.Jack.At,P));
        Keys.X=V.X;
        Keys.Y=V.Y;
        return false;
    };
    if (Drill.Progress.Stage==Drainage::Running)
    {
        if (Drill.Progress.Rooms!=4 || Drill.Progress.Badges!=31) return Fail();
        if (Drill.Scout ? (!Reload && !Drill.Tricks) : !Drill.Progress.Learned) return Fail();
        const auto Outcome=Drill.Scout ? Drainage::Diverted : Drainage::Broken;
        if (Reload && (Drill.Progress.Result!=Outcome || (!Drill.Scout && !Drill.Infused()))) return Fail();
        if (Drill.RestoredFor<1.35) return;
        if (!Reload && Journey<20)
        {
            if (!Drill.Scout && !Drill.Progress.Active(Night.Gear)) return Fail();
            Journey=Drill.Scout ? 40 : 20;
        }
        // Return the crystal to the bench and bind it to the warhammer.
        if (!Reload && Journey<40)
        {
            if (Journey<23)
            {
                G::Point Path[]={{1357,439},{1450,228},G::Bench};
                if (Go(Path[Journey-20])) { Keys.Use=Journey==22; ++Journey; }
            }
            else if (Journey<=32)
            {
                if (Journey<=24) Button(EKeys::I,Journey==23);
                else if (Journey<=30) Button(EKeys::Q,Journey%2);
                else Button(EKeys::G,Journey==31);
                if (Journey==30 && !Film) Shot(TEXT("FieldKit"));
                ++Journey;
            }
            else if (!Drill.Infused() || Drill.Gear!=3 || Drill.Kit) return Fail();
            else if (Go(Journey==33 ? G::Point{1450,228} : G::Point{1357,439})) Journey=Journey==33 ? 34 : 40;
            return;
        }
        if (!Reload && !Drill.Page)
        {
            if (!Drill.Hearing) Keys.Use=Go(G::Plate);
            else
            {
                constexpr G::Point BehindArm{940,402};
                const bool Sightline=Quick && Drill.Scout && !Drill.PhaseIndex;
                if (Drill.Scout)
                {
                    Keys.Use=!Drill.PursuingOrder && !Drill.LockedOn;
                    // In the menu preview, look through the raised arm without
                    // the player marker. Walk back to call Duchess again.
                    if (Quick && !Film)
                    {
                        // One down/up pair to hide the HUD, another to show it.
                        if (Journey<(Sightline ? 42 : 44))
                        {
                            Button(EKeys::H,Journey%2==0);
                            ++Journey;
                        }
                        Go(Sightline ? BehindArm : G::Plate);
                    }
                }
                else if (Journey==40 && Drill.LockedOn && Drill.UntilStamp<.74)
                {
                    Keys.Y=Drill.UntilStamp<.23;
                    if (Keys.Y && !Drill.Jack.Dodge) Button(EKeys::SpaceBar,true);
                    if (Drill.Jack.Dodge)
                    {
                        Button(EKeys::SpaceBar,false);
                        Journey=41;
                    }
                }
                else if (G::Gap(Drill.Jack.At,Drill.Mobs[1].At)>125) Go(Drill.Mobs[1].At);
                else Keys.Alt=true;
                if (!Film && Drill.Counter>1.65 && Drill.Counter<1.667) Shot(TEXT("CounterOpen"));
                if (Drill.CounterHit && Journey==41)
                {
                    if (!Film) Shot(TEXT("CounterStrike"));
                    Journey=42;
                }
                if (!Film && Drill.LockedOn && Drill.UntilStamp>.54 && Drill.UntilStamp<.557)
                    Shot(TEXT("CustodianStamp"));
                if (!Film && Drill.GoldStamp() && Drill.UntilStamp>.24 && Drill.UntilStamp<.257)
                {
                    if (Sightline)
                    {
                        if (!Drill.Hidden || G::Gap(Drill.Jack.At,BehindArm)>=5) return Fail();
                        Shot(TEXT("CustodianBehind"));
                    }
                    else Shot(TEXT("CustodianGold"));
                }
                if (!Film && Drill.Shock==G::ShockTime) Shot(TEXT("CustodianImpact"));
                if (!Film && Drill.Shock>.16 && Drill.Shock<=.177) Shot(TEXT("CustodianSteam"));
                if (!Film && Drill.Transfer>.46 && Drill.Transfer<.477) Shot(TEXT("CustodianTransfer"));
                if (!Film && !Drill.Scout && Drill.Jack.Streak==2 && Drill.Jack.Strike>.21 && Drill.Jack.Strike<.227)
                    Shot(TEXT("CustodianStrike"));
            }
            return;
        }
        if (Drill.Progress.Result!=Outcome) return Fail();
        if (!Reload && !Drill.Scout && Journey<42) return Fail();
        if (Drill.Page && RoomLine) return;
        if (Drill.Page && Journey<90)
        {
            if (Journey<80)
            {
                if (!Film) Shot(Drill.Page==1 ? TEXT("Settlement") : Drill.Page==2 ? TEXT("Viewers") : TEXT("Crown"));
                Journey=80;
            }
            else
            {
                Keys.Use=Drill.Page!=3;
                Journey=Keys.Use ? 42 : 90;
            }
            return;
        }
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
        if (!Film && Drill.Zone==G::Scales && !Drill.Seal)
        {
            // Press and release once on either side of the roll. The
            // non-film exercise advances these rooms in 80 ms steps.
            int Tick=FMath::RoundToInt(Drill.Time/.08);
            if (Quick && (Tick==41 || Tick==42 || Tick==52 || Tick==53))
                Button(EKeys::H,Tick==41 || Tick==52);
            if (Tick==47)
            {
                if (Drill.Hidden!=Quick || !Drill.Jack.Dodge || Drill.Rush!=G::Aiming) return Fail();
                Shot(Quick ? TEXT("CounterweightsHidden") : TEXT("CounterweightsRoll"));
            }
            if (Tick==55 && Drill.Hidden) return Fail();
        }
        if (!Film && Drill.Zone==G::Intake && Drill.Spray>.98 && Drill.Spray<=1.06)
        {
            const TCHAR* Jets[]={TEXT("JetLeft"),TEXT("JetRight"),TEXT("JetExit")};
            Shot(Jets[Drill.Seal]);
        }
        double Sample=Drill.Zone==G::Scales ? 4.02 : 3.36;
        if (!Film && Drill.Seal==0 && Drill.Time>=Sample && Drill.Time<Sample+.08)
        {
            const TCHAR* Names[]={TEXT("RunIntake"),TEXT("RunNursery"),TEXT("RunScales"),TEXT("RunConfluence")};
            Shot(Names[Drill.Zone]);
        }
        if (!Film && Drill.Cleared && Drill.Zone==G::Nursery)
        {
            // The last walking step before crossing 300 can span more than 18 units.
            double Distance=G::Gap(Drill.Jack.At,G::Arch);
            if (Distance>300 && Distance<=300+.08*G::WalkSpeed) Shot(TEXT("RunCrossing"));
        }
        return;
    }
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
