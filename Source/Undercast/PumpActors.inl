// Inside ASnowHUD::DrawPump. Draw contact and danger on the floor first,
// then interleave DrawJack, DrawCat and DrawEnemy with the solid machinery.
constexpr float Foreshorten = PumpRoom::Depth;
auto Arc = [&](float X,float Y,float Radius,float Start,float Span,float Width,FLinearColor C) {
    const int Count = int(7*std::abs(Span))+1;
    for (int J=0; J<Count; ++J)
    {
        const float A = Start+Span*J/Count, B=A+Span/Count;
        Line(X+Radius*cos(A),Y+Foreshorten*Radius*sin(A),
             X+Radius*cos(B),Y+Foreshorten*Radius*sin(B),Width,C);
    }
};
const FLinearColor Ember(1,.14,.055), Spore(.88,.24,1), Shade(.008,.003,.018,.87);
for (const auto& E : G.Enemies)
{
    if (E.HP<=0) continue;
    Soft(E.Pos.X+11,E.Pos.Y-6,168,85,Shade);
    if (G.State!=PumpRoom::Playing) continue;
    if (E.Action!=PumpRoom::Warn && E.Action!=PumpRoom::Burst && E.Action!=PumpRoom::Charge) continue;
    const float X=E.Target.X, Y=E.Target.Y;
    const float Wind = E.Action==PumpRoom::Warn ? 1-E.Timer/E.Windup() : 1;
    if (E.Type==PumpRoom::Puffball)
    {
        // The expanding ring meets the fixed boundary on the burst.
        constexpr float R = PumpRoom::Splash;
        Soft(X,Y,2.5*R,2.5*R*Foreshorten,{.59,.04,.91,.18f+.38f*Wind});
        Arc(X,Y,R,0,2*PI,8,Shade);
        Arc(X,Y,R,0,2*PI,4,Spore);
        Arc(X,Y,R*Wind,0,2*PI,2+4*Wind,{1,.82,1,.85});
        for (int J=0; J<12; ++J)
        {
            float A=J*PI/6+T*.5, D=R*Wind;
            Soft(X+D*cos(A),Y+D*Foreshorten*sin(A),24,19,White);
        }
    }
    else
    {
        // Project the charge lane in floor space, including the end cap.
        auto V=PumpRoom::Delta(E.Pos,E.Target);
        float A=atan2(V.Y,V.X), DX=cos(A), DY=sin(A);
        constexpr float R=PumpRoom::Width;
        Arc(X,Y,R,A-PI/2,PI,4,Ember);
        for (int Side : {-1,1})
        {
            float U=-DY*R*Side, W=DX*R*Side*Foreshorten;
            Line(E.Pos.X+U,E.Pos.Y+W,X+U,Y+W,8,Shade);
            Line(E.Pos.X+U,E.Pos.Y+W,X+U,Y+W,4,Ember);
        }
        for (float D=fmod(T*180,68.); D<PumpRoom::Length(V); D+=68)
        {
            float PX=E.Pos.X+D*DX, PY=E.Pos.Y+D*DY*Foreshorten;
            Soft(PX,PY,158,120,{1,.06,.02,.14f+.31f*Wind});
            for (int Side : {-1,1})
                Line(PX,PY,PX-17*DX-26*DY*Side,PY+(-17*DY+26*DX*Side)*Foreshorten,
                     3+3*Wind,{1,.42,.1,.83});
        }
    }
}

