#pragma once

// The scanner stows the jacket Jack brought from home. One item, one fixed
// owner. Derive the attribute from the slot so a repeated equip cannot stack.
class Equipment
{
public:
    enum class Contestant { Jack, Duchess };
    static constexpr auto Owner = Contestant::Jack;
    static constexpr const char* JacketId = "opening.jacket";
    static constexpr int BaseConstitution = 12, JacketBonus = 2;

    bool Equipped() const { return Wearing; }
    void SetEquipped(Contestant Who, bool Wear)
    {
        if (Who==Owner) Wearing=Wear;
    }
    int Constitution(bool Preview=false) const
    {
        return BaseConstitution + ((Wearing!=Preview) ? JacketBonus : 0);
    }
private:
    bool Wearing=false;
};
