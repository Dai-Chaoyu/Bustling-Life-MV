// Opaque paintings on different depth planes give a clean silhouette to a camera move.
// Pivots and registration marks use the hand-painted model sheets in production/assets.
void Stage::paperStage(){
    if(id==Ink){
        // The wrist sets the angle. Split bristles deposit a trail that stays on the table.
        float k=smooth(.136,.801,u), end=.39f*k+.61f*smooth(.161,.766,u);
        float air=1-smooth(.009,.138,u)+smooth(.80,1,u);
        auto mark=[&](float s){
            return uv(.422+.276*s+.016*sinf(kPi*s),.816-.195*s-.049*sinf(5.17*s)+.008*sin(10*s));
        };
        float2 root=mark(end),tip=root+xy(-120*(1-k)*air+164*k*air,-air*158)*z;
        float angle=.048+.079*sinf(end*4.7+.11)-.138*air;
        float2 L=tip+xy(640,34);
        for(int j=0;j<5;j++) {
            float w=28+28*j;
            line(tip+xy(71*air,4),L,11+w*.16,w,colour(0x2f1221,.135f-.12f*air),colour(0x100f1d,0),5);
        }
        if(end>0){
            int n=ceilf(105*end);
            for(int j=0;j<16;j++){
                float v=(j-7.f)/8.f;
                for(int i=0;i<n;i++){
                    float s=i/105.f,b=min(end,(i+1)/105.f);
                    auto bristle=[&](float a){
                        float w=powf(max(0.f,sin(kPi*a)),.38)*z*(1-.85f*smooth(end-.18f,end,a));
                        return mark(a)+xy(5*v,16*v+(rnd(j+13)-.5f)*2+1.33f*sinf(31*a+j*.32))*w;
                    };
                    if(j>11 && rnd(i/3+j*99)<.128)continue;
                    float w=powf(max(0.f,sinf(kPi*(s+b)*.5)),.532)*z*(j<11?4.4:1.9);
                    line(bristle(s),bristle(b),w+.56,w,colour(j%5?0x170f16:0x2b1c23,.77),colour(0x1e141c,.89),0);
                }
            }
        }
        float width=1730.f*z;
        cel("scribe",tip,xy(.294,.9645),xy(width,width/1.5f),angle,{0,0,1,1},colour(0xfff8ef),.061f*sinf(age*2.55));
    }
    if(id==Gift||id==Window||id==Sleeping){
        bool market=id==Gift,rest=id==Sleeping;
        float2 top=market?uv(.507,.036):uv(.302,.036);
        float w=(market?.703:.376)*z*2100;
        float swing=market?.208f*cosf(age*2.31-.37)*expf(-age*.17):.049f*sin(2.11*t);
        float orient=(market?-.032f:.03f)+swing*.47f;
        float2 hook=top+spin(xy(0,sy*(market?.173:.109)),swing);
        float2 glowPt=hook+spin(xy(-.107,.21)*w,orient);
        float lamplight=.83+.067*cos(4.24*t)+pulse*.23;
        if(rest)lamplight*=.971-.332*u;
        spot(light,glowPt,.69*w,.419*w,colour(0xff7921,.27*lamplight),1,orient);
        spot(light,glowPt,.49*w,.277*w,colour(0xffbc4b,.34*lamplight),1,orient);
        line(top,hook,sy*.0046,sy*.004,colour(0xc32410),colour(0xff791a));
        oval(top,sy*.009,sy*.006,colour(0xd52d17));
        float3 tint=rgb(0xfff5da)*(.935f+.17f*lamplight);
        float yaw=market?.215f*cosf(1.72f*age):.141f*cosf(t*1.1f);
        cel("fishcel",hook,xy(.744,.205),xy(w,w*.5),orient,{0,0,1,1},rgba(tint),yaw,.041*sin(t));
        spot(air,glowPt,.384*w,.271*w,colour(0xffb140,.149*lamplight),1,orient);
    }
    if(id==Message){
        glow(.61,.521,483,0xffb851,.05+.09*u);
        flakes(218,79,-123,.38);
        for(int i=0;i<5;i++){
            float p=.15+.21*i, offset=.136*age;
            float k=fractional(p+offset);
            glow(.374+.413*k,.189+.016*sinf(8*k),12,0xffcf73,.188+.18*sin(3*t+i));
        }
    }
    if(id==Lion){
        // Flight in three beats: gathering weight, crest, landing. The camera tilts up.
        float s=.15f*u+.85f*smooth(0,1,u);
        float jump=4.01*s*(1-s);
        float w=1172+492*s+104*jump;
        float phi=-.22*cosf(kPi*s)+.042*sin(7.05*age);
        float2 centre=xy(458+1218*s,617-267*jump-43*s+19*cos(4*kPi*u));
        float3 tint=rgb(0xfff1d4)+float3{.033,.135,.19}*(float)(jump*.82+.16*pulse);
        spot(light,centre,w*.67,w*.33,colour(0xff8527,.16+.08*jump),1);
        cel("lioncel",centre,xy(.5,.50),xy(w,w*827/1902),phi,{0,0,1,1},rgba(tint),.31f-.54f*s,-.11+.24*s);
        // Three long silk ribbons fly from the tail in the wake of the leap.
        for(int j=0;j<3;j++){
            float2 a=centre+spin(xy(-.34f*w,w*(.039f*j-.01f)),phi);
            float2 lastA=a,lastB=a;
            for(int n=1;n<=49;n++){
                float g=n/49.f,h=.67+g*.76;
                float2 p=a+xy(-(423+71*j)*g,55*g+g*73*sinf(8*age-9*g+j)+g*51*(1-j));
                float breath=(.52+.43*sinf(13*g-age*4+j))*sin(kPi*g);
                float2 v=xy(4*cosf(7*g),14+6*j)*float(breath*h);
                strip(lastA,lastB,p-v,p+v,colour(j==1?0xffba48:0xc7201c,.76),colour(j==1?0xffdc6c:0xf64423,.92),g-.02f,g,{4,0,0,0});
                lastA=p-v;lastB=p+v;
            }
        }
    }
    if(id==Patrol)patrol();
}
#include "patrol.h"
