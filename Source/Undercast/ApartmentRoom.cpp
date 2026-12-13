#include "ApartmentSet.h"

namespace Apartment
{
namespace
{
using Mat = UMaterialInterface*;

// Model in sill space. Each mesh/finish pair shares one instance buffer.
struct FRoom
{
    FSet& Set;
    FRandomStream Rand{217};
    UStaticMesh* Cylinder = LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
    TMap<TPair<UStaticMesh*,Mat>, UInstancedStaticMeshComponent*> Groups;
    Mat Oak, Dark, Paint, Floor, Wall, Moss, Plaid, Screen, Brass, Steel, Black, Ivory, Red, Blue, Green, Paper;

    bool Palette()
    {
        auto Map = [&](const TCHAR* Name, uint32 RGB, float Gain = 1.f) -> Mat {
            auto* Base = LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Apartment/M_%s.M_%s"),Name,Name));
            if (!Base) return nullptr;
            auto* M = UMaterialInstanceDynamic::Create(Base,&Set.Owner);
            M->SetVectorParameterValue(TEXT("Tint"),Color(RGB)*Gain);
            return M;
        };
        Oak = Map(TEXT("Walnut"),0xffeee0,1.1);
        Dark = Map(TEXT("Walnut"),0xb5aeab);
        Wall = Map(TEXT("Lime"),0xfff1da,1.18);
        Floor = Map(TEXT("Boards"),0xfffafa,1.3);
        Moss = Map(TEXT("Tweed"),0x969268,1.02);
        Plaid = Map(TEXT("Linen"),0x918684);
        Screen = LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Apartment/M_Forecast.M_Forecast"));
        Paint=Set.Finish(0xaa9d83,.56);
        Black=Set.Finish(0x232128,.38);
        Ivory=Set.Finish(0xdad1ba,.25);
        Red=Set.Finish(0x864237,.63);
        Blue=Set.Finish(0x3d5261,.68);
        Green=Set.Finish(0x50613a,.57);
        Paper=Set.Finish(0xd6c9ad,.72);
        auto Metal = [&](uint32 RGB) {
            auto* M=CastChecked<UMaterialInstanceDynamic>(Set.Finish(RGB,.27));
            M->SetScalarParameterValue(TEXT("Metal"),.78);
            return M;
        };
        Brass=Metal(0xd2995e);
        Steel=Metal(0xa3a4a4);
        return Cylinder && Oak && Dark && Wall && Floor && Moss && Plaid && Screen;
    }

    void Part(UStaticMesh* Mesh, Mat M, FVector P, FVector Size, FRotator R)
    {
        auto& Group = Groups.FindOrAdd({Mesh,M});
        if (!Group) Group = Set.Batch(Mesh,M,true);
        Place(Group,P,Size,R);
    }
    void Box(Mat M, FVector P, FVector Size, double Yaw=0, double Pitch=0, double Roll=0)
    {
        Part(Set.Cube,M,P,Size,{Pitch,Yaw,Roll});
    }
    void Ball(Mat M, FVector P, FVector Size, double Yaw=0, double Pitch=0)
    {
        Part(Set.Sphere,M,P,Size,{Pitch,Yaw,0});
    }
    void Rod(Mat M, FVector A, FVector B, double Diameter)
    {
        Part(Cylinder,M,(A+B)*.5,{Diameter,Diameter,(B-A).Size()},FRotationMatrix::MakeFromZ(B-A).Rotator());
    }
    void Disc(Mat M, FVector P, double D, double H)
    {
        Part(Cylinder,M,P,{D,D,H},FRotator::ZeroRotator);
    }
    void Jar(FVector P, Mat M, double D, double H)
    {
        Disc(M,P+FVector(0,0,H*.47),D,H*.94);
        Disc(Black,P+FVector(0,0,H*.95),D*.86,H*.1);
        Disc(Paper,P+FVector(0,0,H*.46),D+.07,H*.48);
    }
    void Lamp(FVector P, double Drop)
    {
        Rod(Black,P,P+FVector(0,0,Drop),.84);
        Disc(Brass,P,6,7);
        Ball(Set.Finish(0xffc172,.3,5),P-FVector(0,0,11),{13,13,13});
        Set.Surface(Brass,48,4,[&](int I,int J) {
            const double R[] = {18,18.6,18.4,9,3};
            const double Z[] = {-13,-12,-11,-5,-3};
            double A = I*PI/24;
            return P+FVector(R[J]*cos(A),R[J]*sin(A),Z[J]);
        });
    }

