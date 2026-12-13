// A jointed paper koi. Curvature travels from the shoulder to the last
// vertebra. The tail and paired fins are separate ribbons with lagged motion.
void Stage::koi(float2 nose,float len,float angle,float phase,float opacity){
    float h=len;
    bool toy=h<220;
    float body=.588*h;
    auto centre=[=](float v) {
        float arc=phase-5.23*v;
        float depth=.143*sinf(arc)*v*v;
        float scale=1/(1+depth);
        return nose+spin(xy(-body*v*(1-.093*abs(depth)),body*.147*sinf(arc+.361)*v*v)*scale,angle);
    };
    auto shape=[](float v){
        return .44*sqrtf(sat(v*(1-v)))*(1-.542*v)+.041*v;
    };
    auto at=[=](float v,float z){
        float2 p=centre(v);
        float2 tangent=simd_normalize(centre(v+.004)-centre(v-.004));
        return p+xy(tangent.y,-tangent.x)*body*(shape(v)*z);
    };
    auto gold=[&](int tone,float alpha=1.f){return colour(tone,alpha*opacity);};
    float2 core=centre(.436);
    spot(light,core,h*.552,h*.389,gold(0xff5921,.43),1,angle);
    spot(light,core,h*.646,h*.523,gold(0xf79227,.19),0,angle);
    auto fin=[&](float x,float y,float length,float breadth,float sweep,float ph,int base){
        float2 root=at(x,y);
        float2 last1=root,last2=root;
        int n=toy?10:31;
        for(int i=1;i<=n;i++){
            float q=i/float(n),a=q-1.f/n;
            float curl=ph-4.41f*q+phase;
            float drift=sin(curl)*(.22+.78*q);
            float2 m=root+spin(xy(-q*length*(1-.075*cos(curl)),q*sweep+q*.077*drift)*h,angle);
            float b=h*breadth*powf(max(0.f,sinf(kPi*q)),.743)*(.79+.21*cosf(ph-4*q+phase));
            float2 side=spin(xy(.112*sinf(curl),1)*b,angle);
            float2 A=m-side,B=m+side;
            auto tint=[&](float p){return paint(gold(base),gold(0xffc060,.86),smooth(.10,1,p));};
            strip(last1,last2,A,B,tint(a),tint(q),a,q,{3,0,0,0});
            line(last1,A,h*.0026,h*.0019,gold(0xffde84,.86));
            line(last2,B,h*.0018,h*.0019,gold(0xff8224,.9));
            last1=A;last2=B;
        }
    };
    fin(.827,-.33,.374,.068,-.181,3.2,0xc22313);
    fin(.907,.18,.446,.068,-.032,1.71,0xe74218);
    fin(.929,.66,.36,.078,.161,.47,0xf26f1a);
    fin(.311,-.753,.304,.058,-.053,1.4,0xe64c11);
    fin(.71,.861,.211,.038,.092,3.6,0xff8224);
    int n=toy?20:54;
    for(int i=0;i<n;i++){
        float a=i/float(n),b=(i+1)/float(n);
        int m=toy?6:16;
        auto v=[&](float x,float y){
            float glint=sqr(sin(8*x+phase*.83+1.31*y));
            float top=smooth(-1,.18,y);
            float4 col=paint(gold(0x9f1d15),gold(0xf7440e),top);
            col=paint(col,gold(0xffbd43),smooth(.02,.966,y));
            col=paint(col,gold(0xffeb87),.12*glint+.077*pulse);
            point(at(x,y),xy(x,y),col,{2,0,0,0});
        };
        for(int j=0;j<m;j++){
            float low=j*2.f/m-1,high=(j+1)*2.f/m-1;
            v(a,low);v(b,low);v(b,high);v(a,low);v(b,high);v(a,high);
        }
        for(int q:{1,-1})
            line(at(a,q),at(b,q),.0026*h+.62,.0025*h+.62,gold(0xffdd7f));
    }
    fin(.328,.425,.189,.046,.141,.47,0xff7b28);
    arc(at(.211,-.78),at(.344,.04),at(.211,.77),h*.004,h*.002,gold(0xffc354),17);
    float2 eye=at(.135,-.212);
    oval(eye,h*.032,h*.031,gold(0xfed057),angle);oval(eye,h*.022,h*.022,gold(0x421914),angle);
    oval(eye+spin(xy(.006,-.008)*h,angle),h*.00675,h*.0071,gold(0xffffc5),angle,12);
    arc(at(.007,.123),at(.042,-.122),at(.078,.41),h*.0042,h*.0011,gold(0x8b2c13));
    spot(air,at(.42,.438),h*.26,h*.131,gold(0xffb438,.22+pulse*.11),1,angle);
}
void Stage::swim(){
    if(id!=Pool)return;
    float local=age;
    bool reprise=t>200;
    auto path=[=](float v){
        float g=smooth(-.03,1,v);
        float x=(reprise?.052f:.367f)+(reprise?1.36f:.862f)*(.56*v+.44*g);
        float y=.488+.154*sin(6.19*v+.143)-.105*v;
        return xy(x*2100,y*900);
    };
    auto fish=[&](float k,float h,float phase,float dx,float dy,float alpha){
        float2 p=path(k)+xy(dx,dy),delta=path(k+.002)-path(k-.002);
        float slant=atan2f(delta.y,delta.x);
        koi(p,h,slant,phase,alpha);
        for(int j=0;j<94;j++){
            float q=fractional(local*.63+rnd(j*23+31)),d=.8+rnd(143*j);
            float2 point=path(k-q*.17)+xy(dx,dy)+spin(xy(-h*.64-q*186,h*(.013+.209*q)*signedR(j*77)),slant);
            float r=(1-q)*d*3.5+.49;
            spot(air,point,r,r,colour(0xffca62,alpha*(1-q)*(.53+pulse*.57)),0);
        }
    };
    if(reprise){
        fish(.98*u-.086,285+54*sin(kPi*u),t*6.54,-183,-118,.85*smooth(0,.12,u));
        fish(.92*u+.12,186+34*sin(kPi*u),t*6.54+4.317,30,194,.9*smooth(0,.15,u));
    }
    float k=(reprise?.913f:1.003f)*u;
    float h=reprise?673+153*sinf(u*4.61f):894-426*smooth(0,.88,u);
    fish(k,h,t*5.25+u*2.17,0,0,smooth(0,.114,u));
    for(auto it=lower_bound(keys.begin(),keys.end(),f-168,[](Hit a,int v){return a.f<v;});it!=keys.end()&&it->f<f;it++){
        if(it->q%480||it->v<51)continue;
        float age=(f-it->f)/120.f;
        float2 p=uv(.11+.775*rnd(it->q),.174+.762*rnd(it->q+63));
        float r=29+171*powf(age,.79f);
        spot(air,p,r,r*.364,colour(0xffcc7c,.55*smooth(1.39,0,age)),10,0,.005+.009/(1+age*6));
    }
}

