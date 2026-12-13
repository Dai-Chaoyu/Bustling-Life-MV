// Side view. Each actor has an unbroken weight-bearing leg and a swinging leg.
// All parts use the solved Godot joint positions. The shoe follows the local
// slope at heel strike, rotates about the toe, then leaves the ground.
void Stage::walk(float2 pos,float h,float phase,int role,float heading,float slope) {
    bool child=role>=2, girl=role==2||role==3;
    const char *costume=child?(girl?"runnercel":"boycel"):"climbcel";
    if(!sheet)sheet=costume;
    float material=strcmp(sheet,costume)?8:7;
    if(material==8)sheet2=costume;
    const size_t begin=mesh.size();
    auto at=[&](float2 q){
        float ground=slope*heading*q.x*smooth(.451,.108,q.y);
        return pos+xy(q.x*heading,-q.y-ground)*h;
    };
    Pose a[2]={samplePose(child?2:1,phase),samplePose(child?2:1,phase+.5)};
    float2 hip=(a[0][Hip]+a[1][Hip])*.5f;
    float wave=sinf(tau*phase+.21f);
    float3 warm=child?rgb(0xfff6e5):rgb(0xc3d2ed)*.873f;
    float3 cloth=warm*(role==1?.871f:1.f);
    for(int j=0;j<2;j++){
        auto &pose=a[j];
        float2 ankle=at(pose[Ankle]),sole=simd_normalize(at(pose[Toe])-at(pose[Heel]))*heading;
        float2 bottom=ankle+xy(-sole.y,sole.x)*h*(child?.039:.048);
        array<float2,4> dst={at(pose[Hip]),at(pose[Knee]),ankle,bottom};
        float3 light=cloth*(j?.993f:.682f);
        if(child){
            skin({1074,72,1478,998},{xy(1255,169),xy(1249,461),xy(1226,882),xy(1226,970)},
                 dst,h*.000456,light,false,1536,material);
        }else{
            skin({1053,56,1456,1016},{xy(1284,117),xy(1273,448),xy(1285,894),xy(1285,991)},
                 dst,h*.000493,light,false,1536,material);
        }
    }
    auto arm=[&](int j) {
        auto &pose=a[j];bool carrying=j&&child;
        float2 shift=child?xy(-.048,-.166):xy(-.023,-.069);
        float2 shoulder=at(pose[Shoulder]+shift);
        float2 elbow=at(pose[carrying?HeldElbow:Elbow]+shift);
        float2 wrist=at(pose[carrying?HeldWrist:Wrist]+shift);
        float2 forearm=wrist-elbow;
        float3 armLight=cloth*(j?1.027f:.62f);
        if(carrying){
            float2 tip=wrist+xy(.182+.023*wave,-.414-.047*wave)*h;
            float2 hook=tip+xy(.057*sinf(3.4*t+.38*role),.115)*h;
            line(wrist,tip,h*.014,h*.01,colour(0x9d4628),colour(0xe0aa62));
            line(tip,hook,h*.009,h*.007,colour(0xeec68a));
            if(role==2)koi(hook+xy(.217,.071)*h,h*.509f,-.063f+.079f*wave,.82f*sinf(t*4),1);
            else lantern(hook+xy(0,.101)*h,h*(role==3?.114:.1),wave*.162,t+phase,role==3);
            spot(light,wrist+xy(.058,-.184)*h,h*.298,h*.28,colour(0xff8330,.224),1);
        }
        array<float2,4> points={shoulder,elbow,wrist-.165f*forearm,wrist+.184f*forearm};
        if(child)skin({743,79,1030,967},{xy(876,220),xy(879,493),xy(880,721),xy(884,895)},
            points,h*.000548f,armLight,true,1536,material);
        else skin({718,61,1019,999},{xy(887,188),xy(881,487),xy(851,755),xy(826,943)},
            points,h*.000556f,armLight,true,1536,material);
    };
    arm(0);
    float lean=heading*((child?.114f:.085f)+.022f*wave);
    if(child&&!girl) {
        float2 start=at(hip+xy(.023,.313));
        for(int j=0;j<2;j++){
            float2 lastA=start,lastB=start;
            for(int k=0;k<=28;k++){
                float m=k/28.f;
                float2 r=start+xy(-m*(.464-j*.081),m*(.071*j+.069*sinf(7.8*m-t*7+role+j)))*h;
                float2 d=xy(.012,.043-.011*m)*h;
                if(k)strip(lastA,lastB,r+d,r-d,colour(j?0xae1e17:0xde3c1b),colour(j?0xb5281a:0xe63714),m-.036,m,{9,phase,float(j),0});
                lastA=r+d;lastB=r-d;
            }
        }
    }
    if(child)cel(costume,at(hip),xy(girl?.621:.539,.821),xy(.502,.773)*h,
        lean,{.012,0,.462,1},rgba(cloth),.095f*wave);
    else cel(costume,at(hip),xy(.54,.838),xy(.305,.653)*h,lean,
        {.095,0,.406,1},rgba(cloth),.085f*wave);
    arm(1);
    if(!child) {
        float breath=fractional(phase*.46f+.58f);
        spot(air,at(hip+xy(.186+.189*breath,.384+.064*breath)),h*(.061+breath*.138),h*(.038+breath*.057),
            colour(0xe2f4ff,.308*sin(kPi*breath)),8,.04,0,2*breath);
    }
    for(size_t i=begin;i<mesh.size();i++)
        if(mesh[i].style.x==material)mesh[i].style.y=role;
}
void Stage::procession(){
    if(id==March){
        float2 pole=uv(.137,.349);float h=sy*.216,w=sy*.119;
        float2 top=pole-xy(0,h);
        line(pole,top,h*.014,h*.011,colour(0x402d27),colour(0xc8955d));
        oval(top,2.66*z,2.66*z,colour(0xe9b671));
        auto cloth=[&](float a,float b){
            float wave=.135*sinf(8*a-6*t)+.062*sin(12*a-7*t+2*b);
            return top+xy(a*w*(.931+.029*sin(5.7*t-4*a)),w*(.023+.669*b+a*(.132+wave)));
        };
        for(int j=0;j<22;j++){
            float a=j/22.f,b=(j+1)/22.f;
            auto red=[&](float k){return paint(colour(0x9d1416),colour(0xeb3924),.52+.458*sin(8*k-6*t));};
            strip(cloth(a,0),cloth(a,1),cloth(b,0),cloth(b,1),red(a),red(b),a,b,{4,0,0,0});
        }
        auto star=[&](float x,float y,float r,float a){
            float2 m=cloth(x/30,y/20);
            for(int i=0;i<10;i++){
                auto edge=[&](int j){return m+dir(a+j*kPi*.2f)*(w*r/30*(j%2?.394f:1.f));};
                tri(m,edge(i),edge(i+1),colour(0xffd576));
            }
        };
        star(5,5,3,-kPi*.5);
        for(auto k:{xy(10,2),xy(12,4),xy(12,7),xy(10,9)})star(k.x,k.y,1,atan2f(5-k.y,5-k.x));
        for(int j=0;j<2;j++){
            float x=.68f+j*.089f-age*.0336f;
            auto path=[](float xx){return .397f+.551f*xx+.012f*cosf(8*xx);};
            float2 p=uv(x,path(x));
            float hh=sy*(.149-.006*j);
            for(int i=1;i<=25;i++){
                float X=(floorf(x/.018f)+i)*.018f;
                float2 m=uv(X,path(X)+(i%2?.004f:-.002f));
                oval(m,6.4,2.24,colour(0x1f3c62,.59*smooth(22,1,i)),.235f,10);
            }
            oval(p+xy(11,0),hh*.236,hh*.036,colour(0x10223a,.34),.205);
            walk(p,hh,.0336f*2100*age/(c.crop.z*hh*.688f)+.37f*j,j,-1,-.42857f*(.551f-.096f*sinf(8*x)));
        }
    }
    if(id==EmptyBridge){
        const float offset[]={.296,.145,-.028,-.181};
        const float stature[]={.202,.221,.179,.188};
        const int role[]={4,2,5,3};
        for(int j=0;j<4;j++){
            float x=offset[j]+.1398f*age;
            float y=.553+.777*sqr(x-.516);
            float2 p=uv(x,y);
            float h=sy*stature[j];
            walk(p,h,.1398f*2100*age/(c.crop.z*h*1.13f)+j*.442f,role[j],1,-.665*(x-.516));
        }
    }
}
