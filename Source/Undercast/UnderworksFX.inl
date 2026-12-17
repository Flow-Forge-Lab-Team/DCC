        // World-space cues stay on the ground through zoom and HUD toggles.
        if (G.IslandRadius()) for (int D:{-1,1})
        {
            auto P=G.Island(D);
            float R=G.IslandRadius();
            Soft(P.X,P.Y+15,R*3,R*1.83f,Ink);
            if (G.Zone==G.Nursery)
            {
                Detail(0,0,P.X,P.Y-23,R*2.22f,R*2);
                Soft(P.X-17,P.Y-45,72,46,{.97,.15,.84,float(.34+.22*sin(G.Time*3))});
            }
            else
            {
                Detail(1,0,P.X,P.Y-8,R*2.1f,R*1.76f);
                for(int J=0;J<10;++J)
                    Soft(P.X+52*cos(G.Time*3+J*2.4),P.Y-12+27*sin(G.Time*3+J*2.4),16,8,{.41,1,1,.6});
            }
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
        else if (G.Zone==G.Intake)
        {
            bool Ready=G.Caught()>=2;
            auto C=Ready ? Ice : Gold;
            for (bool Right:{false,true})
            {
                if (G.Seal==(Right ? 2 : 1)) continue;
                float X=Right ? 1457 : 214;
                Soft(X,702,135,94,C);
                Ring(X,702,53+6*sin(G.Time*4),4,White);
                auto P=G.Valve(Right);
                Ring(P.X,P.Y,65,3,C);
            }
            for (int D:{-65,65})
            {
                for (int J=0; J<26; ++J)
                {
                    float X=291+J*42;
                    Line(X,G.Jet(X)+D,X+24,G.Jet(X+24)+D,2.5f,C);
                }
            }
            if (G.Spray)
                for (int J=0; J<108; ++J)
                {
                    float X=fmod(G.Time*915+J*237,1130.);
                    X=G.Seal==1 ? 1398-X : 274+X;
                    float Y=G.Jet(X)+54*sin(J*17.+G.Time*3);
                    Soft(X,Y,192,40,{.055,.68,1,float(.49*G.Spray)});
                    Soft(X,Y,38,7,{.83,1,1,float(.6*G.Spray)});
                }
        }
        else if (G.Zone==G.Nursery && G.Mobs[5].Life)
        {
            auto P=G.Mobs[5].At;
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
                for (int J=0; J<9; ++J) Ring(X,Y+6,R-9*J,12,Ink);
                Ring(X,Y+4,R,7,{.35,.15,.045});
                Ring(X,Y,R,4,C);
                Ring(X,Y,R-10,2,C);
                Soft(X,Y,170,98,{C.R,C.G,C.B,.43f});
                for (int D : {-1,1})
                    for (int B : {-1,1}) Line(X+D*29,Y,X,Y+B*18,4,C);
                for (int J=0; J<G.Load[I]*48; ++J)
                {
                    double A=PI*J/24, B=A+PI/24;
                    Line(X+R*sin(A),Y-R*.588*cos(A),X+R*sin(B),Y-R*.588*cos(B),7,Ice);
                }
            }
        }