    // Rounded upholstery with compression in the middle and short gathers at the seams.
    void Cushion(Mat M, FVector P, FVector H, FRotator R, double Sag=0, bool Loaded=false)
    {
        auto Power = [](double V) { return copysign(pow(fabs(V),.32),V); };
        auto Point = [&](double A, double B) {
            double X=Power(cos(A))*Power(cos(B)), Y=Power(sin(A))*Power(cos(B)), Z=Power(sin(B));
            double Gather = sin(27*Y+4*X+P.Y)*pow(X,8)+sin(29*X+4*Y)*pow(Y,8);
            FVector V(H.X*X+.46*sin(18*Y+7*Z)*pow(Z,6),H.Y*Y,
                H.Z*Z-Sag*(1-X*X)*(1-Y*Y)+.48*Gather);
            FVector Q = P+R.RotateVector(V);
            if (Loaded && Z>.6)
            {
                auto Dent = [&](double A0,double B0,double Width) {
                    return exp(-(FMath::Square(Q.X-A0)+FMath::Square(Q.Y-B0))/(Width*Width));
                };
                const double Load = Dent(-51.7,-40,3.9) + Dent(-45.5,-35,3.9);
                Q.Z -= (1.6*Load+1.25*Dent(-38,-52,10))*FMath::SmoothStep(.6,1.,Z);
            }
            return Q;
        };
        if (Loaded)
        {
            // Redistribute samples across the flat crown before indenting the cloth.
            Set.Surface(M,192,112,[&](int I,int J) {
                const double B = J/56.-1;
                return Point(I*PI/96.,copysign(HALF_PI*(1-pow(1-fabs(B),3)),B));
            });
            for (int I=0; I<35; ++I)
            {
                FVector Q=Point(3.6+.53*sin(I*6.1),1.46+.08*cos(I*3.2));
                Rod(I%4 ? Moss : Paper,Q,Q+FVector(.5,1.5*sin(I*4.1),.13),.035);
            }
        }
        else Set.Surface(M,96,56,[&](int I,int J) {
            if (J==0 || J==56) return P+R.RotateVector({0,0,(J ? H.Z : -H.Z)-Sag});
            return Point(I*PI/48.,(J/56.-.5)*3.14159);
        });
        // Welt cord follows the outer contour.
        Set.Surface(M,8,144,[&](int I,int J) {
            const double A = J*PI/72, B = I*PI/4;
            FVector Edge=Point(A,.53);
            return Edge+.34*(cos(B)*(Edge-P).GetSafeNormal()+sin(B)*R.RotateVector(FVector::UpVector));
        });
    }

    void Sofa()
    {
        for (int S : {-1,1})
        {
            for (int X : {-111,-36}) Box(Dark,{X,-74+S*101,-92},{8,8,12});
            Cushion(Moss,{-78,-74+S*107,-56},{47,10,30},{0,0,0});
            Cushion(Moss,{-89,-74+S*48.5,-61},{35,48.5,10},{0,0,0},2.6);
            Cushion(Moss,{-46,-74+S*48.5,-32},{14,49,29},{-8,0,S*2.1},1.4,S>0);
        }
        Cushion(Moss,{-77,-74,-78},{46,105,10},{0,0,0});
        Cushion(Moss,{-29,-74,-44},{9,116,39},{-5,0,0});
        Cushion(Plaid,{-73,2,-34},{9,25,22},{-21,-19,12});
        Cushion(Blue,{-81,16,-40},{9,19,15},{-33,-31,-9});

        // A folded throw spills over the front rail. Return along the underside.
        auto Throw = [](double U,double S,double Side) {
            const double Heap = exp(-FMath::Square((U-.64)/.19)-FMath::Square((S-35)/24));
            const double Fold = (2.7+1.8*sin(.13*S+U*5))*sin(23*U+.066*S+Heap*3)
                +1.8*sin(51*U-.103*S+2*Heap)+.83*sin(97*U+.23*S)+11*Heap;
            const double Y = -166+117*U+.19*S+2.7*sin(.13*S+9*U);
            const double A = FMath::Clamp((S-56)/9,0.,HALF_PI*1.);
            const double R = 9+Fold+Side*.54+7*FMath::Square(sin(7*U+.045*S)) + 4*sin(3*U+.06*S);
            return FVector(-120-FMath::Min(S-56,0.)-R*sin(A),Y,-56+R*cos(A)-FMath::Max(0.,S-70.14));
        };
        Set.Surface(Plaid,258,100,[&](int I,int J) {
            double U = (I<=128 ? I : 257-I)/128.;
            return Throw(U,J*(1.+.022*sin(17*U)),I<=128 ? 1 : -1);
        });
        for (int I=0; I<140; ++I)
        {
            double U = I/140.;
            FVector P = Throw(U,100+2.2*sin(17*U),0);
            Rod(I%4 ? Paint : Red,P,P+FVector(-.6,sin(I),Rand.FRandRange(-6,-3)),.18);
        }
        // Exposed threads along the favourite scratching corner.
        for (int I=0; I<46; ++I)
        {
            const double Y = -181+6*sin(I*7.3);
            const double Z = -39+7*cos(I*.55);
            const double X = -78-47*pow(1-pow((Y+181)/10,6)-pow((Z+56)/30,6),1./6);
            FVector P(X,Y,Z);
            Rod(I%4 ? Paint : Moss,P,P+FVector(-1.2,sin(I),-2-3*fabs(sin(I*8.))),.10);
        }
    }

