    // The stamped ruling persists. Telegraphs, footing and damage belong to
    // this attempt, just like the charge in the room that precedes it.
    static constexpr Point Stations[]={{849,441},{692,470},{1214,457}};
    static constexpr int PerPhase=20;
    int PhaseIndex=0, StampPhase=0, Vents=0, Page=0;
    double UntilStamp=0, Shock=0, Transfer=0;
    Point Locked{}, SecondStamp{};
    bool LockedOn=false, CompanionLeap=false;

    Point Cover() const
    {
        constexpr Point Caps[]={{676,595},{1188,537},{895,661}};
        return Caps[PhaseIndex];
    }
    double Lead() const { return 1.25-.13*PhaseIndex; }
    double Blast() const { return 125+13*StampPhase; }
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
        UntilStamp=3.6;
    }
    void Stamp(double Dt,bool Pair)
    {
        auto& Core=Mobs[1];
        if (Transfer)
        {
            Transfer=std::max(0.,Transfer-Dt);
            double U=Transfer/.95;
            U=U*U*(3-2*U);
            auto A=Stations[PhaseIndex-1], B=Stations[PhaseIndex];
            Core.At={B.X+(A.X-B.X)*U,B.Y+(A.Y-B.Y)*U};
        }
        Core.Flash=std::max(0.,Core.Flash-Dt);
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
            Shock=.36;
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
            Transfer=.95;
            UntilStamp=4.1-.35*PhaseIndex;
            return;
        }
        Progress.Result=Vents==3 ? Drainage::Diverted : Drainage::Broken;
        Live=Hearing=Hidden=false;
        Core.Fading=Shock=0;
        Page=1;
    }