void Stage::performance(){
    if(id==Prologue){
        // A few petals released from the near branch, never fireworks.
        for(int j=0;j<8;j++){
            float w=t-(.433+1.36*j);if(w<0)continue;
            float2 p=uv(.115+.137*rnd(j+1),.106+.16*rnd(j+42));
            p+=xy(82*w+79*sin(w*1.19+j)-79*sin(float(j)),74*w+20*sinf(2.37*w));
            float r=6+rnd(j+3)*7;
            spot(air,p,r*(.12+.88*fabs(sin(3*w))),r,colour(0xc92b26,.846*smooth(9,5.9,w)),4,.73*w,.05,w);
        }
    }
    if(id==Tea){
        for(int j=0;j<3;j++){
            float q=fractional(1.89*t+j*.333f);
            spot(air,uv(.704,.566),sy*(.022+.096*q),sy*(.003+.011*q),colour(0xffc177,.31*(1-q)),10,0,.077);
        }
    }
    if(id==Street){
        // Out of focus silhouettes on a nearer depth plane.
        float k=smooth(.53,1.09,u);
        float2 p=xy(2520-k*2935,930+23*sin(t*8));
        float4 ink=colour(0x241f2b,.405);
        spot(air,p+xy(0,109),326,347,ink,2,.12,.357);
        spot(air,p-xy(26,143),147,177,ink,2,-.12,.34);
        spot(air,p-xy(66,66),192,51,colour(0x75221c,.4),2,-.15,.37);
    }
    if(id==Guard&&t>270){
        // A distant point in the valley answers the last high notes.
        for(int j=0;j<11;j++){
            float h=smooth(282.4f+.488f*j,283.8f+.488f*j,t);
            glow(.157+.133*rnd(j+1),.66+.056*rnd(j+5),13,0xffd18c,h*(.45+pulse));
        }
    }
    if(id==Night){
        float m=smooth(291.11,292.333,t)*smooth(296.17,293.3,t);
        float2 p=uv(.94,.448);
        spot(air,p,46,46,colour(0xffe8b2,m*.76),6);
        spot(air,p,7,7,colour(0xffd378,m*.57),0);
    }
}
