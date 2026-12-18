            if (!G.Hearing)
            {
                Soft(G.Plate.X,G.Plate.Y,184,113,{1,.65,.16,.7});
                Ring(G.Plate.X,G.Plate.Y,90,5,Ink);
                Ring(G.Plate.X,G.Plate.Y,90,3,Gold);
                Shine(G.Plate.X,G.Plate.Y-22,Gold);
            }
            else if (!G.Defeated)
            {
                // Leave exhaust on the stamping deck as the machine transfers.
                // Draw the danger rings and the cap over the debris.
                if (int Frame=G.PressFrame(); Frame>=0)
                {
                    auto Deck=G.Stations[G.StampPhase];
                    DrawTexture(DrillArt[23],X0+(Deck.X-360)*K,Y0+(Deck.Y-360)*K,720*K,540*K,
                        (Frame%8)/8.f,Frame/8*360.f/2520,.125f,360.f/2520);
                }
                if (int Frame=G.DustFrame(); Frame>=0)
                {
                    auto Dust=[&](auto P) {
                        DrawTexture(DrillArt[23],X0+(P.X-240)*K,Y0+(P.Y-180)*K,480*K,360*K,
                            Frame/16.f,2160.f/2520,1.f/16,180.f/2520);
                    };
                    Dust(G.Locked);
                    if (G.StampPhase==2 && G.Gap(G.SecondStamp,G.Locked)>1) Dust(G.SecondStamp);
                }
                auto Cap=G.Cover();
                Soft(Cap.X,Cap.Y+7,229,143,Ink);
                Detail(0,1,Cap.X,Cap.Y,176,120);
                Ring(Cap.X,Cap.Y,82,2.5f,Gold);
                Soft(Cap.X,Cap.Y,149,92,{1,.51,.05,float(.37+.28*sin(G.Time*6))});
                float Y=Cap.Y-65+5*sin(G.Time*4);
                for (int Side:{-1,1})
                {
                    Line(Cap.X+Side*14,Y-12,Cap.X,Y,9,Ink);
                    Line(Cap.X+Side*14,Y-12,Cap.X,Y,5,Gold);
                }
                if (!Pair) Ring(G.Plate.X,G.Plate.Y,90,4,Ice);
                if (G.LockedOn || G.Shock)
                {
                    auto Warn=[&](auto P,double R) {
                        const FLinearColor Hot(1,.13,.028);
                        double U=G.LockedOn ? 1-G.UntilStamp/G.Lead() : 1-G.Shock/G.ShockTime;
                        Ring(P.X,P.Y,R,8,Ink);
                        Ring(P.X,P.Y,R,4,Hot);
                        bool Timed=G.GoldStamp();
                        Ring(P.X,P.Y,R*(G.LockedOn ? U : 1+.45*U),Timed ? 7 : 3,Timed ? Gold : White);
                        if (G.LockedOn)
                        {
                            for (int J=0;J<11;++J)
                            {
                                double F=J/11.;
                                auto Start=G.Mobs[1].At;
                                Soft(Start.X+(P.X-Start.X)*F,Start.Y-100+(P.Y-Start.Y+100)*F,10,10,Hot);
                            }
                        }
                        else Soft(P.X,P.Y,2*R,1.2*R,{1,.23,.05,float(1-U)});
                    };
                    Warn(G.Locked,G.Blast());
                    if (G.StampPhase>=1) Warn(G.Stations[G.StampPhase],160);
                    if (G.StampPhase==2 && G.Gap(G.SecondStamp,G.Locked)>1) Warn(G.SecondStamp,115);
                    // The ram contacts stay on the old deck even if the vent
                    // launches the Custodian to its next station immediately.
                    if (G.Shock>G.ShockTime/2)
                    {
                        auto Deck=G.Stations[G.StampPhase];
                        float U=2*(1-G.Shock/G.ShockTime);
                        for (int Side:{-1,1})
                        {
                            float X=Deck.X+Side*85;
                            Soft(X,Deck.Y+17,94+38*U,36+17*U,{1,.48,.09,1-U});
                        }
                    }
                }
            }
