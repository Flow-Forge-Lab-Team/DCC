#pragma once
#include <algorithm>
#include <cmath>

// Coordinates in the 1672 x 941 painting. Depth is foreshortened on the ground.
struct SnowRescue
{
    enum class Beat { Search, Calling, Waiting, Reaching, Jump, Safe };
    Beat Stage = Beat::Search;
    double X = 284, Y = 708, Time = 0, Distance = 0;
    // Blocking, shadows and the perched cat still use the eight anchors.
    // The chapter atlas adds the two intermediate turns in each sector.
    int Facing = 7, Turn = -1;
    static int PoseRow(double DX,double DY)
    {
        int I=(int(std::round(std::atan2(DY,DX)*12/3.141592653589793))+24)%24;
        return I%3 ? 8+2*(I/3)+(I%3-1) : I/3;
    }
    void Face(double DX,double DY)
    {
        Facing=Octant8(DX,DY);
        Turn=PoseRow(DX,DY);
    }
    int Row() const { return Turn<0 ? Facing : Turn; }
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
        int StepRow = std::clamp(int((Arrival-Time)/.09), 0, 2);
        return {X, Y, StepRow*16};
    }

    static constexpr int Octant8(double DX, double DY)
    {
        const double AX = DX < 0 ? -DX : DX;
        const double AY = DY < 0 ? -DY : DY;
        if (!(AX > 0.0 || AY > 0.0)) return 0;
        // tan(pi/8) = sqrt(2)-1, tan(3*pi/8) = sqrt(2)+1
        if (AY < AX * 0.41421356237309505) return DX >= 0.0 ? 0 : 4;
        if (AY > AX * 2.41421356237309505) return DY >= 0.0 ? 2 : 6;
        if (DX >= 0.0) return DY >= 0.0 ? 1 : 7;
        return DY >= 0.0 ? 3 : 5;
    }

    static bool Clear(double A, double B)
    {
        if ((A < 410 && B < 622) || (A < 795 && B < 450)) return false;
        if (B > 755 && (A < 240 || A > 1390)) return false;
        return (A < 1016 || B > 586) && (A < 1350 || B > 610);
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
    double GapSq() const
    {
        const double DX = X - (Branch() - 66);
        const double DY = (Y - 554) / Depth;
        return DX * DX + DY * DY;
    }
    double Gap() const { return std::sqrt(GapSq()); }
    bool Near() const { return GapSq() <= 230.0 * 230.0; }
    bool CanCatch() const { return GapSq() <= 83.0 * 83.0; }
    int Caption() const
    {
        if (Opening) return -1;
        if (Stage==Beat::Safe) return Time<3.2 ? 4 : -1;
        if (Free() && !Near()) return -1;
        if (Stage==Beat::Reaching || Stage==Beat::Jump) return 3;
        return Stage==Beat::Calling ? 1 : Called ? 2 : 0;
    }
    bool Called = false;

    void Advance(double Dt, double Right, double Down, bool Coax, bool Reach, bool Sprint=false)
    {
        if (!(Dt > 0.0) || !std::isfinite(Dt)) return;
        if (!std::isfinite(Right)) Right = 0.0;
        if (!std::isfinite(Down)) Down = 0.0;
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
            const double MagSq = Right * Right + Down * Down;
            const double Speed = (Sprint ? 465. : 310.) * Dt / (MagSq > 1.0 ? std::sqrt(MagSq) : 1.0);
            const double TX = std::clamp(X+Right*Speed, 170., 1500.);
            const double TY = std::clamp(Y+Down*Speed*Depth, 420., 818.);
            // Slide around the lamp, raised planter and bench, even on diagonals.
            const double OldX = X, OldY = Y;
            if (Clear(TX,Y)) X = TX;
            if (Clear(X,TY)) Y = TY;
            const double DX = X-OldX, DY = (Y-OldY)/Depth;
            Moving = DX != 0 || DY != 0;
            if (Moving)
            {
                Distance += std::sqrt(DX*DX + DY*DY);
                Face(DX,DY);
            }
            if (Stage == Beat::Safe) return;
            if (!Moving && Near()) { Facing=7; Turn=-1; }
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
            Facing=7; Turn=-1;
            Moving = false;
        }
        else if (Stage == Beat::Calling && Time >= 1.6)
        {
            Stage = Beat::Waiting;
            Time = 0;
        }
        else if (Stage == Beat::Reaching)
        {
            const double E = Ease(Time/.45);
            X = StartX + (Branch()-66-StartX)*E;
            Y = StartY + (554-StartY)*E;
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
