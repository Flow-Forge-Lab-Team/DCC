// The drum and the masonry stay put. Feed the chain through the drum and
// crop the grille at the lintel. Atlas coordinates are half the baked size.
auto Part=[&](float U,float V,float X,float Y,float Width,float Height,bool Mirror=false) {
    DrawTexture(DrillArt[24],X0+X*K,Y0+Y*K,Width*K,Height*K,
        (U+(Mirror ? Width : 0))/1024,V/512,(Mirror ? -Width : Width)/1024,Height/512);
};
// The first two pawls only let out a short length of chain. The third
// releases the rest. Keep visible teeth across the path until then.
const float Age=G.Stroke-G.Hoist, Lift=G.GateLift();
const float Drop=22*Lift+36*std::max(0.f,Lift-2);
// Lift the load just clear of the catch before letting it fall.
const float Pull=std::clamp((Age-.09f)/float(G.Tension-.09),0.f,1.f);
const float Taut=4*Pull*(1-Pull), Feed=Drop-3*Taut;
for (bool Right:{false,true})
{
    float X=Right ? 1444 : 44;
    Part(Right ? 878 : 730,180,Right ? 1466 : 90,126,140,246);
    Part(436,4,X,296,208,240,Right);
    for (int I=0; I<3; ++I)
    {
        // The centre eye is higher and carries the heavier line.
        const float Centres[][3]={{107,151,202},{1592,1545,1497}};
        float C=Centres[Right][I], Y=I==0 ? 145 : I==1 ? 153 : 141, Width=I==1 ? 32 : 24;
        float Length=(I==1 ? 341 : 362)+Feed-Y;
        Part(I==1 ? 653 : 695,284-Feed,C-Width/2,Y,Width,Length,Right);
        Part(I==1 ? 261 : 218,483,C-18,Y-11,36,21,Right);
        if (Taut) Soft(C,Y+Length*Pull,Width*1.35f,71,{1,.56,.09,.58f*Taut});
    }
    Soft(X+104,467+Feed,310,288,{.017,.007,.006,.74});
    Part(Right ? 220 : 4,4,X,312+Feed,208,272);
}
if (!G.DoorOpen())
{
    float Rise=Drop*1.56f;
    Soft(840,153,214,284,{.006,.009,.015,.92f*(1-Drop/102)});
    Part(652,4+Rise,760,45,160,168-Rise);
    float Width=72*std::min(1.f,3-Lift);
    Part(500-Width,415,768,149,Width,50);
    Part(500,415,912-Width,149,Width,50);
    Part(820,4,760,45,160,169);
}

// One carriage between two end stops. Cold sockets stay in the stone
// before and after a release so the player can see where the strike landed.
Part(4,284,560,605,552,90);
for (int I=0; I<3; ++I)
{
    auto P=G.SealAt(I);
    float X=P.X, Y=P.Y;
    bool Active=I==G.Seal && G.Mobs[0].Life;
    bool Hit=I==G.Seal && G.SealStrike;
    Soft(X,Y+6,243,139,Ink);
    Part(4,380,X-96,Y-61,192,128);
    float Press=Hit ? std::min(1.f,Age*9) : Active ? 0.f : 1.f;
    bool Spent=I<G.Seal || (I==G.Seal && (G.Interval || G.Cleared));
    float Heat=1-(Spent ? .91f : .78f)*Press;
    DrawTexture(DrillArt[16],X0+(X-84)*K,Y0+(Y-56+5*Press)*K,168*K,116*K,
        0,.5f,.5f,.5f,{Heat,Heat,Heat,1});
    Part(212,404,X-96,Y-20,192,79);
    if (Active || Spent)
        for (int D:{-86,86}) Soft(X+D,Y+2,16,10,Active ? Gold : Ice);
    if (!Active) continue;
    Ring(X,Y,G.SealRadius,3,Gold);
    Soft(X,Y,178,110,{1,.54,.05,.32f});
    float H=Y-57+5*sin(G.Time*4);
    View.Seals[0]={X,H-5};
    for (int D:{-1,1})
    {
        Line(X+D*13,H-11,X,H,9,Ink);
        Line(X+D*13,H-11,X,H,4,Gold);
    }
}
if (G.SealStrike && Age<.52f)
{
    // Sparks start on the struck lip. Only the press sinks beneath the paws.
    auto P=G.Mobs[0].At;
    auto Seat=G.Mark();
    float Fade=1-Age/.52f;
    Soft(P.X,P.Y,208,146,{1,.54,.06,Fade*Fade});
    Ring(Seat.X,Seat.Y+6,G.SealRadius+17*(1-Fade),5*Fade,{1,.62,.09,Fade});
    for (int J=0; J<22; ++J)
    {
        float A=2.4f*J, Height=Age*(188+39*(J%5)-720*Age);
        if (Height<0) continue;
        float R=Age*(127+37*(J%6));
        float X=P.X+R*cos(A), Y=P.Y+R*G.Depth*sin(A)-Height;
        Soft(X,Y,17,20,{1,.24,.01,Fade});
        Soft(X,Y,6,10,{1,.94,.5,Fade});
    }
}
if (G.Mobs[0].Life && G.Rush==G.Idle)
{
    // A moving trail leads to the actual bait. The solid orange lane
    // replaces it on the frame the beast commits to a direction.
    auto P=G.ChargeTarget(Pair);
    float Gap=G.Gap(G.Origin,P), Pulse=G.Mobs[0].Pulse;
    auto Aim=PumpRoom::Unit(G.To(G.Origin,P));
    const FLinearColor Hot(1,.17,.055);
    for (float D=54+fmod(G.Time*93,26.); D<Gap-49; D+=26)
    {
        auto Q=G.Along(G.Origin,Aim,D);
        Soft(Q.X,Q.Y,24,14,{1,.12,.035,.74});
        Soft(Q.X,Q.Y,10,7,{1,.62,.19,.91});
    }
    float R=40+14*std::clamp(Pulse-1,0.f,1.f)+3*sin(G.Time*7);
    for (int D:{-1,1}) for (int T:{-1,1})
    {
        float X=P.X+D*R;
        Line(X+D*12,P.Y+11*T,X,P.Y,9,Ink);
        Line(X+D*12,P.Y+11*T,X,P.Y,5,Hot);
    }
}
