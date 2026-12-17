        auto Panel=[&](float X,float Y,float Width,float Height,FLinearColor C) {
            DrawRect(C,L+X*S,Top+Y*S,Width*S,Height*S);
        };
        Panel(0,0,1672,941,{.001,.003,.008,.74});
        DrawTexture(DrillArt[17],L+260*S,Top+181*S,1152*S,582*S,0,0,1,1);
        auto Use=W.Pad ? JackPad.A : TEXT("E");
        if (G.Kit)
        {
            Text(TEXT("JACK    /    FIELD KIT"),836,268,34,Gold);
            Panel(835,320,2,257,{.17,.21,.26});
            for (int I=0; I<2; ++I)
            {
                int Id=I ? G.Browse : G.Gear;
                float X=590+I*492;
                Text(I ? TEXT("COMPARE") : TEXT("IN HAND"),X,315,24,I ? Ice : White);
                // The kit has its own close renders of Jack's guard. Anchor
                // both boots and shadow to the panel even as the camera widens.
                float Feet=X+(I ? 20 : -20);
                DrawTexture(Art[4],L+(Feet-90)*S,Top+460*S,180*S,46*S,0,0,1,1,Ink);
                DrawTexture(DrillArt[18],L+(X-150)*S,Top+329*S,300*S,180*S,
                    Id*.25f,((Coat ? 2 : 0)+I)*.25f,.25f,.25f);
                auto Take=G.Takes[Id];
                Text(Names[Id],X,523,35,White);
                Text(FString::Printf(TEXT("%.1f hits/s    ·    Reach %.0f    ·    Stun %.1fs"),1/Take.End,
                    Take.Reach+(Id==G.Socket && !(Id%2) ? 60 : 0),Take.Stun),X,568,24,White);
            }
            FString Socket=G.Socket>=0 ? FString::Printf(TEXT("Crystal set in %s   /   Recover at the workshop"),Names[G.Socket]) :
                G.Progress.Gem==Drainage::Missing ? TEXT("The keeper lends a sword. Clear seals to salvage weapons.") :
                G.Progress.Gem==Drainage::Loose ? FString::Printf(TEXT("%s   Fit & equip    /    %s"),
                    W.Pad ? JackPad.Power : TEXT("G"), G.Browse%2 ? TEXT("Power strikes hit all around you") :
                    TEXT("A longer, wider cut")) : TEXT("Crystal set in a coat   /   Recover at the workshop");
            Text(Socket,836,619,27,Ice);
            Text(FString::Printf(TEXT("%s   Compare  %d / %d       %s   Equip       %s   Close"),
                W.Pad ? JackPad.LB : TEXT("Q"),G.Browse+1,G.Unlocked,Use,W.Pad ? JackPad.RB : TEXT("I")),836,686,26,Gold);
        }
        else
        {
            bool SavedDrive=G.Progress.Result==Drainage::Diverted;
            Text(G.Page==1 ? TEXT("THE UNDERWORKS    /    SHIFT ENDED") :
                 TEXT("UNDERCAST    /    FIRST AUDIENCE REPORT"),836,279,32,Gold);
            if (G.Page==1)
            {
                Detail(0,1,836,364,144,100);
                Text(SavedDrive ? TEXT("Three vents opened") : TEXT("The drive is broken"),836,463,51,White);
                Text(SavedDrive ? TEXT("The pumps run by themselves. The night shift goes home.") :
                     TEXT("The lower houses are dry. The keeper needs a hand crew."),836,546,31,Ice);
            }
            else
            {
                Panel(835,355,2,194,{.17,.21,.26});
                for (int I=0; I<2; ++I)
                {
                    float X=586+500*I;
                    DrawTexture(DrillArt[8],L+(X-60)*S,Top+314*S,120*S,134*S,
                        (I ? 1516.f : 36.f)/1672,788.f/941,120.f/1672,134.f/941);
                    Text(I ? TEXT("DUCHESS") : TEXT("JACK"),X,469,29,I ? Ice : Gold);
                    Text(!I ? TEXT("48,291") : G.Page==2 ? TEXT("Counting...") : TEXT("14,827,306"),
                        X,533,53,White);
                }
                Text(G.Page==3 ? TEXT("SPONSOR OFFERS PENDING") : TEXT("LIVE VIEWERS"),836,598,26,Ice);
            }
            Text(FString::Printf(TEXT("%s    %s"),Use,G.Page==3 ? TEXT("Back to the gallery") : TEXT("Next")),836,682,27,Gold);
        }
