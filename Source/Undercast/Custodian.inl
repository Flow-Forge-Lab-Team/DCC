    // The stamped ruling persists. Telegraphs, footing and damage belong to
    // this attempt, just like the charge in the room that precedes it.
    static constexpr Point Stations[]={{849,441},{692,470},{1214,457}};
    static constexpr int PerPhase=20;
    static constexpr double ShockTime=.36, PlumeTime=1.48, TransferTime=.95;
    int PhaseIndex=0, StampPhase=0, Vents=0, Page=0;
    double UntilStamp=0, Shock=0, Plume=0, Transfer=0;
    Point Locked{}, SecondStamp{};
    bool LockedOn=false, CompanionLeap=false;

    Point Cover() const
    {
        constexpr Point Caps[]={{676,595},{1188,537},{895,661}};
        return Caps[PhaseIndex];
    }
    double Lead() const { return 1.25-.13*PhaseIndex; }
    double Blast() const { return 125+13*StampPhase; }
    bool GoldStamp() const { return LockedOn && UntilStamp<=Timely; }
    bool CounterOpen() const { return Counter && !Defeated; }

    // Presentation only. Use the stamp clocks even if a slow frame skips a pose.
    int PressFrame() const
    {
        if (!Hearing || Defeated) return -1;
        if (LockedOn && UntilStamp<=.2) return std::min(4,int((.2-UntilStamp)*25));
        return Plume ? std::min(41,5+int((PlumeTime-Plume)*25+1.e-8)) : -1;
    }
    int ImpactFrame(double Delay,int Rate) const
    {
        double Age=PlumeTime-Plume-Delay;
        if (!Hearing || Defeated || Age<0) return -1;
        int Frame=int(Age*Rate+1.e-8);
        return Frame<16 ? Frame : -1;
    }
    int DustFrame() const { return ImpactFrame(0,30); }
    int FurnaceFrame() const { return CounterOpen() ? ImpactFrame(.1,20) : -1; }
    int CustodianPose() const
    {
        auto Frame=[](int First,int Count,double Progress) {
            return First+std::clamp(int(Progress*Count),0,Count-1);
        };
        if (LockedOn)
        {
            // Shorten the lift as the fight speeds up. Keep the pause at full
            // extension and the final 150 ms downstroke in all three phases.
            if (GoldStamp()) return Frame(24,8,1-UntilStamp/.15);
            return Frame(8,16,(Lead()-UntilStamp)/(Lead()-Timely-.12));
        }
        // Pose 32 and its open-furnace twin 44 both land on the damage tick.
        // A vent can start a transfer on that very tick. Show the hit first.
        if (Shock) return Frame(CounterOpen() ? 44 : 32,12,1-Shock/ShockTime);
        if (CounterOpen()) return Counter>.2 ? 55 : Frame(56,8,1-Counter/.2);
        if (Transfer) return 0;
        return 7-std::abs(int(std::fmod(Time*7,14.))-7);
    }
    bool InStamp(Point P) const
    {
        return Gap(P,Locked)<=Blast() || (StampPhase>=1 && Gap(P,Mobs[1].At)<=160) ||
               (StampPhase==2 && Gap(P,SecondStamp)<=115);
    }
    void Summon()
    {
        for (auto& E:Mobs) E={Stations[0],0,0,0,-1,0};
        Mobs[1]={Stations[0],0,0,0,-1,3*PerPhase};
        Damage=0;
        Rush=Idle;
        Last=Challenge;
        Live=Hearing=true;
        Hidden=false;
        Decoy=Notice=Pressure=0;
        Plume=0;
        UntilStamp=3.6;
    }
    void Stamp(double Dt,bool Pair)
    {
        auto& Core=Mobs[1];
        if (Transfer)
        {
            Transfer=std::max(0.,Transfer-Dt);
            double U=Transfer/TransferTime;
            U=U*U*(3-2*U);
            auto A=Stations[PhaseIndex-1], B=Stations[PhaseIndex];
            Core.At={B.X+(A.X-B.X)*U,B.Y+(A.Y-B.Y)*U};
        }
        Core.Flash=std::max(0.,Core.Flash-Dt);
        Plume=std::max(0.,Plume-Dt);
        Shock=std::max(0.,Shock-Dt);
        UntilStamp-=Dt;
        if (!LockedOn && UntilStamp<=Lead())
        {
            // The plate redirects the machine to the weight nearest the cap.
            // Once marked, the impact can't chase a player through a roll.
            // The impact fades at the old station even if it opens the next vent.
            StampPhase=PhaseIndex;
            Locked=Jack.At;
            if ((Pair || PursuingOrder) && Gap(Cat.At,Cover())<Gap(Locked,Cover())) Locked=Cat.At;
            if (Decoy && Gap(EchoAt,Cover())<Gap(Locked,Cover())) Locked=EchoAt;
            SecondStamp=Gap(Locked,Jack.At)<1 && Pair ? Cat.At : Jack.At;
            if (Gap(SecondStamp,Locked)<1)
                SecondStamp=Along(Locked,{Locked.X<860 ? 1. : -1.,0},237);
            LockedOn=true;
        }
        int Stop=(2-PhaseIndex)*PerPhase;
        if (UntilStamp<=0)
        {
            // One shared opportunity, even when both seats time the same stamp.
            // Test the takeoff point so rolling across the rim still counts.
            for (Player* P:{&Jack,&Cat})
            {
                double Duration=P==&Jack ? PumpRoom::DodgeTime : DodgeTime;
                if (!P->Dodge && InStamp(P->At)) Hurt(*P,Pair);
                // Both timers advanced by Dt. Restore the fraction of this
                // tick after impact so the first gold frame always counts.
                double LeftAtImpact=P->Dodge-UntilStamp;
                if ((P==&Jack || Pair) && P->Dodge && LeftAtImpact+1.e-9>=Duration-Timely && InStamp(P->RollFrom))
                    Counter=CounterWindow;
            }
            Plume=PlumeTime;
            Shock=ShockTime;
            LockedOn=false;
            UntilStamp=3.8-.4*PhaseIndex;
            if (!Guard()) { Live=false; Defeated=true; return; }
            if (Gap(Locked,Cover())<=82)
            {
                ++Vents;
                Core.Life=Stop;
            }
        }
        if (Core.Life>Stop) return;
        Core.Life=Stop;
        Counter=0;
        LockedOn=PursuingOrder=false;
        if (Stop)
        {
            ++PhaseIndex;
            Transfer=TransferTime;
            UntilStamp=4.1-.35*PhaseIndex;
            return;
        }
        Progress.Result=Vents==3 ? Drainage::Diverted : Drainage::Broken;
        Live=Hearing=Hidden=false;
        Core.Fading=Shock=0;
        Page=1;
    }