constexpr float PlayerScale=.9f;
const float JX=G.Jack.X, JY=G.Jack.Y;
const bool Fallen=G.State==PumpRoom::Lost;
const int Stance=Fallen ? -1 : G.ActionFrame();
const bool ActivePose=!Fallen && (G.Moving || Stance>=0);
// The sole advances 22cm per sample in the running pose bake. Strike and
// roll poses follow the rule beats in PumpRoom, so the drawn wind-up,
// contact and recovery match the frames where the simulation acts.
int Frame=ActivePose ? int(G.Distance/(22*1.28*PlayerScale))%8 : Fallen ? 15 : 0;
if (Stance>=0) Frame=Stance;
const int HeadingRow=SnowRescue::PoseRow(G.Heading.X,G.Heading.Y);
const int JackIndex=(ActivePose ? HeadingRow : G.Facing)*16+Frame;
const uint8* Contacts=(ActivePose ? FightShadows : Shadows).GetData()+JackIndex*ShadowStride;
Soft(JX,JY,134,60,Shade);
if (G.Dodge>0)
{
    // Long bright streaks while the bound covers ground, short faint ones
    // on landing. They stay at hip height, clear of the floor telegraphs.
    const bool Leaping=G.DodgeBeat()==PumpRoom::Active;
    float DX=G.Heading.X, DY=G.Heading.Y;
    for (int J : {-1,0,1})
    {
        float X=JX-24*DY*J, Y=JY-28+24*DX*J*Foreshorten;
        float Length=(J ? 84 : 117)*(Leaping ? 1 : .6f);
        Line(X-33*DX,Y-33*DY*Foreshorten,X-Length*DX,Y-Length*DY*Foreshorten,
            Leaping ? 4 : 2,{.5,1,1,float(Leaping ? 2*G.Dodge : 4*G.Dodge)});
    }
}
for (int J=0; !G.Dodge && J<ShadowStride; J+=4)
{
    const float Z=Contacts[J+2], D=3*Contacts[J+3]+.17f*Z;
    const float X=JX+1.28f*PlayerScale*(Contacts[J]-128)+Z*.32f;
    const float Y=JY+1.28f*PlayerScale*Foreshorten*(Contacts[J+1]-128)+Z*.17f;
    Soft(X,Y,D,D*Foreshorten,{.012,.006,.03,Z==0 ? .74f : .19f-.0009f*Z});
}
auto DrawJack = [&]() {
    const float Bob=ActivePose || Fallen ? 0 : 1.3*sin(2.7*T);
    const FLinearColor Dye=!Fallen && G.Hurt>.92 ? FLinearColor(1,.32,.24) : White;
    // A confirmed hit shoves the sprite away from its source for a moment.
    const float Shove=Fallen ? 0 : 20*FMath::Max(0.f,float(G.Hurt-(G.HurtDuration-.3))/.3f);
    const float BodyX=JX+Shove*float(G.Knock.X), BodyY=JY+Shove*Foreshorten*float(G.Knock.Y);
    const bool Thermal=Story && !Walker.Night.Gear.Equipped();
    if (G.Dodge && !Fallen)
    {
        // The tuck is a separate unarmed bake from the high camera.
        constexpr float Scale=2*PlayerScale;
        Tile(Thermal ? 26 : 25,BodyX-96*Scale,BodyY-122.5f*Scale,
             192*Scale,192*Scale,Dye,PumpRoom::RollFrame(G.Dodge)/20.f,
             Spillway::Bearing(G.Heading)/24.f,1/20.f,1/24.f);
        return;
    }
    const float Rows=Thermal ? 26.f : 24.f;
    const int Extra=Fallen ? 24+G.Facing : HeadingRow;
    const int Col=Thermal && !ActivePose ? Extra%16 : Frame;
    const int Row=Thermal && !ActivePose ? 24+Extra/16 : HeadingRow;
    Tile(Thermal ? 24 : ActivePose ? 19 : 17,BodyX-128*PlayerScale,BodyY-259*PlayerScale-Bob,
         256*PlayerScale,320*PlayerScale,Dye,Col/16.f,Row/Rows,1/16.f,1/Rows);
    const auto Swing=Fallen ? PumpRoom::Idle : G.StrikeBeat();
    if (Swing==PumpRoom::Windup)
    {
        // Wind-up: a gathering glint at the drawn-back hand, aimed at the target.
        const float Draw=float((G.StrikeTime-G.Strike)/(G.StrikeTime-G.StrikeContact));
        const float HX=JX-30*float(cos(G.Aim)), HY=JY-92-30*Foreshorten*float(sin(G.Aim));
        if (G.Power) Soft(JX,JY-83,175,190,{1,.34,.04,.6f*Draw});
        Soft(HX,HY,18+34*Draw,18+34*Draw,{1,.6,.2,.35f+.5f*Draw});
        Soft(HX,HY,8+10*Draw,8+10*Draw,White);
    }
    else if ((Swing==PumpRoom::Active || Swing==PumpRoom::Recovery) && G.Strike>.06)
    {
        // Contact then recovery. The full arc and spark appear only when the
        // strike removed health; a swing at nothing leaves a thin grey trace.
        const float Blend=float((G.StrikeContact-G.Strike)/(G.StrikeContact-.06));
        const float A=G.Aim-.675f+float(G.Strike-G.StrikeContact)*6;
        const float R=PumpRoom::Reach*(.65f+.35f*Blend);
        if (G.Impact>0 || G.Miss<=0)
        {
            if (G.Power) Arc(JX,JY,76+125*Blend,0,2*PI,9,{1,.63,.15,1-Blend});
            Arc(JX,JY-55,R,A,1.35,Swing==PumpRoom::Active ? 10 : 6,{1,.48,.09,1-Blend});
            Arc(JX,JY-55,R-4,A+.25f,.85,4,{1,.92,.58,1-Blend});
        }
        else Arc(JX,JY-55,R,A,1.35,3,{.62,.66,.74,.55f*(1-Blend)});
    }
    if (G.Evade>0 && !Fallen)
    {
        // A dodge turned a threat away: a cool ring opens around the torso.
        const float U=1-float(G.Evade/G.EvadeTime);
        Arc(BodyX,BodyY-62,48+44*U,0,2*PI,3+3*(1-U),{.5,1,1,.9f*(1-U)});
        for (int J=0; J<6; ++J)
        {
            const float Spin=J*PI/3+U*1.8f, Out=56+56*U;
            Soft(BodyX+Out*cos(Spin),BodyY-62+Out*Foreshorten*sin(Spin),14,14,{.7,1,1,1-U});
        }
    }
    if (G.Healing>0 && !Fallen)
        for (int J=0; J<9; ++J)
            Soft(JX+49*cos(J*2.4+T*3),JY-18*J+130*G.Healing-73,22,32,{.19,1,.55,.95});
};

