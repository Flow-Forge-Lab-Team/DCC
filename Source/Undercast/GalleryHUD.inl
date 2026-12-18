        using Room=PumpGallery;
        const bool Pad=W.Pad;
        const FString Exit=Pad ? FString::Printf(TEXT("%s   Return"),JackPad.Y) : TEXT("R   Return    Tab   Menu");
        if (Upper<.5f) Text(Exit,1486,88,22,White);
        Text(Upper>=.5f ? Exit : G.Preview ? TEXT("Preview   /   Unsaved") : Pad ? TEXT("Down   Hide HUD") : TEXT("H   Hide HUD"),173,94,22,White);
        const auto Gem=G.Progress.Gem;
        FString Goal=Flow ? TEXT("The pumps are running") : G.Live ? TEXT("Hold the brass plate") :
            G.Scout ? TEXT("Follow Duchess’s lead   /   Pull the chain") : TEXT("Bypass the lock   /   Turn the red wheel");
        FString Hint=G.Progress.Active(Bag) ? (G.Progress.Learned ? TEXT("Echo   /   Your double has weight") :
            TEXT("Echo   /   Dodge to leave a double")) : Gem==Drainage::Missing ?
            TEXT("Optional   /   Search the upper workshop") : TEXT("Return to the workshop to reclaim the crystal");
        if (G.Live && !G.Progress.Active(Bag)) Hint=TEXT("Watch the charge and the violet pulse");
        if (G.Notice && G.Last==Room::Finish) Hint=G.Preview ? TEXT("Pumps running   /   Return to the brass plate") : TEXT("Jack   +40 XP        Duchess   +40 XP");
        else if (G.Notice && (G.Last==Room::Wind || G.Last==Room::Pull)) Hint=TEXT("Line primed   /   The mechanism is latched");
        else if (G.Rush==G.Down) Hint=TEXT("Crossfire!");
        const TCHAR* Rooms[]={TEXT("THE INTAKE"),TEXT("MUSHROOM BEDS"),TEXT("COUNTERWEIGHTS"),
            TEXT("CONFLUENCE"),TEXT("PUMP GALLERY")};
        Text(Rooms[G.Zone],191,48,26,Gold);
        if (Approach)
        {
            const TCHAR* Tasks[]={TEXT("Draw two hunters into the water lane"),
                TEXT("Lure hunters into the violet ring"),TEXT("Lure a charge across the brass seal"),
                TEXT("Stand on both plates until they turn blue")};
            Goal=FString::Printf(TEXT("%d / 5     %s"),int(G.Zone)+1,Tasks[G.Zone]);
            Hint=FString::Printf(TEXT("Seal %d / 3     Or defeat the pack"),G.Seal+1);
            if (G.Zone==Room::Intake)
            {
                const TCHAR* Which=G.Seal==0 ? TEXT("either") : G.Seal==1 ? TEXT("the right") : TEXT("the left");
                Hint=FString::Printf(TEXT("Seal %d / 3    ·    %d in lane    ·    Use %s valve or fight"),G.Seal+1,G.Caught(),Which);
                if (G.Spray) Hint=TEXT("Jet refilling    /    Wait for two blue rings");
                else if (G.Caught()>=2) Goal=TEXT("Jet ready    /    Reach a glowing valve");
            }
            if (G.Zone==Room::Scales && G.Mobs[0].Life)
            {
                const TCHAR* Plans[]={TEXT("Line up the charge with the brass seal"),
                    TEXT("Slip past the brutes to the far seal"),TEXT("Follow the moving seal until it stops")};
                Goal=FString::Printf(TEXT("Seal %d / 3    ·    %s"),G.Seal+1,Plans[G.Seal]);
                Hint=Pair ? FString::Printf(TEXT("Closest draws the charge    /    Tracking %s"),
                    G.DrawnByCat(Pair) ? TEXT("Duchess") : TEXT("Jack")) : TEXT("Tracking Jack    /    Or defeat the pack");
                if (G.Rush==G.Aiming || G.Rush==G.Charging)
                {
                    Goal=G.ReachesSeal(G.Mark(),G.End) ? TEXT("On target!    /    Dodge clear") : TEXT("Off target    /    Dodge clear");
                    Hint=TEXT("Orange lane locked");
                }
                else if (G.Rush==G.Returning)
                {
                    Goal=TEXT("The seal is still intact");
                    Hint=TEXT("Try again    /    Or defeat the pack");
                    if (Pair && G.Gap(G.Jack.At,G.Mark())<G.SealRadius && G.DrawnByCat(true))
                        Hint=TEXT("Duchess, step back so Jack can draw it");
                    if (Pair && G.Gap(G.Cat.At,G.Mark())<G.SealRadius && !G.DrawnByCat(true))
                        Hint=TEXT("Jack, step back so Duchess can draw it");
                }
            }
            if (G.Zone==Room::Confluence && G.PursuingOrder && !Pair) Hint=TEXT("Duchess will take the blue mark    /    Hold the other plate");
            if (G.Zone==Room::Scales && !G.Mobs[0].Life)
            {
                Goal=TEXT("Defeat the remaining hunters");
                Hint=FString::Printf(TEXT("Seal %d / 3"),G.Seal+1);
            }
            if (G.Zone==Room::Nursery)
            {
                Hint=G.Baited ? TEXT("Get clear of the spores!") : TEXT("Dodge out when their paws glow    /    Or fight");
                if (!G.Mobs[5].Life)
                {
                    Goal=TEXT("Puffball down");
                    Hint=TEXT("Defeat the remaining hunters");
                }
                else if (!G.HunterMask(false))
                {
                    Goal=TEXT("Only the puffball remains");
                    Hint=TEXT("Strike between bursts");
                }
                if (G.Interval || G.Choosing())
                {
                    Goal=G.Choosing() ? TEXT("Choose one mushroom bed") :
                        G.Scattered ? TEXT("Hunters caught in the spores!") : TEXT("First pack defeated");
                    Hint=TEXT("Left    3 brutes stomp      /      Right    4 runners leap");
                }
            }
            else if (G.Interval)
            {
                Goal=G.Clever ? TEXT("Seal broken    /    Tideglass secured on room clear") :
                    TEXT("Seal broken    /    The next pack is closing in");
                if (G.SweptMask)
                    Goal=FString::Printf(TEXT("%d hunters caught    /    Tideglass on room clear"),std::popcount(unsigned(G.SweptMask)));
                Hint=FString::Printf(TEXT("Seal %d / 3 complete    /    Guard replenished"),G.Seal+1);
            }
            if (G.DoorOpen())
            {
                Goal=TEXT("Door open    /    Take the lit stairs together");
                Hint=TEXT("Pack defeated    /    Guard refills in the next room");
            }
        }
        else if (G.Live && (G.Mobs[5].Life || G.Mobs[6].Life))
        {
            Goal=TEXT("5 / 5     Break the puffballs to unlock the plate");
            Hint=G.Progress.Active(Bag) ? TEXT("Or dodge off the plate to leave a double") :
                TEXT("Or let the violet pulse stun a charging beast on the plate");
        }
        const TCHAR* Cheers[]={TEXT("The crowd roars at the flood!"),TEXT("They’re chanting for the mushrooms!"),
            TEXT("The stands shake with every charge!"),TEXT("The balcony erupts in applause!"),
            TEXT("The whole gallery is on its feet!")};
        if ((Approach || (G.Notice && G.Last==Room::Finish)) && (G.Progress.Badges&(1<<G.Zone)))
        {
            Goal=FString::Printf(TEXT("%s    /    Tideglass +1    /    Max guard +1"),UTF8_TO_TCHAR(Drainage::Honors[G.Zone]));
            Hint=FString::Printf(TEXT("%s    %s"),Cheers[G.Zone],Flow ? TEXT("Pumps running   +40 XP each") : TEXT("Take the lit stairs"));
            if (Flow && G.Preview) Hint=TEXT("Pumps running    /    The brass plate is ready");
        }
        if (G.DoorOpen() && G.Zone<G.Confluence)
            Hint=FString::Printf(TEXT("%s salvaged    /    %s  Compare gear     /    Take the lit stairs"),
                Names[G.Zone+1],Pad ? JackPad.RB : TEXT("I"));
        if (G.Zone==Room::Scales && (G.Hoist || G.Interval))
        {
            Goal=G.SealStrike ? TEXT("Charge caught!") : TEXT("Pack defeated");
            Hint=G.Cleared ? TEXT("Last lock released    /    Gate opening") :
                FString::Printf(TEXT("Gate lock %d of 3 released"),G.Seal+1);
        }
        if (Flow && !(G.Notice && G.Last==Room::Finish))
        {
            Goal=G.Progress.Result==Drainage::Pending ? TEXT("The Custodian is coming   /   Reach the brass plate") :
                 TEXT("Shift complete    /    Replay the report on the brass plate");
            Hint=G.Progress.Result==Drainage::Broken ? TEXT("Hand crew on duty") :
                G.Progress.Result==Drainage::Diverted ? TEXT("Automatic drainage restored") :
                TEXT("Breaking its drive leaves the neighbors on pump duty");
        }
        if (G.Hearing && !G.Defeated)
        {
            Goal=FString::Printf(TEXT("THE CUSTODIAN    /    Phase %d of 3    /    Vents %d"),G.PhaseIndex+1,G.Vents);
            Hint=G.LockedOn ? (G.GoldStamp() ? TEXT("Dodge now!") : TEXT("Dodge when the white ring turns gold")) :
                !Pair && G.PursuingOrder ? TEXT("Duchess is drawing the stamp") :
                !Pair ? TEXT("Bait a stamp onto gold, fight, or call Duchess from the blue plate") :
                    TEXT("Draw the stamp to the gold vent, then dodge   /   Or fight");
            DrawRect(Ink,L+635*S,Top+109*S,402*S,16*S);
            DrawRect({.19,.03,.015},L+638*S,Top+112*S,396*S,10*S);
            DrawRect({1,.08,.02},L+638*S,Top+112*S,396*S*G.Mobs[1].Life/G.Mobs[1].MaxLife,10*S);
        }
        if (G.Defeated) Goal=TEXT("Guard broken    /    Your completed rooms are safe");
        auto Action=G.Available(G.Jack.At,false);
        auto Partner=Pair ? G.Available(G.Cat.At,true) : Room::None;
        bool Assist=Partner!=Room::None && (Action==Room::None || Action==Room::Fit);
        if (Assist) Action=Partner;
        if (Action==Room::Call && (Pair || G.PursuingOrder || G.LockedOn)) Action=Room::None;
        if (Action!=Room::None)
        {
            const TCHAR* Actions[]={TEXT(""),TEXT("Pull chain"),TEXT("Turn wheel"),TEXT("Take echo crystal"),
                Coat ? TEXT("Fit to oilskin   /   Dodge leaves a double") :
                    Bag.Equipped() ? TEXT("Fit to jacket   /   Dodge leaves a double") :
                                     TEXT("Put on jacket and fit   /   Dodge leaves a double"),
                TEXT("Workshop   /   Recover crystal"),TEXT(""),TEXT("Release jet"),
                TEXT("Continue together"),TEXT("Retry this room"),
                G.Hearing ? TEXT("Send Duchess to the gold vent") : TEXT("Send Duchess to the other plate"),
                TEXT("Face the Custodian"),TEXT("Replay audience report"),
                TEXT("Stir the left bed    /    3 brutes"),TEXT("Stir the right bed    /    4 runners")};
            Hint=FString::Printf(TEXT("%s%s   %s"),Assist ? TEXT("Duchess   ") : TEXT(""),
                Assist ? CatPad.A : Pad ? JackPad.A : TEXT("E"),Actions[Action]);
        }
        if (Action==Room::Flush)
            Hint=G.Caught()<2 ? TEXT("Wait for two hunters in the lane or fight") :
                FString::Printf(TEXT("%s     %d in the lane"),*Hint,G.Caught());
        if (G.Hearing && !G.Defeated && G.CounterHit) Hint=TEXT("Counter hit    /    +3 damage");
        else if (G.Hearing && G.CounterOpen()) Hint=TEXT("Perfect dodge    /    Strike now for +3 damage");
        if (Action==Room::Fit) Hint+=FString::Printf(TEXT("     /     %s   Fit to weapon"),Pad ? JackPad.RB : TEXT("I"));
        if (!G.Preview && W.Slot.Message==ChapterSlot::Notice::Failed) Hint=TEXT("Save failed   /   F5 to retry");
        bool Hit=G.Jack.Hurt || (Pair && G.Cat.Hurt);
        auto Color=Hit || G.Guard()<=2 ? FLinearColor(1,.27,.11) : Ice;
        Text(FString::Printf(TEXT("Guard   %d / %d"),G.Guard(),G.Capacity()),543,850,24,Color);
        Text(FString::Printf(TEXT("Tideglass   %d"),G.Progress.Shards()),1135,850,24,Gold);
        DrawRect(Ink,L+410*S,Top+865*S,266*S,16*S);
        DrawRect({.14,.03,.037},L+413*S,Top+868*S,260*S,10*S);
        DrawRect({.96,.035,.06},L+413*S,Top+868*S,260*S*G.Guard()/G.Capacity(),10*S);
        Text(Goal,836-216*Upper,49,29,White);
        Text(Hint,836-216*Upper,86,24,Action!=Room::None ? Gold : Ice);
