#pragma once

// Both coats fit Jack's one outerwear slot. Taking the oilskin leaves his
// current outfit alone. Only the selected coat contributes to Constitution.
class Equipment
{
public:
    enum class Contestant { Jack, Duchess };
    enum class Coat { Jacket, Oilskin };
    enum class Offer { Pending, Declined, Accepted };
    static constexpr auto Owner = Contestant::Jack;
    static constexpr const char* JacketId = "opening.jacket";
    static constexpr int BaseConstitution = 12, JacketBonus = 2, OilskinBonus = 4;

    Offer Decision() const { return Reward; }
    void Decide(bool Take)
    {
        if (Reward==Offer::Pending) Reward=Take ? Offer::Accepted : Offer::Declined;
    }
    bool Equipped(Coat Item=Coat::Jacket) const { return Wearing && Selected==Item; }
    void SetEquipped(Contestant Who, bool Wear, Coat Item=Coat::Jacket)
    {
        if (Who!=Owner || (Item==Coat::Oilskin && Reward!=Offer::Accepted)) return;
        if (Wear) Selected=Item;
        if (Selected==Item) Wearing=Wear;
    }
    int Constitution(bool Preview=false, Coat Item=Coat::Jacket) const
    {
        if (Preview ? Equipped(Item) : !Wearing) return BaseConstitution;
        return BaseConstitution + ((Preview ? Item : Selected)==Coat::Jacket ? JacketBonus : OilskinBonus);
    }
private:
    Offer Reward=Offer::Pending;
    Coat Selected=Coat::Jacket;
    bool Wearing=false;
};