const float CatX=G.Cat.X, CatY=G.Cat.Y;
Soft(CatX+4,CatY+1,94,33,Shade);
if (G.Lure>0 && !Fallen)
    Arc(CatX,CatY,45+28*fmod(T*2,1.),0,2*PI,2,Ice);
auto DrawCat = [&]() {
    const bool Right=G.CatFacing<2 || G.CatFacing>6;
    const float U=fmod(G.CatDistance,112.)/112.;
    const bool Leap=G.CatMoving && U>.23;
    const int Pose=Leap ? 2 : G.CatMoving || fmod(T,5.)>4.45 ? 1 : 0;
    const float Size=Pose==0 ? 66 : 80;
    const float Rise=Leap ? 17*sin(PI*(U-.23)/.77) : G.Lure>0 ? 5*std::abs(sin(9*T)) : 0;
    const float Anchor=Pose==0 ? .714f : Pose==1 ? .69f : .81f;
    Tile(2,CatX-Size*.5f,CatY-Size*Anchor-Rise,Size,Size,White,
         (Pose%2+int(Right))*.5f,Pose/2*.5f,Right ? -.5f : .5f,.5f);
    if (G.Lure>0 && !Fallen)
        for (int J=-1; J<=1; ++J)
            Line(CatX+9*J,CatY-56-Rise,CatX+16*J,CatY-68-Rise,4,Ice);
};

auto DrawEnemy = [&](const PumpRoom::Enemy& E) {
    const bool Maw=E.Type==PumpRoom::Cindermaw, Warn=E.Action==PumpRoom::Warn;
    const FLinearColor Tint=Maw ? Ember : Spore;
    const float X=E.Pos.X, Y=E.Pos.Y, H=112;
    if (E.HP>0)
    {
        bool Right=E.Facing<2 || E.Facing>6;
        float Bob=Maw ? 6*std::abs(sin(E.Distance*.045)) : 10+6*sin(T*4+X*.01);
        float Tilt=Warn ? 4*sin(T*32) : Maw ? 3*sin(E.Distance*.05) : 4*sin(T*2);
        const bool Cross=FMath::Abs(X-JX)<73 && Y>=JY && Y-JY<105;
        FLinearColor Coat=E.Flash>.06 ? FLinearColor(1,.35,.29) : White;
        if (Cross) Coat.A=.57f;
        if (Warn && !Fallen && !Cross) Soft(X,Y-55,236,186,Tint);
        // Hit reaction: knocked back along the blow, squashed and tipped away.
        // Only the sprite moves; the gauge and distraction mark stay put.
        const float Jolt=float(E.Recoil/PumpRoom::RecoilTime);
        const float KX=X+18*Jolt*float(E.Knock.X), KY=Y+18*Jolt*Foreshorten*float(E.Knock.Y);
        Tilt+=10*Jolt*(E.Knock.X<0 ? -1 : 1);
        Piece(Maw ? 0 : 1,KX,KY+14-Bob,(Maw ? 130 : 108)*(1+.08f*Jolt),H*(1-.1f*Jolt),Right,Coat,Tilt);
        if (Fallen) return;
        // Lift the gauge out of Jack's silhouette as a maw rushes through.
        float Bar=Y-H-25;
        if (FMath::Abs(X-JX)<84 && Bar>JY-198 && Bar<JY+14) Bar=JY-198;
        Box(X-39,Bar,78,13,Ink);
        Box(X-36,Bar+3,72,7,{.14,.03,.037});
        Box(X-36,Bar+3,72.f*E.HP/E.MaxHP,7,{.96,.035,.06});
        if (E.Distracted) Arc(X,Bar-13,6,0,2*PI,3,Ice);
    }
    if (E.Flash>0)
    {
        float U=1-E.Flash/(E.HP>0 ? .16f : .32f);
        for (int J=0; J<9; ++J)
        {
            float A=2.4*J, R=10+U*(E.HP>0 ? 61 : 98);
            Line(X+R*cos(A),Y-55+R*sin(A),X+(R+18)*cos(A),Y-55+(R+18)*sin(A),
                 5*(1-U),J%2 ? Gold : White);
        }
    }
};