    void Entry()
    {
        // Scuffed clogs by the mat. Concave heel beds, toe vents and pivot rivets.
        for (int S : {-1,1})
        {
            FVector Heel(-303+S*7,-578+S*3,-96);
            Ball(Black,Heel,{13,29,4},S*7);
            Ball(Blue,Heel+FVector(0,5,2),{14,21,9},S*7);
            Ball(Black,Heel+FVector(0,-4,5),{10,11,2});
            for (int J=-1; J<=1; ++J)
                Ball(Black,Heel+FVector(J*2.6,7,6.3-.3*abs(J)),{1.3,1.8,.4});
            Rod(Steel,Heel+FVector(-7,1,3),Heel+FVector(7,1,3),1.5);
        }
        // Latch, trim and a chain beside the door.
        Box(Dark,{-365,-661,111},{111,8,7});
        Rod(Brass,{-365,-663,50},{-365,-659,50},2.4);
        Box(Brass,{-405,-659,9},{8,3,26});
        for (int I=0; I<14; ++I)
            Ball(Brass,{-418+I*1.1,-656,31-5*sin(I*.24)},{1.8,1,1.7});
        Box(Oak,{-422,-468,-68},{40,97,5});
        for (int S : {-1,1})
        {
            Box(Dark,{-422,-468+44*S,-84},{39,4,28});
            Box(Blue,{-420,-468+22*S,-61},{21,33,8},S*4);
        }
        // Ribbed iron radiator and valves on the return wall.
        for (int I=0; I<15; ++I)
        {
            double Y=-176+I*9;
            Box(Paint,{-432,Y,-56},{13,5,65});
            for (int Z : {-88,-24}) Ball(Paint,{-432,Y,Z},{13,5,8});
        }
        for (int Z : {-83,-29}) Rod(Paint,{-432,-184,Z},{-432,-40,Z},6);
        Rod(Brass,{-432,-184,-98},{-432,-184,-23},3);
        Disc(Red,{-432,-184,-23},9,3);
    }

