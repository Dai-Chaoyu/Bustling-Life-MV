// The scoop leads the fast treble figure. The next three attacks throw
// chestnuts over the iron rim, each with a different spin and depth.
void Stage::feast(){
    if(id==Nuts){
        struct Toss {int launch,land,index; float x0,x1,rise,w,spin;};
        const Toss arc[]={
            {4512,4655,2,.791,.479,.507,192,-3.82},
            {4532,4648,0,.698,.314,.412,146,2.85},
            {4575,4693,1,.817,.535,.362,187,-2.2},
            {4693,4802,0,.749,.463,.481,148,3.49},
            {4708,4854,1,.807,.34,.559,219,-4.12},
            {4736,4836,2,.773,.581,.34,141,-2.19}
        };
        const float4 windows[]={{.022,.34,.287,.704},{.301,.266,.654,.729},{.664,.266,.985,.713}};
        for(auto a:arc){
            if(f<a.launch||f>a.land)continue;
            float s=(f-a.launch)/float(a.land-a.launch);
            float x=mix1(a.x0,a.x1,s),y=.827-4*s*(1-s)*a.rise;
            auto b=windows[a.index];
            float w=a.w*z*(1+.073*sinf(kPi*s));
            float ratio=(b.w-b.y)/((b.z-b.x)*1.5);
            float turn=a.spin*s;
            float3 shade=rgb(0xffdfbe)*(.939f+.182f*cosf(turn+1.01f));
            cel("nutcel",uv(x,y),xy(.5,.5),xy(w,w*ratio),turn+.35,b,rgba(shade),.71*sinf(7*s+a.index),.31*cos(7*s));
        }
    }
    if(id!=Bowl)return;
    // The child's wrist rotates, the dumpling rolls to the lip of the spoon
    // and is free for the last fifteen frames before it settles in the bowl.
    float reach=smooth(12177,12308,f),tip=smooth(12292,12363,f),back=smooth(12380,12557,f);
    float roll=sqr(sat((f-12327)/32.f));
    float angle=-.089+.12*reach+.61*tip-.762*smooth(12370,12451,f);
    float2 cup=uv(.449-.573*(1-reach)-.598*back,
            .393+.027*tip-.104*sin(kPi*reach)-.19*sin(kPi*back)-.082*back);
    float w=655*z;
    float4 dye=colour(0xf8e7d9);
    cel("spooncel",cup,xy(.832,.593),xy(w,w*.4),angle,{0,0,1,1},dye);
    // Cable knit sleeve from wrist to elbow, with a continuous seam at the cuff.
    float2 edge=cup+spin(xy(-.832,-.01)*w,angle);
    for(int i=0;i<5;i++){
        float step=w*.209;
        float2 base=edge+spin(xy(-step*i,0),angle);
        float tint=1-.022*i;
        cel("spooncel",base,xy(1,.568),xy(step,w*.4),angle,
            i%2?float4{0,0,.153,1}:float4{.153,0,0,1},rgba(dye.xyz*tint));
    }
    float2 food=cup+spin(xy(.168*roll,-.005-.033*roll)*w,angle);
    float tilt=angle+.084*roll-.065;
    if(f>=12359){
        float fall=sat((f-12359)/15.f),settle=max(0,f-12374)/120.f;
        float2 touch=uv(.449,.42)+spin(xy(.168,-.038)*w,.636);
        float2 land=uv(.5187,.652-.006*bell((settle-.048)/.034));
        food=touch+(land-touch)*xy(1-sqr(1-fall),fall*fall*.75+.25*fall);
        tilt=.659-.691*smooth(0,1,fall)-.11*sin(29*settle)*exp(-15*settle);
    }
    float body=177*z;
    cel("dumplingcel",food,xy(.5,.836),xy(body,body*2/3),tilt,{0,0,1,1},colour(0xf3dcc4));
    float2 plume=c.crop.xy+food/xy(2100,900)*c.crop.zw;
    c.steam[1]={plume.x,plume.y-.059f,.289f,float(.22+.219*smooth(12374,12480,f))};
}
