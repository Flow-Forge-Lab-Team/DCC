        // World-space cues stay on the ground through zoom and HUD toggles.
        // Cool light and airborne spores sit under both the warning rings and the actors.
        if (G.Zone==G.Nursery && !G.Choosing())
        {
            for (int D:{-1,1})
            {
                auto P=G.Island(D);
                float Drift=sin(G.Time*1.1+D);
                Soft(P.X,P.Y+24,358,152,{.28,.11,.72,.18f+.06f*Drift});
                Soft(P.X-D*62+Drift*12,254,142,558,{.08,.74,1,.11f+.035f*Drift});
                int Frame=G.SporeFrame(D);
                if (Frame<0) continue;
                DrawTexture(DrillArt[21],X0+(P.X-222)*K,Y0+(P.Y-345)*K,418*K,314*K,
                    (Frame%8)/8.f,(Frame/8)/8.f,.125f,.125f,FLinearColor::White);
            }
        }
        if (G.Zone==G.Confluence) for (int D:{-1,1})
        {
            auto P=G.Island(D);
            float R=G.IslandRadius();
            Soft(P.X,P.Y+15,R*3,R*1.83f,Ink);
            Detail(1,0,P.X,P.Y-8,R*2.1f,R*1.76f);
            for(int J=0;J<10;++J)
                Soft(P.X+52*cos(G.Time*3+J*2.4),P.Y-12+27*sin(G.Time*3+J*2.4),16,8,{.41,1,1,.6});
        }
        // The last jet and the open doorway share the same frame.
        if (G.Zone==G.Intake && G.Spray)
        {
            const bool Full=G.SweptMask!=0;
            const float T=G.Refill-G.Spray, D=G.FromRight ? -1 : 1;
            const float Length=G.RunLength, Head=G.Crest();
            // The floor stays dry until the falling water hits it.
            if (Head>0)
            {
                // Each layer follows the actual lane. Taper and fade the two ends
                // with vertex colours so the wake never cuts across the brass.
                FCanvasTriangleItem Wave(FCanvasUVTri{},DrillArt[19]->GetResource());
                Wave.BlendMode=SE_BLEND_Translucent;
                Wave.TriangleList.Reset(24);
                struct Vertex { FVector2D At,UV; FLinearColor Tint; };
                auto Triangle=[&](Vertex A,Vertex B,Vertex C) {
                    auto& Face=Wave.TriangleList.Emplace_GetRef();
                    Face.V0_Pos=A.At; Face.V0_UV=A.UV; Face.V0_Color=A.Tint;
                    Face.V1_Pos=B.At; Face.V1_UV=B.UV; Face.V1_Color=B.Tint;
                    Face.V2_Pos=C.At; Face.V2_UV=C.UV; Face.V2_Color=C.Tint;
                };
                auto WaterTile=[&](float Start,float End,float Rise,float U,float V,float Height,float Alpha) {
                    if (Alpha<=0) return;
                    auto Corner=[&](float Along,float Down) {
                        float X=836+D*(Along-Length/2);
                        float Fade=FMath::Min(1.f,(24+FMath::Min(Along,Length-Along))/96);
                        float H=(Height*(Down-.5f)-Rise)*(.58f+.42f*Fade)*(Full ? 1.f : .42f);
                        return Vertex{{X0+K*X,Y0+K*(G.Jet(X)+H)},
                            {(U+Along-Start)/2048,(V+Down*Height)/3680},{1,1,1,Alpha*Fade*(Full ? 1.f : .62f)}};
                    };
                    float A=FMath::Max(-24.f,Start);
                    for (float Limit:{72.f,Length-72,Length+24})
                    {
                        float B=FMath::Min(Limit,End);
                        if (B<=A) continue;
                        Triangle(Corner(A,0),Corner(A,1),Corner(B,1));
                        Triangle(Corner(A,0),Corner(B,1),Corner(B,0));
                        A=B;
                    }
                };
                float Wet=FMath::Min(1.f,Head/126);
                WaterTile(-32,Head,0,0,0,192,FMath::Min(Wet,float(G.Spray)*2.3f));
                for (int Layer:{1,2})
                {
                    float Speed=Layer==1 ? 642 : 1120;
                    float U=756+(Length-Head)/G.JetSpeed*Speed;
                    float Strength=FMath::Clamp((1.25f-T)*2.6f,0.f,Wet);
                    WaterTile(-24,Head,0,U-24,Layer*192,192,Strength);
                }
                float Beyond=(Head-Length)/G.JetSpeed;
                if (Beyond<.17f)
                {
                    int Frame=FMath::Min(23,int(36*(T-G.Flight)));
                    float Fade=FMath::Min(Wet,(.17f-Beyond)*6), X=FMath::Min(Head,Length);
                    WaterTile(X-208,X+128,16,336*(Frame%6),576+224*(Frame/6),224,Fade);
                }
                Canvas->DrawItem(Wave);
            }
            // The horn faces away. Its brass rim masks the start of the arc.
            int Frame=int(30*T);
            if (Frame<(Full ? 24 : 18))
            {
                int Cell=Frame+(Full ? 0 : 24);
                float X=G.FromRight ? 1272 : 64;
                DrawTexture(DrillArt[19],X0+X*K,Y0+420*K,336*K,288*K,
                    (Cell%6+int(G.FromRight))*336.f/2048,(1664+Cell/6*288.f)/3680,D*336/2048,288.f/3680);
            }
            if (T<.48f)
            {
                float X=G.FromRight ? 1459 : 213;
                Ring(X,701,45+60*T,5,{.35,1,1,1-T/.48f});
                Soft(X,701,125,79,{.18,.85,1,.64f*(1-T/.48f)});
            }
        }
        if (G.Spores)
        {
            auto P=G.Mobs[5].At;
            int F=std::min(23,int(24*(1-G.Spores/G.SporeTime)));
            DrawTexture(DrillArt[20],X0+(P.X-224)*K,Y0+(P.Y-172)*K,448*K,304*K,
                (F%6)/6.f,(F/6)/4.f,1.f/6,.25f);
        }
        if (G.Cleared)
        {
            Soft(836,260,212,229,{1,.68,.16,.7f});
            if (G.Zone<G.Confluence) Detail(1,1,713,300,128,116);
            for (int J=0; J<3; ++J)
                for (int D : {-1,1})
                {
                    float Y=308+J*23-10*sin(G.Time*4);
                    Line(836,Y,836+D*25,Y+11,5,Gold);
                }
        }
        else if (G.Zone==G.Intake && !G.Interval)
        {
            bool Ready=!G.Spray && G.Caught()>=2;
            auto C=Ready ? Ice : Gold;
            // Moving water runs between the two brass lips even before a release.
            // Follow the actual sloped lane on seals two and three.
            if (!G.Spray)
                for (int J=0;J<32;++J)
                {
                    double X=fmod(87*J+G.Time*118,1100.);
                    X=G.Seal==1 ? 1386-X : 286+X;
                    double Y=G.Jet(X);
                    Soft(X,Y,169,121,{.035,.59,.88,Ready ? .13f : .065f});
                    Soft(X,Y+46*sin(6.8*J+G.Time),49,4,{.48,.91,1,.59f});
                }
            for (auto& M:G.Mobs)
                if (M.Life && G.InJet(M.At))
                {
                    Soft(M.At.X,M.At.Y,115,65,{.02,.95,1,.58f});
                    Ring(M.At.X,M.At.Y,49,6,Ink);
                    Ring(M.At.X,M.At.Y,49,3,Ice);
                }
            for (bool Right:{false,true})
            {
                if (G.Spray || G.Seal==(Right ? 2 : 1)) continue;
                float X=Right ? 1459 : 213;
                Soft(X,701,160,98,{C.R,C.G,C.B,.62f});
                Ring(X,701,57+5*sin(G.Time*4),4,C);
                auto P=G.Valve(Right);
                for (int Side:{-1,1})
                {
                    float Tip=P.X+(Right ? 1 : -1)*(18+7*sin(G.Time*5));
                    float Back=Tip+(Right ? -19 : 19);
                    Line(Back,P.Y+Side*12,Tip,P.Y,8,Ink);
                    Line(Back,P.Y+Side*12,Tip,P.Y,4,C);
                }
            }
            for (int D:{-65,65})
            {
                for (int J=0; J<26; ++J)
                {
                    float X=291+J*42;
                    Line(X,G.Jet(X)+D,X+41,G.Jet(X+41)+D,5,{.036,.047,.065,.73});
                    Line(X,G.Jet(X)+D,X+34,G.Jet(X+34)+D,2.5f,C);
                }
            }
        }
        else if (G.Zone==G.Nursery && G.Mobs[5].Life)
        {
            auto P=G.Mobs[5].At;
            for (int I=1;I<10;++I)
            {
                auto& M=G.Mobs[I];
                if (G.Baited&(1<<I))
                {
                    Soft(M.At.X,M.At.Y,123,80,{1,.31,.9,.97f});
                    Ring(M.At.X,M.At.Y,39,4,{1,.79,1});
                }
            }
            Ring(P.X,P.Y,G.Radius(5),3,{.84,.31,1,.8});
            for (int J=0; J<16; ++J)
            {
                double A=J*PI/8+G.Time*.53;
                Soft(P.X+146*sin(A),P.Y+86*cos(A)-8*sin(J+G.Time*3),9,9,{1,.54,1,.9});
            }
        }
        else if (G.Zone==G.Confluence || (G.Zone==G.Scales && G.Mobs[0].Life))
        {
            for (int I=0; I<(G.Zone==G.Scales ? 1 : 2); ++I)
            {
                auto P=G.Mark(I);
                float X=P.X,Y=P.Y,R=G.Zone==G.Scales ? 76 : 84;
                auto C=G.Load[I]>=1 ? Ice : Gold;
                Soft(X,Y+6,2.8*R,1.73*R,Ink);
                Detail(0,1,X,Y,2.1*R,1.47*R);
                Ring(X,Y+4,R,7,{.35,.15,.045});
                Ring(X,Y,R,4,C);
                Ring(X,Y,R-10,2,C);
                Soft(X,Y,170,98,{C.R,C.G,C.B,G.Load[I]>=1 ? .93f : .28f});
                if (!G.Interval && G.Load[I]<1)
                {
                    float H=Y-57+5*sin(G.Time*4);
                    View.Seals[I]={X,H-5};
                    for (int D : {-1,1})
                    {
                        Line(X+D*13,H-11,X,H,9,Ink);
                        Line(X+D*13,H-11,X,H,4,C);
                    }
                }
                for (int J=0; J<G.Load[I]*48; ++J)
                {
                    double A=PI*J/24, B=A+PI/24;
                    Line(X+R*sin(A),Y-R*.588*cos(A),X+R*sin(B),Y-R*.588*cos(B),7,Ice);
                }
            }
        }