    void Table()
    {
        Box(Oak,{-179,-69,-57},{61,125,5});
        Box(Dark,{-179,-69,-60},{56,120,2});
        Box(Dark,{-179,-69,-85},{51,113,2});
        for (int S : {-1,1})
            for (int T : {-1,1})
                Box(Dark,{-179+S*25,-69+T*55,-79},{5,5,38});
        for (int I=0; I<4; ++I)
        {
            double Yaw = 13-I*11;
            FVector P(-184+sin(I)*5,-106+I*1.7,-54.38+.23*I);
            Box(I%2 ? Ivory : Paper,P,{13,23,.2},Yaw);
            for (int S : {-1,1})
                Box(Paint,P+FRotator(0,Yaw,0).RotateVector({3,S*5.6,.105}),{.06,12.6,.02},Yaw+S*28);
        }
        // Socket tray, extension and combination wrench.
        Box(Steel,{-187,-29,-54},{22,33,1});
        for (int S : {-1,1})
        {
            Box(Steel,{-187+S*10.7,-29,-52},{.6,33,4});
            Box(Steel,{-187,-29+S*16.2,-52},{22,.6,4});
        }
        for (int I=0; I<10; ++I)
        {
            FVector P = I<8 ? FVector(-193+(I%2)*7,-40+(I/2)*7,-53.5) : FVector(-196,-78+I*4-32,-54.5);
            double D = 2.2+(I%4)*.52;
            if (I==5)
            {
                FVector Q=P+FVector(-1,-1.5,D*.5);
                Rod(Steel,Q,Q+FVector(2,3.4,0),D);
                Rod(Black,Q,Q-FVector(.06,.1,0),D*.72);
                continue;
            }
            P += FVector(.38*sin(I*2),.48*cos(I*7),0);
            Disc(Steel,P+FVector(0,0,2),D,4);
            Disc(Black,P+FVector(0,0,4),D*.73,.05);
            Disc(Steel,P+FVector(0,0,.8),D+.17,.4);
        }
        Rod(Steel,{-200,-70,-53.2},{-180,-53,-53.2},2.4);
        Rod(Black,{-200,-70,-53.2},{-197,-67.45,-53.2},2.6);
        Box(Steel,{-171,-68,-53.95},{2,24,1},24);
        Disc(Steel,{-166,-79,-53.9},5,1.2);
        Disc(Black,{-166,-79,-53.26},3,.12);
        for (int S : {-1,1}) Box(Steel,{-176+S*1.8,-57+S*.8,-53.9},{1.4,5,1.2},24);
        // Oiled rag with an uneven rolled edge under the screwdriver.
        Cushion(Red,{-163,-42,-53.3},{10,16,1.35},{0,-7,0});
        for (int I=0; I<14; ++I)
        {
            FVector P(-165+sin(I*4.)*3,-96+I*1.4,-54.47);
            Rod(Paint,P,P+FVector(sin(I*.35)*2,I%4+1,.01),.046);
        }
        Rod(Black,{-159,-45,-51},{-164,-24,-51},.8);
        Rod(Brass,{-159,-45,-51},{-156,-57,-51},2.5);
    }

    void Television()
    {
        auto Local = [](double X, double Y, double Z) {
            return FVector(-263,-113,-6)+FRotator(0,45,0).RotateVector({X,Y,Z});
        };
        Box(Black,Local(-4,0,0),{7,96,56},45);
        Box(Screen,Local(0,0,0),{.2,92,52},45);
        Box(Steel,Local(-.41,0,-27.5),{.25,94,.32},45);
        Box(Set.Finish(0xff4608,.4,1),Local(-.32,41,-27),{.25,.5,.25},45);
        Box(Black,Local(-4,0,-31),{5,9,9},45);
        Box(Black,Local(-4,0,-35),{24,44,2},45);
        Box(Oak,Local(-4,0,-38),{44,121,4},45);
        Box(Oak,Local(-4,0,-80),{44,119,5},45);
        for (int S : {-1,1})
        {
            Box(Dark,Local(-4,S*57,-65),{41,4,54},45);
            Box(Black,Local(-4,S*40,-59),{33,21,36},45);
            for (int Z : {-51,-66}) Rod(Blue,Local(12,S*40,Z),Local(13,S*40,Z),12);
        }
        Box(Black,Local(-4,0,-73),{34,45,9},45);
        auto* Pilot = Set.Finish(0x8ccac4,.4,.62);
        for (int I=0; I<3; ++I) Ball(Pilot,Local(13.1,-16+I*1.5,-73),{.4,.4,.4});
        Box(Steel,Local(13,6,-72),{.4,23,.5},45);
        for (int S : {-1,1})
        {
            FVector P=Local(-11,6*S,-12);
            for (int I=1; I<=18; ++I)
            {
                FVector Q=Local(-11-17*sin(I*.1),6*S+S*sin(.45*I)*3,-12-4.65*I);
                Rod(Black,P,Q,.72);
                P=Q;
            }
            Rod(Black,P,{-443,-86+S*4,-96},.72);
        }
        Box(Black,Local(12,33,-35),{6,19,2},31);
        for (int I=0; I<7; ++I)
            Box(I ? Paint : Red,Local(12,33,-33.9)+FRotator(0,31,0).RotateVector({0,I*2-6,0}),{3.6,1,.35},31);
    }

