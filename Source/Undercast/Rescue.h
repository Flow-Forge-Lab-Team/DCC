#pragma once

class Rescue
{
public:
    static constexpr double Reach = 205.0; // Unreal centimeters from the tree
    bool Try(double Distance)
    {
        if (bSafe || !(Distance >= 0.0 && Distance <= Reach)) return false;
        bSafe = true;
        return true;
    }
    bool Complete() const { return bSafe; }
    void Reset() { bSafe = false; }
private:
    bool bSafe = false;
};
