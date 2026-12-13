// Two people hurrying in opposite directions: a child heading home and
// a doctor who has left dinner behind. Coordinates are in body heights.
struct Departure {
    const Stage& s;
    bool girl;
    float phase, travel, stride, h;
    float2 origin;
    Pose pose[2];
    float2 project(float f,float side,float level) const{
        if(girl){
            float z=1/(1+.16f*f-.049f*side);
            return s.uv(.409+.333f*z*(.29f*f+.957f*side),.479+z*(.688-.746*level));
        }
        float z=1/(1+.536f*f+.161f*side);
        return s.uv(.85+.185*z*(-.289*f+.958*side),.18+z*(.346-.416*level));
    }
    Departure(const Stage &s):s(s),girl(s.id==Door){
        phase=(girl?s.age*(1.362f-.022f*s.age):s.age*1.187f)+.116f;
        stride=girl?1.13f:.74f;
        travel=stride*(phase-.116f);
        origin=project(travel,0,0);
        h=origin.y-project(travel,0,1).y;
        for(int i=0;i<2;i++){
            auto lp=samplePose(girl?2:0,phase+.5f*i);
            float sign=i?1:-1;
            float sway=.012*sinf(phase*tau-.38);
            for(int j=0;j<JointCount;j++){
                float z=lp[j].y;
                float x=(girl?.068f:.052f)*sign;
                if(j==Hip)x+=sway;
                if(j>=Shoulder){
                    x=sway+sign*(girl?.137f:.098f);
                    if(girl){
                        z-=.115;
                        if(j==Elbow)x+=.084*sign;
                        if(j==Wrist)x+=(.137+.026*cosf(phase*tau))*sign;
                    }else{
                        if(j==Elbow)x+=.048*sign;
                        if(j==Wrist)x+=.061*sign;
                    }
                }
                pose[i][j]=project(travel+lp[j].x,x,z);
            }
            // Preserve both mitten silhouettes despite a short foreshortened swing.
            if(girl&&i==0){
                float2 a=pose[0][Shoulder];
                pose[0][Elbow]=a+xy(-.114,.115+.025*cosf(tau*phase))*h;
                pose[0][Wrist]=a+xy(-.215,.20+.041*sinf(tau*phase-.7))*h;
            }
        }
    }
};
void Stage::departures(){
    if(id!=Door&&id!=Corridor)return;
    Departure actor(*this);
    bool girl=actor.girl;
    float h=actor.h,phase=actor.phase,bodySwing=sinf(tau*phase);
    float2 p=actor.origin;
    float bright=smooth(.18,.835,u);
    float3 tint=girl?(rgb(0x909bd0)+float3{.591,.403,.123}*bright):rgb(0x739692)*(.971f-.242f*u);
    sheet=girl?"girlcel":"doctorcel";
    float2 hips=.5f*(actor.pose[0][Hip]+actor.pose[1][Hip]);
    float2 torso=hips-xy(0,h*(girl?.027:.019));
    if(girl){
        for(int j=0;j<14;j++){
            int n=int(floor(phase*2))-j;
            float x=(n*.5f-.116f)*actor.stride+.173f;
            float2 step=actor.project(x,n%2?.068:-.068,0);
            float z=step.y-actor.project(x,0,1).y;
            if(z<0||step.y>960||step.x<0)break;
            oval(step+xy(0,z*.016),z*.041,z*.015,colour(0xe8d3cd,.335),-.61,14);
            oval(step,z*.047,z*.021,colour(0x263758,.492),-.51,14);
        }
    }else{
        line(p,p+xy(-3,h*.56),h*.142,h*.281,colour(0x617875,.245),colour(0x407273,0),5);
    }
    oval(p,h*.213,h*.037,colour(girl?0x232b40:0x0f3033,girl?.242:.286),-.093,19);
    for(int i=0;i<2;i++){
        const auto &q=actor.pose[i];
        float3 cloth=tint*(i?1.031f:.917f);
        float2 sole=.68f*q[Heel]+.32f*q[Toe];
        sole.y=max(q[Heel].y,q[Toe].y);
        if(girl){
            skin(float4{604,45,792,547},array<float2,4>{xy(705,72),xy(691,258),xy(689,432),xy(687,535)},
                array<float2,4>{q[Hip],q[Knee],q[Ankle],sole},h*.000993f,cloth,false,848);
            skin(float4{426,56,567,514},array<float2,4>{xy(492,124),xy(496,258),xy(490,392),xy(487,457)},
                array<float2,4>{q[Shoulder],q[Elbow],q[Wrist]*.762f+q[Elbow]*.238f,q[Wrist]},h*(i?1:-1)*.00111f,tint,true,848);
        }else{
            skin(float4{626,43,770,536},array<float2,4>{xy(697,83),xy(695,248),xy(697,459),xy(696,522)},
                array<float2,4>{q[Hip],q[Knee],q[Ankle],sole},h*.001124f,cloth,false,848);
            skin(float4{429,70,550,476},array<float2,4>{xy(485,122),xy(484,262),xy(504,399),xy(501,448)},
                array<float2,4>{q[Shoulder],q[Elbow],q[Wrist]*.769f+q[Elbow]*.231f,q[Wrist]},h*(i?1:-1)*.001096f,tint,true,848);
        }
    }
    if(girl){
        cel("girlcel",torso,xy(.499,.871),xy(.459,.704)*h,.041*bodySwing,
            {.069,.0,.457,.968},rgba(tint),.087+.12f*bodySwing);
        // A scarlet scarf, two layers of cloth with a phase delay toward the fringe.
        for(int j=0;j<2;j++){
            float2 root=torso-xy(-.032,.32)*h;
            float2 lastA=root,lastB=root;
            for(int i=0;i<=30;i++){
                float q=i/30.f;
                float wave=sin(phase*tau*.827-q*4.915+j*.884);
                float2 m=root+xy(.216*q+.069*q*wave,.002+.445*q-.126*j*q+.036*q*wave)*h;
                float2 v=xy(.052+.011*wave,-.011-.019*wave)*h;
                float2 A=m+v,B=m-v;
                int tone=j?0xa81915:0x791e1d;
                float3 hue=rgb(tone)*(.753f+.362f*(.5f+.5f*wave))+.055f*rgb(0xff8932);
                hue*=float3{.72,.58,.582}+.28f*tint;
                if(i)strip(lastA,lastB,A,B,rgba(hue),rgba(hue),q-.03333,q,{9,bodySwing,float(j),0});
                if(i)line(lastA,A,h*.004,h*.002,colour(0xf37933,.53));
                lastA=A;lastB=B;
            }
            for(int i=0;i<12;i++){
                float2 a=lastA+(lastB-lastA)*(i/11.f);
                line(a,a+xy(.013*bodySwing+.007*sinf(i+t*4),.023+.028*rnd(i+7))*h,h*.008,h*.003,colour(j?0xb5391c:0x911917));
            }
        }
        float2 hand=actor.pose[0][Wrist];
        float2 hook=hand+xy(-.181,-.057+.025*cosf(tau*phase))*h;
        float2 knot=hook+spin(xy(0,.128)*h,.201f*cosf(4.72*t));
        line(hand,hook,h*.014,h*.009,colour(0x6b401d),colour(0xd69638));
        line(hook,knot,h*.006,h*.004,colour(0xa43711));
        float2 lamp=knot+xy(-.105,.119)*h;
        spot(light,lamp,h*.354,h*.25,colour(0xff6c17,.32),1);
        spot(light,xy(lamp.x,p.y),h*.381,h*.091,colour(0xffb82f,.357),1);
        cel("fishcel",knot,xy(.744,.205),xy(.512,.256)*h,-.16+.121*cosf(phase*tau-.33),{0,0,1,1},colour(0xfff0bc),.131*sinf(phase*3));
        spot(air,lamp,.176*h,h*.13,colour(0xff8831,.173),1);
    }else{
        cel("doctorcel",torso,xy(.508,.727),xy(.411,.684)*h,.034*bodySwing,
            {.049,0,.455,.985},rgba(tint),-.052+.136*bodySwing);
    }
}