    void Books()
    {
        Box(Dark,{3,-246,4},{3,98,204});
        for (int S : {-1,1}) Box(Dark,{-15,-246+S*48,4},{37,4,204});
        for (int I=0; I<=6; ++I) Box(Oak,{-15,-246,-94+I*33},{37,96,3});
        Mat Covers[] = {Red,Black,Blue,Green,Dark,Paint};
        for (int Row=0; Row<6; ++Row)
        {
            double Z=-92.5+Row*33;
            if (Row==2 || Row==4)
            {
                for (int I=0; I<4; ++I)
                    Box(Covers[I],{-17,-269,Z+2+I*4},{29,37,4},I*5-8);
                Box(Green,{-14,-225,Z+10},{30,36,20});
                Box(Black,{-30,-225,Z+12},{2,13,6});
                Box(Paint,{-31.1,-225,Z+12},{.3,11,4});
                continue;
            }
            for (double Y=-291; Y<-206;)
            {
                double W=Rand.FRandRange(2,6), H=Rand.FRandRange(19,29), X=Rand.FRandRange(-20,-15);
                Box(Covers[Rand.RandRange(0,5)],{X,Y+W/2,Z+H/2},{24,W,H});
                for (double V : {.18,.74,.82}) Box(Brass,{X-12,Y+W/2,Z+H*V},{.12,W*.81,.24});
                Y+=W+.26;
            }
        }
        Disc(Red,{-18,-218,114},23,17);
        Disc(Dark,{-18,-218,122},25,3);
        for (int J=0; J<6; ++J)
        {
            FVector Last(-18,-218,123);
            for (int I=1; I<13+J; ++I)
            {
                double T=I*.28+J;
                FVector P(-18-FMath::Min(19,I*5)+3*cos(T),-218+sin(J*4.)*I*2+5*cos(T),125+8*sin(I*.32)-I*2.6);
                Rod(Green,Last,P,.4);
                const int S=I%2 ? 1 : -1;
                Ball((I+J)%3 ? Green : Moss,P+FVector(-1,3*S,-2),{11,6,.85},65*S,-42+28*sin(T));
                Last=P;
            }
        }
    }

    // Cased passages in the two cross walls, in order from the inner wall to the street.
    void Passage(double Y, double Left, double Right, double A, double B)
    {
        for (auto Span : {FVector2D(Left,A),FVector2D(B,Right)})
        {
            Box(Wall,{(Span.X+Span.Y)*.5,Y,30},{Span.Y-Span.X,10,256});
            Box(Paint,{(Span.X+Span.Y)*.5,Y,-92},{Span.Y-Span.X,14,12});
        }
        Box(Wall,{(A+B)*.5,Y,134},{B-A,10,48});
        for (double X : {A,B})
        {
            Box(Oak,{X,Y,7},{8,15,210});
            Box(Dark,{X,Y,7},{5,16,210});
        }
        Box(Oak,{(A+B)*.5,Y,111},{B-A+12,16,9});
        Box(Brass,{(A+B)*.5,Y,-97.6},{B-A,11,.8});
    }
    void Shell()
    {
        Box(Floor,{-219,-105,-101},{458,1130,6});
        Box(Wall,{-219,-105,161},{458,1130,6});
        Box(Wall,{-450,-105,30},{10,1130,256});
        Box(Wall,{13,-420,30},{12,500,256});
        Box(Wall,{13,271,30},{12,378,256});
        Box(Wall,{13,-44,149},{12,252,18});
        for (int X : {-444,6})
        {
            Box(Paint,{X,-105,-92},{3,1130,12});
            Box(Paint,{X,-105,154},{5,1130,8});
            Box(Dark,{X,-105,-97},{4,1130,2});
        }
        for (int Y : {-675,465})
        {
            Box(Wall,{-219,Y,30},{458,10,256});
            Box(Paint,{-219,Y,-92},{458,14,12});
        }
        Passage(-388,-445,-260,-410,-316);
        Passage(-388,-260,7,-150,-26);
        Passage(165,-445,-183,-300,-207);
        Passage(165,-183,7,-156,-69);
        Box(Wall,{-183,315,30},{10,290,256});
        Box(Wall,{-260,-530,30},{10,280,256});
        // Entry door, recessed panels, deadbolt and mat.
        Box(Oak,{-365,-666,5},{100,8,206});
        for (int S : {-1,1})
        {
            Box(Dark,{-365+S*50,-661,5},{7,7,214});
            for (int Z : {-48,51}) Box(Dark,{-365+S*21,-661,Z},{34,3,83});
        }
        Ball(Brass,{-405,-654,4},{6,11,6});
        Box(Moss,{-365,-594,-97},{109,63,2});
        Box(Oak,{-270,-500,62},{5,109,15});
        for (int I=0; I<4; ++I) Rod(Brass,{-270,-540+I*26,62},{-282,-540+I*26,66},2);
        for (int S : {-1,1})
        {
            Disc(Ivory,{-33,93+S*11,-95},18,6);
            Disc(S>0 ? Blue : Dark,{-33,93+S*11,-92},15,.5);
        }
        // A framed winter treeline above the chair.
        Box(Dark,{-215,-381,55},{64,4,79});
        Box(Paper,{-215,-378.8,55},{57,1,72});
        Box(Blue,{-215,-378,55},{44,.9,49});
        for (int I=0; I<38; ++I)
        {
            double H=Rand.FRandRange(11,33);
            Box(Black,{-236+I*1.14,-377,31+H/2},{1.1,.45,H});
        }
        Box(Ivory,{-168,-381,24},{8,2,13});
        Box(Paint,{-168,-379,24},{3,2,6},0,0,16);
    }

