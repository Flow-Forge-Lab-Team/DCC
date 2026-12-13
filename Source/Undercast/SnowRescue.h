#pragma once
#include <algorithm>
#include <cmath>

// Coordinates in the 1672 x 941 painting. Depth is foreshortened on the ground.
struct SnowRescue
{
    enum class Beat { Search, Calling, Waiting, Reaching, Jump, Safe };
    Beat Stage = Beat::Search;
    double X = 284, Y = 708, Time = 0, Distance = 0;
    int Facing = 7;
    bool Moving = false;
    static constexpr double Stairs = 1.75, StepSeconds = 7./24;
    static constexpr double Arrival = Stairs + 16*StepSeconds + .27;
    bool Opening = true;
    double Depth = .58;

    // The bake holds the support foot still relative to this moving origin.
    // Quantize both position and pose together, even between render frames.
    int EntryFrame() const
    {
        return Opening ? std::clamp(int((Time-Stairs)*8/StepSeconds), 0, 128) : 128;
    }
    struct EntryPose { double X, Y; int Index; };
    EntryPose Descent() const
    {
        int Frame = EntryFrame();
        if (Frame < 96)
            return {-36 + 24*(Frame/8.), 150 + 37.5*(Frame/8.), 128 + Frame%16};
        if (Frame < 128)
        {
            double Progress = std::min(1., (Frame-96)/24.);
            return {252+32*Progress, 600+108*Progress, 144+Frame-96};
        }
        int Turn = std::clamp(int((Arrival-Time)/.09), 0, 2);
        return {X, Y, Turn*16};
    }

    static double Ease(double T)
    {
        T = std::clamp(T, 0., 1.);
        return T*T*(3-2*T);
    }
    bool Free() const { return Stage == Beat::Search || Stage == Beat::Waiting || Stage == Beat::Safe; }
    double Branch() const
    {
        if (Stage == Beat::Calling) return 984 - 98*Ease((Time-.55)/.92);
        return Called ? 886 : 984;
    }
    double Gap() const { return std::hypot(X-(Branch()-66), (Y-554)/Depth); }
    bool Near() const { return Gap() <= 230; }
    bool CanCatch() const { return Gap() <= 83; }
    bool Called = false;

    void Advance(double Dt, double Right, double Down, bool Coax, bool Reach)
    {
        Time += Dt;
        Moving = false;
        if (Opening)
        {
            if (Time < Arrival && !Right && !Down) return;
            Opening = false;
            Time = 0;
        }
        if (Free())
        {
            const double Speed = 265*Dt/std::max(1., std::hypot(Right, Down));
            const double TX = std::clamp(X+Right*Speed, 170., 1500.);
            const double TY = std::clamp(Y+Down*Speed*Depth, 420., 818.);
            // Slide around the lamp, raised planter and bench, even on diagonals.
            auto Clear = [](double A, double B) {
                if ((A < 410 && B < 622) || (A < 795 && B < 450)) return false;
                if (B > 755 && (A < 240 || A > 1390)) return false;
                return (A < 1016 || B > 586) && (A < 1350 || B > 610);
            };
            const double OldX = X, OldY = Y;
            if (Clear(TX,Y)) X = TX;
            if (Clear(X,TY)) Y = TY;
            double DX = X-OldX, DY = (Y-OldY)/Depth;
            Moving = DX != 0 || DY != 0;
            Distance += std::hypot(DX,DY);
            if (Moving) Facing = (8+int(std::round(std::atan2(DY,DX)*4/3.14159265)))%8;
            if (Stage == Beat::Safe) return;
            if (!Moving && Near()) Facing = 7;
            if (Coax && Stage == Beat::Search && Near())
            {
                Stage = Beat::Calling;
                Called = true;
            }
            else if ((Reach || (Coax && Called)) && CanCatch())
            {
                Stage = Beat::Reaching;
                StartX = X;
                StartY = Y;
            }
            else return;
            Time = 0;
            Facing = 7;
            Moving = false;
        }
        else if (Stage == Beat::Calling && Time >= 1.6)
        {
            Stage = Beat::Waiting;
            Time = 0;
        }
        else if (Stage == Beat::Reaching)
        {
            X = StartX + (Branch()-66-StartX)*Ease(Time/.45);
            Y = StartY + (554-StartY)*Ease(Time/.45);
            if (Time >= .86) { Stage = Beat::Jump; Time = 0; }
        }
        else if (Stage == Beat::Jump && Time >= .63)
        {
            Stage = Beat::Safe;
            Time = 0;
        }
    }
private:
    double StartX = 0, StartY = 0;
};
