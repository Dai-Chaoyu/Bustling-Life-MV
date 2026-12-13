void Stage::lantern(float2 p,float r,float angle,float phase,bool pattern){
    auto at=[=](float x,float y){return p+spin(xy(x,y)*r,angle);};
    float flicker=1+.079*sinf(3.4*t+phase)+.07*pulse+.053*sinf(t*1.7+phase);
    spot(light,p,r*1.92,r*1.89,colour(0xff4212,.215*flicker),1);
    spot(light,p,r*1.38,r*1.46,colour(0xff7f22,.294*flicker),0);
    float4 silk={1,phase,flicker,pattern?1.f:0.f};
    const int n=r>62?32:18;
    for(int i=0;i<n;i++){
        float x=i*2.f/n-1,x1=(i+1)*2.f/n-1;
        auto side=[](float xx){return .886f*sqrtf(max(.0f,1-xx*xx));};
        float y=side(x),y1=side(x1);
        strip(at(x,-y),at(x,y),at(x1,-y1),at(x1,y1),colour(0xffffff),colour(0xffffff),x,x1,silk);
    }
    int brass=0xb77732;
    for(int side:{-1,1}){
        float sign=side;
        oval(at(0,sign*.863),r*.32,r*.076,colour(0x791f0d),angle);
        line(at(-.262,sign*.904),at(.264,sign*.904),.125*r,.133*r,colour(0x8e451b),colour(0xfbc664),0);
        oval(at(0,sign*.951),.265*r,.043*r,colour(brass),angle);
        arc(at(-.302,sign*.837),at(.007,sign*.884),at(.30,sign*.837),r*.019,r*.011,colour(0xfcd16e));
    }
    for(int i=0;i<12;i++){
        float x=.493*(i/11.f-.5);
        line(at(x,.974),at(.91*x,1.084+.057*sinf(i*5)),max(.61f,r*.018f),r*.01,colour(i%3?0xe9a236:0xffde85));
    }
    float sw=.22*sinf(2.38*t+phase)+.16*sinf(1.09*t+phase);
    line(at(0,.919),at(.04*sw,1.14),r*.045,r*.025,colour(0xe17027));
    oval(at(.04*sw,1.144),r*.086,r*.084,colour(0xffb532));
    oval(at(.04*sw-.031,1.12),r*.028,r*.027,colour(0xffeb99));
    int pieces=r>60?17:8;
    for(int i=0;i<pieces;i++){
        float dx=(i/(pieces-1.f)-.5),h=1.88+.131*signedR(i+68);
        float x=.39*dx+sw+.028*sinf(t*3.6+phase+i);
        arc(at(sw*.04+dx*.079,1.21),at(sw*.10+dx*.269,1.58),at(x,h),
            r*.047,r*.011,colour(i%3?0xc0301b:0xf76427),8);
    }
    spot(air,at(0,.31),r*.66,r*.688,colour(0xffb02e,.186*flicker),1);
}
void Stage::festival(){
    if(id==Lamps){
        // The near ropes overtake the roofs. Each pendant has a separate bob and fringe.
        for(int j=0;j<3;j++){
            float r0=j==0?17:(j==1?46:101);
            float pan=-(u-.5f)*(j==0?95:(j==1?253:569));
            float y0=j==0?609:(j==1?438:239);
            auto rope=[&](float f){
                float x=f/2100.f;
                return xy(f+pan,y0+168*4*x*(1-x)-361*x+23*cos(t*.72+j*1.2)*x);
            };
            for(int i=-9;i<48;i++)line(rope(55*i),rope(55*i+56),j+1.82,j+1.82,colour(0x34232a));
            float x=-319;
            for(int i=0;i<70&&x<2609;i++){
                float r=r0*(.54+1.057*max(0.f,x/2100.f));
                float ph=1.335*j+.71*i;
                float2 joint=rope(x);float ga=.064*sin(2*t+ph)+.091*cos(.984*t+ph*.222);
                float2 centre=joint+spin(xy(0,1.36*r),ga);
                line(joint,centre,max(.93f,r*.031f),r*.019,colour(0x421d20));
                if(centre.x+r>0&&centre.x-r<2100)lantern(centre,r,ga,ph,j==2);
                x+=r*(3.12f-.23f*j);
            }
        }
        for(int j=0;j<13;j++){
            float2 p=xy(1834-179*age+abs(j-6)*64,633-11*age+(j-6)*16+11*sin(1.83*t+j*.2));
            float h=10.3*sin(9*t+.8*j);
            for(int side:{-1,1})arc(p,p+xy(side*6,-8),p+xy(side*16,-h),2.36,.19,colour(0x283045,.92),5);
        }
    }
    if(id==Pinwheel){
        float2 p=uv(.8594,.589);float r=sy*.193;
        float a=2.171*t-.83*sin(t*2.46)+.44*sin(t*1.75)+.94*age*age;
        int colourset[]={0xc52521,0xf9a12b,0xfacf46,0x22958a,0xe85530,0xfaad2f};
        for(int i=0;i<6;i++){
            float w=a+tau*i/6;
            float2 tip=p+dir(w)*r;
            float2 axis=p+dir(w+.722f)*r*.608f;
            float4 c0=colour(colourset[i]),c1=paint(c0,colour(0xfff2ad),.54);
            float2 last=p,last2=p;
            for(int j=1;j<=12;j++){
                float q=j/12.f;
                float2 b=curve(p,axis,tip,q);
                float2 e=curve(p,p+dir(w-.27)*r*.54f,tip,q);
                strip(last,last2,b,e,paint(c0,c1,q-.083f),paint(c0,c1,q),q-.083f,q,{4,0,0,0});
                line(last,b,1.74,1.4,colour(0xffeca4,.69));
                last=b;last2=e;
            }
            tri(p,p+dir(w-.32f)*r*.497f,p+dir(w+.24f)*r*.30f,paint(c0,colour(0x701b20),.335));
        }
        oval(p,r*.135,r*.131,colour(0x76221a));oval(p,r*.094,r*.091,colour(0xffbe48));
        oval(p-r*.03f,r*.038,r*.032,colour(0xfff9cd));
    }
    if(id==Drum){
        for(int hand:{0,1}){
            float fall=.0,dt=100;
            // Musical eighths alternate. Each impact is assigned to a MIDI attack.
            for(const Hit& k:keys){
                if(k.f<f-84||k.f>f+54||k.q%240||((k.q/240)%2)!=hand)continue;
                float v=(f-k.f)/120.f;
                float reach=smooth(-.184,0,v)*smooth(.213,.005,v);
                fall=max(fall,reach);
                if(v>=0)dt=min(dt,v);
            }
            float x=hand?.661f:.337f,y=hand?.584f:.554f;
            float2 contact=uv(x,y),p=contact-xy(0,(1-fall)*sy*(hand?.47:.438)+sy*.029);
            float2 back=p+xy((hand?1:-1)*1.06*sy,-sy*(.266+.377*fall));
            float r=sy*.034;
            spot(light,contact,188,26,colour(0x70390f,.163*fall),1);
            line(back,p,3.4*r,1.72*r,colour(0x702118),colour(0xf7b35a),0);
            line(back-xy(0,r*.38),p-xy(0,r*.48),r*.19,r*.15,colour(0xfec579),colour(0xffdf94));
            line(back+xy(0,r*.67),p+xy(0,r*.62),r*.59,r*.448,colour(0x701b11,.83),colour(0xc36a2c));
            oval(p,r*.97,r,colour(0xdf8842));oval(p-xy(.12*r,.176*r),r*.76,r*.727,colour(0xffc175));
            if(dt<.38){
                for(int i=0;i<99;i++){
                    float amp=dt*(1.01-.3*rnd(i+925));
                    float2 pos=contact+xy(amp*694*signedR(731*i+hand),amp*sy*(amp*1.84-.691*rnd(i+31)));
                    spot(air,pos,1.46+1.79*rnd(49*i),2.92,colour(0xffdb89,.93*smooth(.34,.07,dt)),2,.542,.22);
                }
            }
        }
    }
    if(id==Tower){
        float2 p=uv(.4998,.4693);float r=.333*sy;
        float left=(f-25810)/120.f;
        for(int i=0;i<3;i++){
            float a=-kPi*.5f+left*tau/(i==0?43200.f:(i==1?3600.f:60.f));
            float2 d=dir(a);
            float h=i==0?.515:(i==1?.8:.936),w=r*(i==0?.058:(i==1?.033:.016));
            float2 A=p-d*r*.129f,B=p+d*(r*h);
            line(A+xy(2,4),B+xy(2,4),w*1.17,w*.82,colour(0x6b3916,.57));
            line(A,B,w,w*.65,i==2?colour(0xb5170a):colour(0x3e2519));
            if(i<2){
                float2 m=p+d*(r*h*.83);
                tri(B,m+spin(d,kPi*.5)*w,m-spin(d,kPi*.5)*w,colour(0x44261a));
            }
        }
        oval(p,.071*r,.071*r,colour(0x6a3a17));oval(p,.053*r,.053*r,colour(0xe7a444));
        oval(p-xy(4,6),.018*r,.018*r,colour(0xffedb6));
    }
    // An out-of-focus swaying lantern passes the camera at the entrance to the market.
    if(id==Street){
        float k=.36;
        float2 base=xy(195-755*smooth(.0,k,u),151+31*sin(t));
        if(u<k){
            spot(air,base,219,381,colour(0xb81e17,.535),2,.19,.887);
            spot(air,base,220,315,colour(0xfc9a3b,.60),1,.12);
        }
    }
}