    void Kitchen()
    {
        Lamp({-101,-510,100},58);
        Box(Paint,{-99,-639,-54},{160,60,88});
        Box(Dark,{-99,-639,-9},{162,65,5});
        for (int I=0; I<5; ++I)
        {
            int X=-229+I*46;
            if (I<3)
            {
                int Door=-152+I*53;
                Box(Oak,{Door,-607,-55},{51,4,78});
                Box(Dark,{Door,-604,-55},{43,3,66});
                Rod(Brass,{Door-7,-600,-25},{Door+7,-600,-25},1.6);
            }
            Box(Oak,{X,-651,87},{45,37,79});
            Box(Paint,{X,-632,87},{38,3,71});
            Ball(Brass,{X+12,-628,59},{3,6,3});
            for (int J=0; J<4; ++J)
                for (int K=0; K<5; ++K)
                    Box(Ivory,{X+(K-2)*9.2,-668,13*J+1},{8.97,3,12.8});
        }
        // Basin and swan neck.
        for (int S : {-1,1})
        {
            Box(Steel,{-88+S*31,-635,-6},{3,43,1});
            Box(Steel,{-88,-635+S*20,-6},{62,3,1});
            Disc(Steel,{-88+S*12,-658,-3},6,7);
            Box(Steel,{-88+S*14,-658,1},{10,2,2});
        }
        Box(Black,{-88,-635,-6.4},{60,38,.3});
        // Wire drainer and stacked plates.
        for (int I=0; I<5; ++I)
        {
            Disc(Ivory,{-35,-630,-5.9+I*1.1},24-I*.6,1);
            Rod(Steel,{-49+I*7,-652,-6.2},{-49+I*7,-610,-6.2},.5);
        }
        Rod(Steel,{-88,-659,-7},{-88,-659,13},2.7);
        for (int I=0; I<18; ++I)
        {
            auto Bend = [](double A){ return FVector(-88,-649-10*cos(A),13+10*sin(A)); };
            Rod(Steel,Bend(I*PI/18),Bend((I+1)*PI/18),2.7);
        }
        Jar({-141,-649,-6.5},Green,9,13);
        Jar({-151,-647,-6.5},Red,8,16);
        Disc(Blue,{-166,-652,1.5},12,16);
        for (int I=-2; I<=2; ++I)
        {
            FVector P(-166+I*4,-651+I,22+sin(I*3)*4);
            Rod(Oak,{-166,-652,5},P,1.1);
            Ball(Oak,P,{4,2,7},I*40);
        }
        Box(Oak,{-149,-620,-5.6},{36,19,1.8},-6);
        for (int I=0; I<3; ++I) Ball(I ? Red : Green,{-159+I*8,-623+I*3,-1},{8,7,8});
        // Enamel stove, burners, four controls and a covered pot.
        Box(Ivory,{-213,-635,-51},{66,68,93});
        Box(Black,{-213,-599,-57},{55,4,51});
        Box(Steel,{-213,-596,-34},{53,2,2});
        Box(Black,{-213,-596,-81},{53,2,3});
        Rod(Steel,{-239,-590,-27},{-187,-590,-27},3);
        for (int S : {-1,1})
        {
            Rod(Steel,{-213+S*24,-590,-27},{-213+S*24,-602,-27},2);
            Rod(Black,{-199+S*10,-621,11},{-199+S*17,-621,11},3);
        }
        for (int I=0; I<4; ++I)
        {
            Disc(Black,{-228+30*(I%2),-650+30*(I/2),-3},24,3);
            Rod(Black,{-236+15*I,-602,-14},{-236+15*I,-595,-14},6);
        }
        Disc(Red,{-199,-621,7},23,17);
        Disc(Steel,{-199,-621,16},24,2);
        Disc(Black,{-199,-621,18},6,3);
        Box(Ivory,{-222,-465,-7},{65,76,182});
        for (int I : {0,1})
        {
            Box(Paint,{-187,-465,I ? 59 : -31},{7,75,I ? 49 : 128});
            Rod(Steel,{-180,-438,I ? 41 : -11},{-180,-438,I ? 70 : 24},3);
        }
        Box(Paper,{-183,-473,7},{.5,22,30},0,0,-7);
        for (int I=0; I<7; ++I)
            Box(Blue,{-182.7,-474,13-I*2.2},{.1,10+4*sin(I*2.),.22},0,0,-7);
        Ball(Red,{-182,-470,19},{3,4,4});
        for (int J=0; J<2; ++J)
        {
            Box(Oak,{-7,-504,31+J*36},{27,118,4});
            for (int I : {0,1,3,4,5})
                Jar({-8,-550+15*I+J*8,33+J*36},I%2 ? Blue : Red,7+I%3*2,10+I%3*4+J*3);
        }
        // Breakfast nook with work jacket draped over the back of the chair.
        Disc(Oak,{-82,-271,-23},83,5);
        Disc(Dark,{-82,-271,-61},11,72);
        Disc(Dark,{-82,-271,-96},52,4);
        Disc(Ivory,{-76,-284,-20},26,1);
        Jar({-66,-258,-20.5},Green,8,19);
        Box(Oak,{-154,-306,-53},{42,42,5});
        for (int S : {-1,1})
        {
            Box(Dark,{-172,-306+18*S,-49},{4,4,98});
            Box(Dark,{-136,-306+18*S,-76},{4,4,44});
        }
        for (int I=0; I<3; ++I) Box(Oak,{-172,-306,-6-I*11},{4,34,6});
        Cushion(Moss,{-179,-306,-29},{6,19,34},{-4,0,0});
        for (int S : {-1,1})
            Cushion(Moss,{-175,-306+17*S,-24},{8,7,31},{S*13.,0,S*6.});
    }

