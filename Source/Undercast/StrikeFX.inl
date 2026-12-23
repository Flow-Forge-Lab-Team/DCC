static constexpr int SparkSteps=70, SparkCount=260;
static const struct { const TCHAR* Name; FLinearColor Flash, Glow; float Candela, Height, Fade; } StrikeLooks[]=
{
    {TEXT("Sword"),{.55f,.78f,1},{1,.55f,.16f},13,78,.05f},
    {TEXT("Mace"),{1,.42f,.07f},{1,.36f,.05f},24,44,.1f},
    {TEXT("Greatsword"),{1,.34f,.05f},{1,.32f,.035f},24,44,.1f},
    {TEXT("Strike"),{1,.5f,.1f},{1,.4f,.055f},30,52,.055f}
};
auto Ready=[&](int Kind) {
    if (!Staging || Sparks[Kind].Num()) return;
    const TCHAR* Name=StrikeLooks[Kind].Name;
    TArray<uint8> Raw;
    if (Kind) StrikeDust[Kind]=Painting(Name);
    const FString File=FPaths::ProjectContentDir()/TEXT("Cast/Rescue")/(FString(Name)+TEXT(".bin"));
    if (!FFileHelper::LoadFileToArray(Raw,*File) || Raw.Num()!=SparkSteps*SparkCount*8)
        UE_LOG(LogTemp,Fatal,TEXT("Missing strike %s"),Name);
    Sparks[Kind].SetNumUninitialized(Raw.Num()/2);
    FMemory::Memcpy(Sparks[Kind].GetData(),Raw.GetData(),Raw.Num());
};
struct Cinder { PumpRoom::Point Foot; float X,Y,TailX,TailY,Heat; };
TArray<Cinder> Embers;
auto Burst=[&](const PumpRoom::PowerStrike& H,float Boost=1) {
    if (!Staging || !H.Burning(G.Time)) return;
    const float Age=G.Time-H.Since;
    const FVector2f Along(H.Aim.X,H.Aim.Y), Across(H.Aim.Y,-H.Aim.X);
    const auto Face=H.At();
    const auto& Look=StrikeLooks[H.Kind];
    auto Read=[&](int Index,float Clock) {
        Clock=FMath::Clamp(Clock*60,0.f,SparkSteps-1.001f);
        const auto* A=Sparks[H.Kind].GetData()+4*(int(Clock)*SparkCount+Index);
        const auto* B=A+4*SparkCount;
        const float U=FMath::Frac(Clock);
        auto Mix=[&](int I){ return FMath::Lerp(A[I].GetFloat(),B[I].GetFloat(),U); };
        return FVector4f(Mix(0),Mix(1),Mix(2),Mix(3));
    };
    const float Strength=Boost*(H.Landed ? 1 : .4f), Upright=FMath::Sqrt(1-H.Floor*H.Floor);
    FVector3f Sum[2]{};
    float Power[2]{};
    for (int I=0; I<SparkCount; I+=H.Landed ? 1 : 3)
    {
        const auto Now=Read(I,Age), Was=Read(I,Age-.021f);
        if (Now.W<.02f) continue;
        auto Foot=[&](const FVector4f& P) {
            const auto D=Across*P.X+Along*P.Y;
            return PumpRoom::Point{Face.X+D.X,Face.Y+D.Y*H.Floor};
        };
        const auto A=Foot(Now), B=Foot(Was);
        Embers.Add({A,float(A.X),float(A.Y)-Now.Z*Upright,float(B.X),float(B.Y)-Was.Z*Upright,Now.W});
        const int Side=Now.X>0;
        Sum[Side]+=FVector3f(A.X,A.Y,Now.Z)*Now.W*Now.W;
        Power[Side]+=Now.W*Now.W;
    }
    const float Turn=1.13f-1.85f*FMath::Min(1.f,Age/.07f);
    const auto Flash=H.Kind==2 ? H.At(126*cos(Turn)-97,126*sin(Turn)) : Face;
    Set->Flare(0,{X0+float(Flash.X)*K,Y0+float(Flash.Y)*K},Look.Height,Look.Flash,Look.Candela*Strength*FMath::Exp(-Age/Look.Fade),700);
    for (int I:{0,1}) if (Power[I]>.05f)
    {
        const auto P=Sum[I]/Power[I];
        Set->Flare(1+I,{X0+P.X*K,Y0+P.Y*K},P.Z+42,Look.Glow,.058f*Power[I]*Strength,480);
    }
};
auto Gather=[&] {
    if (!Staging) return;
    Flying.Reset();
    for (const auto& E:Embers) Flying.Add({X0+E.X*K,Y0+E.Y*K});
    Embers.Sort([](const Cinder& A,const Cinder& B){ return A.Foot.Y<B.Foot.Y; });
};
int Lit=0;
auto Fly=[&](double Until) {
    FCanvasTriangleItem Streaks(FCanvasUVTri{},Art[4]->GetResource());
    Streaks.BlendMode=SE_BLEND_Translucent;
    Streaks.TriangleList.Reset();
    for (; Lit<Embers.Num() && Embers[Lit].Foot.Y<Until; ++Lit)
    {
        const auto& E=Embers[Lit];
        const float H=FMath::Min(E.Heat,1.f);
        const float Long=FVector2f(E.X-E.TailX,E.Y-E.TailY).Size()+7, Wide=2.5f+1.9f*FMath::Min(E.Heat,1.7f);
        const FLinearColor Hot{1+.35f*H,.2f+.72f*H,.02f+.34f*H*H*H,FMath::Min(1.f,H*2.6f)};
        const float Turn=FMath::Atan2(E.Y-E.TailY,E.X-E.TailX), C=cos(Turn), N=sin(Turn);
        auto Corner=[&](FVector2D& At,FVector2D& UV,FLinearColor& Tint,int U,int V) {
            const float A=(U-.5f)*Long, B=(V-.5f)*Wide;
            At={X0+((E.X+E.TailX)/2+A*C-B*N)*K,Y0+((E.Y+E.TailY)/2+A*N+B*C)*K};
            UV=FVector2D(U,V);
            Tint=Hot;
        };
        for (int Half:{0,1})
        {
            auto& T=Streaks.TriangleList.Emplace_GetRef();
            Corner(T.V0_Pos,T.V0_UV,T.V0_Color,0,0);
            Corner(T.V1_Pos,T.V1_UV,T.V1_Color,1,Half);
            Corner(T.V2_Pos,T.V2_UV,T.V2_Color,1-Half,1);
        }
    }
    if (Streaks.TriangleList.Num() && Shows()) Canvas->DrawItem(Streaks);
};
auto Billow=[&](const PumpRoom::PowerStrike& H) {
    if (!H.Kind || !H.Burning(G.Time)) return;
    const float Age=G.Time-H.Since;
    const float At=20*FMath::Pow(FMath::Max(0.f,Age-.012f)/1.15f,1/1.55f);
    const float Turn=FMath::Acos(FMath::Clamp(float(H.Aim.Y),-1.f,1.f));
    const int View=FMath::RoundToInt(4*Turn/PI), Frame=FMath::Min(int(At),19);
    const bool Flip=H.Aim.X<0;
    const auto Face=H.At();
    auto Cell=[&](int F,float Alpha) {
        if (F>19 || Alpha<=0) return;
        DrawTexture(StrikeDust[H.Kind],X0+(Face.X-160)*K,Y0+(Face.Y-165.6f)*K,320*K,240*K,
            (F%10+int(Flip))/10.f,(2*View+F/10)/10.f,Flip ? -.1f : .1f,.1f,{1,1,1,Alpha});
    };
    Cell(Frame,1);
    Cell(Frame+1,FMath::Frac(At));
};
