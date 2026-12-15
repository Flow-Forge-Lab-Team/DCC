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
        if (G.Notice && G.Last==Room::Finish) Hint=G.Preview ? TEXT("Preview complete") : TEXT("Jack   +40 XP        Duchess   +40 XP");
        else if (G.Notice && (G.Last==Room::Wind || G.Last==Room::Pull)) Hint=TEXT("Line primed   /   The mechanism is latched");
        else if (G.Rush==G.Down) Hint=TEXT("Crossfire!");
        auto Action=G.Available(G.Jack.At,false);
        auto Partner=Pair ? G.Available(G.Cat.At,true) : Room::None;
        bool Assist=Partner!=Room::None && (Action==Room::None || Action==Room::Fit);
        if (Assist) Action=Partner;
        if (Action!=Room::None)
        {
            const TCHAR* Actions[]={TEXT(""),TEXT("Pull chain"),TEXT("Turn wheel"),TEXT("Take echo crystal"),
                Coat ? TEXT("Fit to oilskin   /   Dodge leaves a double") :
                    Bag.Equipped() ? TEXT("Fit to jacket   /   Dodge leaves a double") :
                                     TEXT("Put on jacket and fit   /   Dodge leaves a double"),
                TEXT("Workshop   /   Recover crystal")};
            Hint=FString::Printf(TEXT("%s%s   %s"),Assist ? TEXT("Duchess   ") : TEXT(""),
                Assist ? CatPad.A : Pad ? JackPad.A : TEXT("E"),Actions[Action]);
        }
        if (!G.Preview && W.Slot.Message==ChapterSlot::Notice::Failed) Hint=TEXT("Save failed   /   F5 to retry");
        Text(Goal,836-216*Upper,49,29,White);
        Text(Hint,836-216*Upper,86,24,Action!=Room::None ? Gold : Ice);