    void Bedroom()
    {
        Box(Dark,{-331,349,-79},{160,217,38});
        Box(Oak,{-331,453,-43},{162,11,110});
        Cushion(Ivory,{-331,346,-55},{78,102,13},{0,0,0});
        Cushion(Plaid,{-331,316,-44},{81,75,9},{0,0,0},2);
        for (int S : {-1,1})
            Cushion(Paper,{-331+S*37,416,-33},{35,23,11},{0,4.*S,-13});
        Box(Oak,{-217,428,-69},{49,49,58});
        for (int I=0; I<3; ++I)
        {
            Box(Dark,{-217,402,-51-I*16},{44,3,14});
            Ball(Brass,{-217,399,-51-I*16},{4,4,4});
        }
        Disc(Brass,{-217,428,-38},22,4);
        Disc(Brass,{-217,428,-23},3,30);
        Disc(Set.Finish(0xffb269,.7,.7),{-217,428,-4},33,24);
        for (int I=0; I<3; ++I)
        {
            double X=-379+I*46;
            Box(Dark,{X,457,57},{40,4,53});
            Box(Paint,{X,454,57},{35,2,48});
            for (int J=0; J<23; ++J)
            {
                double H=11+sin(J*.16+I)*5+Rand.FRandRange(.2,3);
                Box(Blue,{X-14.3+J*1.3,452,38+H*.5},{1.35,1,H});
            }
        }
        Box(Moss,{-325,213,-97},{164,66,2});
        for (int S : {-1,1})
        {
            Box(Paint,{-325,213+S*27,-95.96},{161,2,.1});
            for (int J=0; J<32; ++J)
                Box(Paint,{-325+83*S,182+J*2,-97},{5,1,.7},sin(J)*13);
        }
        // A book left open at the foot of the bed.
        for (int S : {-1,1})
        {
            Box(Blue,{-280+S*7,270,-35.2},{14,21,1},-3,S*7);
            Box(Paper,{-280+S*7,270,-34.2},{13,20,1.4},-3,S*7);
        }
        Box(Oak,{-212,314,4},{51,97,204});
        for (int S : {-1,1})
        {
            Box(Dark,{-239,314+24*S,4},{4,46,196});
            Rod(Brass,{-243,314+6*S,-3},{-243,314+6*S,18},2);
        }
    }
    void Bath()
    {
        for (int I=0; I<9; ++I)
            for (int J=0; J<14; ++J)
                Box((I+J)%2 ? Paint : Blue,{-166+I*20,181+20*J,-97},{19.7,19.7,2});
        Box(Ivory,{-85,419,-69},{178,80,54});
        Box(Blue,{-85,419,-42},{160,66,1});
        for (int I=0; I<3; ++I) Jar({-30-I*10,452,-37.5},I ? Blue : Green,7,13+I*3);
        for (int S : {-1,1})
        {
            Box(Ivory,{-85,419+S*37,-40},{178,6,5});
            Box(Ivory,{-85+S*84,419,-40},{10,74,5});
        }
        Rod(Steel,{-177,378,99},{6,378,99},3);
        for (int I=0; I<18; ++I)
        {
            Ball(Steel,{-165+I*5,378,96},{2,5,10});
            Box(Blue,{-165+I*5,375,4},{8,.8,178},I%2 ? 43 : -43);
        }
        Box(Ivory,{-6,326,-64},{24,41,64});
        Disc(Ivory,{-31,326,-86},32,20);
        Ball(Ivory,{-33,326,-74},{59,42,38});
        Ball(Ivory,{-36,326,-59},{55,40,8});
        Box(Ivory,{-6,326,-31},{25,43,3});
        Disc(Steel,{-6,326,-29},5,1);
        Ball(Paint,{-38,326,-54},{52,41,6});
        Box(Oak,{-22,222,-54},{56,76,84});
        Box(Ivory,{-23,222,-9},{60,80,6});
        Set.Surface(Ivory,64,5,[](int I,int J){
            const double Radius[]={.86,1,.99,.92,.8,.01};
            const double Z[]={-7,-2,4,4,-.5,-5.8};
            double A=I*PI/32;
            return FVector(-26+19*Radius[J]*cos(A),222+26*Radius[J]*sin(A),Z[J]);
        });
        Disc(Steel,{-26,222,-5.4},5,1);
        Rod(Steel,{0,222,-6},{0,222,9},3);
        Rod(Steel,{0,222,9},{-18,222,9},3);
        Box(Dark,{4,222,53},{4,68,80});
        Box(Steel,{1,222,53},{2,62,74});
        Box(Set.Finish(0xffe4ca,.6,1.1),{-3,222,98},{6,57,5});
        Rod(Steel,{-160,454,13},{-160,454,85},2);
        Rod(Steel,{-160,454,85},{-160,433,85},2);
        Disc(Steel,{-160,433,83},14,4);
        for (int Y : {209,235}) Disc(Steel,{-3,Y,-3},6,7);
        for (int Y : {209,235}) Disc(Brass,{-3,Y,1},5,2);
        Jar({-14,254,-6},Green,7,12);
        Rod(Brass,{-169,199,12},{-169,274,12},2);
        Box(Plaid,{-168,239,-16},{4,48,58});
    }
};
}

bool Furnish(FSet& Set)
{
    FRoom Room{Set};
    if (!Room.Palette()) return false;
    Room.Shell();
    Room.Sofa();
    Room.Entry();
    Room.Table();
    Room.Television();
    Room.Books();
    Room.Kitchen();
    Room.Bedroom();
    Room.Bath();
    return true;
}
}
