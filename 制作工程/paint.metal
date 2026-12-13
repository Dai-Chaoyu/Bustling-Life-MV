#include "film.h"

constexpr sampler lin(coord::normalized, address::clamp_to_edge, filter::linear);
constexpr sampler ink(coord::normalized, address::clamp_to_zero, filter::linear, mip_filter::linear);
constant float2 size=float2(2100,900);
struct Raster {
    float4 pos [[position]];
    float2 uv;
};
struct Varying {
    float4 pos [[position]];
    float2 uv;
    float4 colour;
    float4 style;
    float2 screen;
};
float hash21(float2 v){
    float3 a=fract(float3(v.xyx)*float3(.1031,.1030,.0973));
    a+=dot(a,a.yzx+33.33f);
    return fract((a.x+a.y)*a.z);
}
float noise(float2 v){
    float2 p=floor(v),f=fract(v);
    f=f*f*(3-2*f);
    return mix(mix(hash21(p),hash21(p+float2(1,0)),f.x),mix(hash21(p+float2(0,1)),hash21(p+1),f.x),f.y);
}
float fbm(float2 p){
    float v=.52*noise(p);p=float2(p.x-p.y,p.x+p.y)*1.6;
    v+=.266*noise(p+5.7);p=float2(p.x-p.y,p.x+p.y)*1.46;
    return v+.142*noise(p+18)+.072*noise(p*2.2);
}
float sq(float v){return v*v;}
float blob(float2 q){return exp2(-dot(q,q));}
float luma(float3 c){return dot(c,float3(.2126,.7152,.0722));}
float ss(float a,float b,float x){return smoothstep(0.f,1.f,saturate((x-a)/(b-a)));}
float mask(float2 p,float x,float y,float w,float h){return blob((p-float2(x,y))/float2(w,h));}
#include "expression.metal"
float3 cubic(texture2d<float> tex,float2 uv){
    // Catmull-Rom reconstruction, 9 bilinear taps, no unsharp fringe.
    float2 res=float2(tex.get_width(),tex.get_height());
    float2 v=uv*res,a=floor(v-.5)+.5,r=v-a;
    float2 w0=r*(-.5+r*(1-.5*r)), w1=1+r*r*(-2.5+1.5*r);
    float2 w2=r*(.5+r*(2-1.5*r)), w3=.5*r*r*(r-1);
    float2 b=w1+w2;
    float2 p=(a-1)/res, q=(a+w2/b)/res, t=(a+2)/res;
    float3 c=tex.sample(lin,p).rgb*(w0.x*w0.y);
    c+=tex.sample(lin,float2(q.x,p.y)).rgb*(b.x*w0.y);
    c+=tex.sample(lin,float2(t.x,p.y)).rgb*(w3.x*w0.y);
    c+=tex.sample(lin,float2(p.x,q.y)).rgb*(w0.x*b.y);
    c+=tex.sample(lin,q).rgb*(b.x*b.y);
    c+=tex.sample(lin,float2(t.x,q.y)).rgb*(w3.x*b.y);
    c+=tex.sample(lin,float2(p.x,t.y)).rgb*(w0.x*w3.y);
    c+=tex.sample(lin,float2(q.x,t.y)).rgb*(b.x*w3.y);
    c+=tex.sample(lin,t).rgb*(w3.x*w3.y);
    return saturate(c);
}
float focusFalloff(int id,float2 p,float u) {
    float x=p.x,y=p.y;
    if(id==Ink)return 2.24*ss(.56,.286,y)*ss(.43,.65,x);
    if(id==Peach) return 3.11*ss(.38,.12,u)*(1-mask(p,.95,.63,.17,.33));
    if(id==Nuts)return 3.7*ss(.68,.211,y)*ss(.19,.71,u);
    if(id==Tea)return 2.28*ss(.43,.132,x)*ss(.08,.738,u);
    if(id==Table)return 2.86*ss(.644,.946,y)*ss(.13,.58,u);
    if(id==Bowl) {
        float chair=ss(.576,.69,x)*ss(.811,.57,y);
        float focus=ss(.28,.851,u);
        return 4.7*mix(chair,ss(.475,.827,y)*(1-chair),focus);
    }
    if(id==Corridor){
        float hall=ss(.48,.61,x)*ss(.61,.371,y);
        return 4.75*mix(hall,ss(.431,.89,y)*(1-hall),ss(.246,.731,u));
    }
    if(id==Reading) {
        float letter=ss(.517,.632,x)*ss(.579,.81,y);
        float eyes=mask(p,.423,.356,.16,.197);
        return 4.51*mix(letter,eyes,ss(.785,.987,u));
    }
    if(id==Paper) {
        float along=dot(p,float2(-.39,.889));
        float aim=mix(.34,-.051,ss(.25,.839,u));
        return 2.64*ss(.241,.676,abs(along-aim));
    }
    if(id==Window)return 2.6*ss(.58,.212,x)*ss(.27,.58,y);
    if(id==Crane){
        float crane=mask(p,.469,.606,.076,.132);
        return 2.92*mix(1-crane,crane,ss(.194,.46,u))*(.27+.73*ss(.812,.427,x));
    }
    if(id==Call)return 3.66*ss(.762,.314,u)*mask(p,.544,.5,.156,.369);
    if(id==Coast){
        float photo=ss(.641,.819,x)*ss(.46,.584,y);
        return 4.05*mix(1-photo,photo,ss(.25,.661,u));
    }
    if(id==Station)return 2.4*(1-.64*ss(.661,.938,u));
    if(id==Tower)return 3.7*ss(.208,.51,abs(x-.5));
    if(id==Sleeping)return 2.68*ss(.031,.745,u)*ss(.648,.445,x);
    return 0;
}
// A small aperture with six paired sectors. No focus search or image displacement.
float3 refocus(texture2d<float> art,float2 p,float3 original,float radius) {
    if(radius<.391)return original;
    float2 step=radius/float2(2100,900);
    float3 v=original;
    constexpr float2 tap[6]={{.91,.084},{.46,.816},{-.395,.802},{.453,-.238},{.009,-.463},{-.372,-.257}};
    for(int i=0;i<6;i++){
        v+=art.sample(lin,p+tap[i]*step).rgb;
        v+=art.sample(lin,p-tap[i]*step).rgb;
    }
    return mix(original,v/13,ss(.39,1.15,radius));
}
vertex Raster fullScreen(uint v [[vertex_id]]){
    float2 q=float2((v<<1)&2,v&2);
    return {float4(q*float2(2,-2)+float2(-1,1),0,1),q};
}
float waterWave(float2 p,float t){
    float a = dot(p,float2(1.8,25.0));
    float b = dot(p,float2(-3.3,47.0));
    float c = dot(p,float2(.9,73.0));
    return .43*sin(a+t*1.3+.7*sin(b*.3))+.25*sin(b-t*2.0)+.15*sin(c+t*2.7)+.17*sin(a*4.7-3.2*t);
}
float vapour(float2 p,float t,float4 o){
    float2 r=(p-o.xy)*float2(2.33333,1)/o.z;
    float h=-r.y;
    if(h<=0||h>1.4||abs(r.x)>.86)return 0;
    float2 q=float2(r.x*3,(r.y+t*.36)*2.8);
    float curl=fbm(q+float2(.13*t,0));
    r.x-=h*(.17*sin(3*h-1.7*t)+.2*sin(5*h+.9*t)+.28)+(.5-curl)*.27;
    float smoke=fbm(float2(8*r.x+3.5*curl,h*3.5-1.2*t)+45);
    float body=exp2(-sq(r.x/(.096+.19*h)));
    return o.w*ss(0,.10,h)*ss(1.22,.22,h)*body*(.14+.93*ss(.30,.73,smoke)+.38*exp2(-sq((smoke-.53)*25)));
}
float moonMist(float2 p,float t){
    float2 q=float2(p.x*7-t*.061,p.y*23+.28*sin(8*p.x+.13*t));
    return ss(.32,.8,fbm(q)+.09*sin(t*.51+17*p.x));
}
float waterArea(int id, float2 p){
    float x=p.x,y=p.y;
    if(id==Pool)return 1;
    if(id==Viaduct)return ss(.84,.87,y);
    if(id==Isle)return ss(.457,.502,y)*ss(.83-.37*(y-.45),.741-.37*(y-.45),x);
    if(id==Coast)return ss(.47,.521,y)*ss(.615,.549,x)*ss(.955-.511*x,.858-.509*x,y);
    if(id==River)return ss(.833+.030*abs(2*x-1),.855+.032*abs(2*x-1),y);
    if(id==Family)return ss(.945,.964,y)*ss(.312,.322,x)*ss(.8,.785,x);
    if(id==Panorama)return ss(.883,.905,y)*ss(.467,.55,x)*ss(.872,.80,x);
    if(id==Bridge||id==EmptyBridge)return ss(.84,.883,y);
    if(id==Prologue||id==Return)return ss(.837,.883,y)*ss(.603,.658,x)*ss(.996,.91,x);
    if(id==City)return ss(.778,.8,y)*ss(.294,.36,x);
    if(id==Night)return ss(.89,.96,y);
    return 0;
}
float occlusion(int id,float2 p,float3 base){
    float x=p.x,y=p.y;
    if(id==River) return ss(.776-.137*abs(2*x-1),.743-.138*abs(2*x-1),y)*ss(.004,.091,x);
    if(id==Family){
        float m=ss(.816,.775,y);
        m*=1-ss(.51,.54,y)*ss(.224,.205,x);
        m*=1-ss(.721,.753,y)*ss(.30,.275,x);
        m*=1-ss(.785,.98,x)*ss(.62,.74,y);
        return m*ss(.22,.095,base.r);
    }
    if(id==Eaves)return ss(.14,.25,x)*ss(.90,.79,x);
    if(id==Panorama)return ss(.669-.067*abs(2*x-1),.645-.075*abs(2*x-1),y);
    if(id==City)return ss(.651,.585,y)*ss(.822,.802,x)*ss(.24,.278,x);
    if(id==Ward)return ss(.736,.671,y)*ss(.69,.61,x)*ss(.046,.095,x);
    return 0;
}
float3 lettering(float3 col,float2 st,float t,texture2d<float> title,texture2d<float> english) {
    float2 q=(st-float2(.5,.356))*size;
    float2 tx=q/(float2(865,288.33)*(1+.0042*(t-6)))+.5;
    float3 cw=title.sample(ink,tx).rgb;
    float2 tw=(st-float2(.5,.586))*size/float2(507,67.34)+.5;
    float en=english.sample(ink,tw).r;
    float age=ss(12.95,10.61,t);
    float readout=tx.x<.353?1.14:(tx.x<.707?2.94:4.36);
    float offset=fract((tx.x+.007)*2.868);
    float trace=fbm(tx*float2(20,13))-.5;
    float show=ss(-.18,.13,(t-readout)*.84-.62*tx.y-.42*offset+.37*trace);
    float gleam=.33*exp2(-sq((tx.x-.5*(t-6.33))/.15));
    float alpha=show*age;
    col=mix(col,float3(.995,.865,.548)*(.85+.15*cw)+float3(1,1,.92)*gleam,saturate(cw.r*alpha*1.09));
    col+=.056*show*cw*age;
    col=mix(col,float3(1,.911,.74),en*ss(5.57,7.35,t)*age);
    return col;
}
fragment half4 background(Raster in [[stage_in]],constant Scene &c[[buffer(0)]],
                         texture2d<float> art[[texture(0)]],texture2d<float> lights[[texture(1)]],
                         texture2d<float> title[[texture(2)]],texture2d<float> english[[texture(3)]]) {
    float2 st=in.uv,p=c.crop.xy+c.crop.zw*st;
    int id=int(c.clock.w+.5);
    float t=c.clock.x,u=c.clock.z,x=p.x,y=p.y;
    float3 base=refocus(art,p,cubic(art,p),focusFalloff(id,p,u));
    float3 col=acting(base,p,id,t*120);
    float warm=ss(.09,.42,col.r-col.b)*ss(.28,.84,col.r);
    float lum=luma(col);
    float candles=.35*sin(2.19*t+x*32)+.22*sin(5.1*t+y*43)+.22*sin(1.18*t-29*y);
    float live=.026*c.music.x+.040*c.music.y+.025*c.sync.x;
    col+=warm*(.038*candles+live)*float3(1,.78,.48);
    col+=warm*float3(.007,.007,.001)*sin(8*t+y*30+x*30);
    col*=c.light.x;
    col*=float3(1+.045*c.light.w,1+.005*c.light.w,1-.043*c.light.w);
    if(id==Prologue||id==Return||id==Panorama||id==River||id==Night){
        // Small pools of light appear in the windows, far to near.
        float cell=hash21(floor(p*float2(93,40)));
        float fade=c.light.y;
        float windows=ss(.59,.78,y)*ss(.21,.08,abs(col.r-col.g)*.1);
        float night=ss(.22,.9,fade);
        if(id==Prologue){
            float awake=ss(.2+4.9*cell,1.7+5.2*cell,t);
            col*=1-.80*(1-awake)*warm;
            col+=float3(.13,.062,.013)*warm*awake*windows*(.5+c.music.x);
        }
        float dim=ss(.72*cell,.23+.72*cell,fade);
        col*=mix(float3(1),float3(.56,.72,.91),night);
        col*=1-.87*dim*warm*windows;
        if(id==Night)col+=float3(.06,.024,.005)*warm*(.88+.32*sin(2*t));
        if(y<.66){
            float haze=ss(.69,.54,y)*ss(.15,.032,base.r);
            float4 fog=float4(.05,.074,.091,.17);
            col+=fog.rgb*haze*moonMist(float2(x,y*.51),t)*fog.w;
        }
    }
    if(id==Ink||id==Nuts||id==Peach||id==Trees||id==Street||id==Girl||id==Gift||id==Lion||id==Drum){
        float d=(x+.16*y)-(1.74*u-.33);
        float pool=.1*exp2(-sq(d/.18));
        col+=float3(1,.696,.29)*pool*(.24+.78*lum);
    }
    if(id==Gift) {
        float glow=mask(p,.50,.446,.204,.34);
        col+=glow*float3(.216,.128,.048)*(.32+.35*c.music.z+.58*c.sync.y+.67*ss(.63,1,u));
    }
    if(id==March||id==Guard||id==Ice||id==Sentry||id==Boots||id==Reading){
        float wind=moonMist(p,t*2.7)*ss(.22,.75,y)*ss(.3,-.08,base.r-base.b);
        col=mix(col,float3(.55,.75,.93),.185*wind);
        if(id==Sentry) {
            float dx=.614-x;
            float breath=vapour(float2(.63+(.444-y-.69*dx)*.485,.50-dx*1.96),t*1.74,float4(.63,.50,.313,.212));
            col+=breath*float3(.75,.85,1)*ss(.61,.581,x)*(.54+.46*sin(2.6*t));
        }
    }
    if(id==Tea) {
        float px=.692+.063*sq(y-.49);
        float steam=ss(.53,.47,y)*ss(.28,.35,y);
        col+=mask(p,px,y,.015,.04)*steam*(.09+.069*sin(210*y-27*t))*float3(1,.81,.51);
    }
    for(int i=0;i<3;i++){
        float4 o=c.steam[i];if(o.z<=0)break;
        float mist=vapour(p,t+7.77*i,o);
        col=mix(col,float3(1,.879,.72),mist);
    }
    float2 wp=p*float2(14,8);
    float wa=waterArea(id,p);
    if(wa>.001){
        float a=waterWave(wp,t),b=waterWave(wp*2.3+.13,t*.84);
        float N=a+.48*b;
        // The ripples only change the reflected radiance of the water.
        float surface=mix(.16,.76,ss(-.26,.8,N));
        float glints=ss(.64,1.04,N)*ss(.21,.48,lum+warm*.4);
        col+=wa*(float3(.036,.077,.101)*(surface-.34)+float3(.33,.198,.083)*glints);
        if(id==Isle||id==Coast){
            float my=ss(.48,.79,y), foam=ss(.48,.86,N+.42*base.g);
            col+=float3(.094,.185,.226)*wa*my*foam*(1.12+1.91*lum);
            col+=float3(.32,.168,.034)*wa*ss(.52,.73,N)*mask(p,id==Isle?.182:.107,.573,.012,.11);
        }
        if(id==Pool){
            float2 d=(p-float2(.074,.902))*float2(2.333,1);
            float r=length(d*float2(1,2.59));
            float ripple=fract((r*.9-t*.08)*3);
            col+=.154*float3(1,.72,.43)*exp2(-sq((ripple-.23)/.018))*ss(.82,.09,r);
        }
        if(id==River||id==Panorama||id==City||id==Family){
            float2 ref=float2(st.x+.027*b+.013*a,1-(y-(id==River?.83:.87))*4.84+.12*N);
            float3 refl=lights.sample(ink,ref).rgb;
            refl+=lights.sample(ink,ref+float2(.008*a,.060)).rgb*.63;
            refl+=lights.sample(ink,ref+float2(.014*b,-.047)).rgb*.54;
            col+=wa*surface*float3(.65,.58,.52)*min(refl,float3(1.5));
        }
    }
    float3 fire=lights.sample(lin,st).rgb;
    if(id==River||id==Panorama||id==Family||id==City||id==Eaves||id==Ward){
        float sky=occlusion(id,p,base);
        float haze=1+.29*(fbm(p*float2(23,11)+float2(-t*.28,0))-.5);
        col+=fire*sky*haze;
        col+=float3(.018,.006,0)*c.light.z*sky;
        float rim=ss(.12,.34,base.b)*(1-.6*warm);
        col+=c.light.z*float3(.321,.176,.064)*(.24+rim*.72)*(1-sky*.44);
        col+=min(float3(1),fire)*.047*(1-sky);
    }else if(id==Eye) {
        float iris=min(length((p-float2(.301,.556))*float2(26.3,12.4)),length((p-float2(.662,.564))*float2(26.1,12.4)));
        col+=1.15*fire*ss(1.12,.81,iris);
        col+=c.light.z*float3(.087,.046,.016)*(.74+.31*lum);
    }else col+=fire;
    if(id==Prologue)col=lettering(col,st,t,title,english);
    return half4(half3(col),1);
}

vertex Varying spriteVertex(const device Particle* sprites [[buffer(0)]],uint i[[instance_id]],uint v[[vertex_id]]){
    Particle p=sprites[i];
    float2 u=float2(float(v%2),float(v/2))*2-1;
    float cs=cos(p.kind.x),sn=sin(p.kind.x);
    float2 xy=p.box.xy+float2x2(cs,sn,-sn,cs)*(u*p.box.zw);
    return {float4(xy/size*float2(2,-2)+float2(-1,1),0,1),u,p.colour,p.kind,xy/size};
}
fragment half4 spriteFragment(Varying in [[stage_in]]) {
    float2 q=in.uv;
    int style=int(in.style.y+.5);float soft=in.style.z,seed=in.style.w;
    float3 rgb=in.colour.rgb;
    float r=dot(q,q),a=in.colour.a;
    if(style==0){ // luminous point / glowing trail
        float x=exp2(-6*r);return half4(half3(rgb*(x-.015625)*a*ss(1,.90,r)),0);
    }
    if(style==1){ // fog and bloom
        return half4(half3(rgb*sq(saturate(1-r))*a),0);
    }
    if(style==2){ // snow at different focal distances
        a*=ss(1,.72-soft*.95,sqrt(r));
        rgb*=1-.13*q.y;
    }
    if(style==3){ // airborne strips of paper
        float h=abs(q.x+.12*q.y*q.y*seed);
        a*=ss(.95,.78,h)*ss(.98,.84,abs(q.y));
        rgb*=.84+.23*abs(q.x)+.18*sin(3*q.y+seed);
    }
    if(style==4){ // petal
        q.x+=.29*q.y*q.y;q.x*=.9+.26*q.y;
        float edge=sqrt(dot(q,q))+.20*ss(.28,.92,-q.y)*exp2(-sq(6*q.x));
        a*=ss(.91,.82-soft,edge);
        rgb+=float3(.20,.145,.091)*(.6-.48*q.x+.29*sin(seed+q.y*3.5));
    }
    if(style==5){ // soft defocused lamps
        a*=ss(.98,.35-soft,r)*(.48+.31*r+.38*ss(.50,.78,r));
        return half4(half3(rgb*a),0);
    }
    if(style==6){ // four-point glints
        float sz=1.6*exp2(-58*r)+.65*exp2(-4*r-1000*min(sq(q.x),sq(q.y)));
        return half4(half3(rgb*sz*a),0);
    }
    if(style==7){ // reflected glints
        float z=ss(.98,.26,abs(q.y+.06*sin(11*q.x+seed)))*ss(.96,.21,abs(q.x));
        return half4(half3(rgb*z*a),0);
    }
    if(style==8){ // blowing clouds
        float smoke=fbm(float2(q.x*2.1,q.y*1.7)+seed);
        a*=sq(saturate(1-r))*(.3+smoke);
    }
    if(style==9){ // granular ink fleck
        float grain=hash21(floor(44*q));
        a*=ss(1,.45,r)*(.55+.53*grain);
    }
    if(style==12){
        float length=(1-q.x)*.5;
        float width=.036+.64*length;
        float spread=saturate(abs(q.y)/width);
        float haze=fbm(float2(q.x*2.1+seed,q.y*4+seed));
        float ray=(.29*ss(1,.73,spread)+.71*exp2(-5*spread*spread))*ss(.99,.29,length)*ss(0,.03,length);
        return half4(half3(rgb*a*ray*(.54+.84*haze)),0);
    }
    if(style==11){ // Soft incandescent cylinder joining two moments of a falling spark.
        float shape=ss(1,.48,abs(q.x))*exp2(-4.6*q.y*q.y);
        return half4(half3(rgb*shape*a),0);
    }
    if(style==10){ // ellipse of a stray droplet
        a*=exp2(-sq((sqrt(r)-.83)/soft))*(.33+.66*abs(q.y));
        return half4(half3(rgb*a),0);
    }
    a=saturate(a);
    return half4(half3(rgb*a),half(a));
}
vertex Varying meshVertex(const device InkPoint *mesh [[buffer(0)]],uint v [[vertex_id]]){
    InkPoint p=mesh[v];
    return {float4(p.xyuv.xy/size*float2(2,-2)+float2(-1,1),0,1),p.xyuv.zw,p.colour,p.style,p.xyuv.xy/size};
}
fragment half4 meshFragment(Varying i [[stage_in]],constant Scene &c [[buffer(0)]],
    texture2d<float> sheet [[texture(4)]],texture2d<float> art [[texture(0)]],texture2d<float> farcel [[texture(5)]]){
    float2 q=i.uv;
    int type=int(i.style.x+.5);
    float3 rgb=i.colour.rgb;
    float alpha=i.colour.a;
    int id=int(c.clock.w+.5);
    if(id==EmptyBridge) {
        // Carved stone balustrade. Runners pass behind the uprights.
        float2 p=c.crop.xy+i.screen*c.crop.zw;
        float x=p.x*1320, y=p.y*567;
        constexpr float2 posts[]={{139,351},{300,316},{410,300},{519,286},{647,278},{785,279},{917,289},{1036,308},{1146,332},{1232,354}};
        float rail=295.3+.000252*sq(x-680);
        float cover=ss(rail-.9,rail+.5,y);
        if(y>306 && y<rail+23){
            float3 albedo=art.sample(lin,p).rgb;
            float gap=ss(rail+12,rail+17,y)*ss(rail+23,rail+19,y)*ss(.29,.49,albedo.b-albedo.r);
            cover*=1-.93*gap;
        }
        for(int j=0;j<10;j++){
            float a=x-posts[j].x,b=y-posts[j].y;
            float wall=ss(10.2,8.9,abs(a))*ss(10,12,b);
            cover=max(cover,max(wall,ss(10.7,9.4,length(float2(a,b-10)))));
        }
        alpha*=1-cover;
        rgb*=.94+.15*hash21(floor(i.screen*size*.83));
    }
    if(type==1){ // lantern paper, bamboo ribs and gold plum blossom
        float y=q.y,x=q.x;
        float d=length(float2(x,y));
        float rib=8*asin(clamp(x,-1.f,1.f))+.45*sin(i.style.y);
        float tissue=noise(q*float2(38,28))-.5;
        float light=ss(1.04,.14,d+.075*sin(y*5+i.style.y)+.10*tissue);
        rgb=mix(float3(.49,.035,.028),float3(.944,.233,.062),.83*(1-abs(x)*.61));
        rgb+=light*float3(.20,.27,.12)*i.style.z+float3(1,.56,.17)*.345*mask(q,0,.47,.47,.38);
        rgb*=.982+.036*cos(2*rib)+.12*tissue-.24*ss(.939,1,abs(sin(rib)));
        rgb+=float3(.60,.49,.16)*ss(.858,.88,abs(y));
        if(i.style.w>0){
            float2 petal=q-float2(.27,-.12);
            float f=.232+.034*cos(5*atan2(petal.y,petal.x)+.2);
            float gold=ss(f+.01,f-.01,length(petal))*ss(.04,.075,length(petal));
            rgb=mix(rgb,float3(1,.759,.34)+tissue*.27,.68*gold);
        }
    }
    if(type==2){ // scales on the articulated koi
        float2 grid=q*float2(9.,3.6);
        grid.x+=.5*fmod(floor(grid.y),2.f);
        float2 local=fract(grid)-.5;
        float arch=local.x-.24+1.52*sq(local.y);
        float rim=exp2(-sq(arch*13));
        float stipple=noise(q*float2(120,84))-.5;
        float use=ss(.18,.34,q.x)*ss(1,.85,q.x)*ss(.97,.77,abs(q.y));
        float mixGold=saturate(.20-.38*local.x+.28*q.y+.34*stipple+rim*.69);
        rgb=mix(rgb,float3(1.1,.854,.41),use*mixGold);
        rgb+=stipple*.11;
    }
    if(type==3){ // translucent fins
        float stripe=abs(sin(29*q.y+1.5*sin(4*q.x+q.y)));
        rgb+=float3(.24,.27,.15)*(.16+.84*ss(.914,1,stripe));
        alpha*=.89+.093*stripe;
    }
    if(type==4){ // cloth
        rgb*=.956+.077*noise(q*33)+.046*sin(q.y*36+q.x*5);
    }
    if(type==9){ // Knitted scarf, broken stitches catching amber light
        float fibres=noise(q*float2(143,23));
        float fold=sin(5*q.y-.66*sin(3.1*q.x+i.style.y));
        float hem=exp2(-sq(145*(q.x-.925)))+.42*exp2(-sq(194*(q.x-.894)));
        float wool=.1*abs(sin(85*q.y+2.2*sin(311*q.x)));
        rgb*=.8+.26*fold+.232*fibres+wool+.054*sin(2*q.y+q.x*14);
        rgb+=float3(.33,.152,.06)*hem*(.52+.48*fibres);
        rgb+=float3(.18,.058,.017)*ss(.868,1,abs(q.y))*(.56+fibres);
    }
    if(type==5){ // footsteps, soft edges
        alpha*=ss(1.f,.3f,abs(q.y))*ss(1.f,.56f,abs(q.x));
    }
    if(type==6){ // fine brush
        alpha*=ss(1.f,.67f,abs(q.y));
    }
    if(type==7 || type==8){
        float4 cel=type==7 ? sheet.sample(ink,q):farcel.sample(ink,q);
        if(id==EmptyBridge){
            int child=int(i.style.y+.5);
            float wool=q.x<.463?ss(.492,.574,q.y):float(q.x<.68);
            if(child==3){
                float k=ss(.008,.052,cel.b-cel.r);
                cel.rgb=mix(cel.rgb,cel.b*float3(1.72,.437,.294),k*wool);
            }
            if(child==5) {
                float k=ss(.032,.135,cel.r-cel.b);
                cel.rgb=mix(cel.rgb,cel.r*float3(.286,.632,.627),k*wool);
            }
        }
        rgb*=cel.rgb;
        if(id==Bowl&&type==8) {
            float2 p=c.crop.xy+i.screen*c.crop.zw;
            float x=(p.x-.5184)/.0587;
            float rim=.603+.017*sqrt(saturate(1-x*x));
            alpha*=1.-ss(rim-.002,rim+.0004,p.y);
            rgb*=1.-ss(.574,.622,p.y)*float3(.19,.254,.28);
            float defocus=ss(.51,.91,c.clock.z)*ss(.541,.64,p.y);
            if(defocus>.01){
                float4 soft=farcel.sample(ink,q+float2(.014,.017))+farcel.sample(ink,q-float2(.014,.017));
                rgb=mix(rgb,soft.rgb*.5*i.colour.rgb,defocus*.184);
            }
        }
        if(id==Nuts){
            float2 p=c.crop.xy+i.screen*c.crop.zw;
            float lip=.632-.045*cos(28*p.x+.2)-.016*sin(54*p.x);
            alpha*=ss(lip+.012,lip-.012,p.y);
            rgb*=.61+.39*ss(lip,lip-.174,p.y);
        }
        if(id==Corridor){
            float2 p=c.crop.xy+i.screen*c.crop.zw;
            float y0=.454+.461*sq((p.x-.684)*2.47);
            float front=ss(.595,.65,p.x)*ss(.835,.804,p.x)*ss(y0,y0+.01,p.y);
            alpha*=1-front;
            float blur=ss(.342,.037,c.clock.z);
            if(blur>.002){
                float4 soft=sheet.sample(ink,q+float2(.007,.011))+sheet.sample(ink,q-float2(.007,.011));
                rgb=mix(rgb,soft.rgb*.5*i.colour.rgb,blur*.31);
            }
        }
        if(id==Station&&type==7)rgb*=float3(.757,.703,.706)+.228*ss(.42,.87,cel.r);
        if(id==Viaduct&&type==7)rgb*=float3(.858,.842,.905)+.31*ss(.37,.88,cel.r);
        alpha*=cel.a;
    }
    return half4(half3(rgb*alpha),half(alpha));
}
float3 develop(texture2d<float,access::read> a,texture2d<float,access::read> b,uint2 ij,constant Mix &param) {
    float2 st=(float2(ij)+.5)/float2(a.get_width(),a.get_height());
    float3 rgb=a.read(ij).rgb;
    float mixAmt=param.f.x;
    if(mixAmt>0){
        int wipe=int(param.f.w);
        if(wipe==1){
            float r=dot(st,float2(.84,.16))+.17*(fbm(st*float2(13,7))-.5)+.037*(noise(st*53)-.5);
            mixAmt=ss(-.24,.24,mixAmt*1.72-.34-r);
        }
        if(wipe==2){
            float r=length((st-float2(.5,.53))*float2(1.89,1))+.21*(fbm(st*10)-.5);
            mixAmt=ss(-.28,.27,mixAmt*1.85-.33-r);
        }
        float3 next=b.read(ij).rgb;
        rgb=mix(rgb,next,mixAmt)+abs(next-rgb)*mixAmt*(1-mixAmt)*.109;
    }
    // Gentle shoulder: keep the coloured edges of gold and scarlet sparks.
    float3 excess=max(rgb-.855,0.f);
    rgb=min(rgb,.855f)+.145*excess/(.145+excess);
    float2 edge=(st-.5)*float2(1.40,1.36);
    rgb*=1-.129*sq(dot(edge,edge));
    float grain=hash21(float2(ij))-.5;
    float speck=hash21(float2(ij)+floor(param.f.z*12)*float2(.97,2.72))-.5;
    rgb+=.014*grain+.0033*speck;
    return saturate(rgb*param.f.y);
}
kernel void toRGB(texture2d<float,access::read> a[[texture(0)]],texture2d<float,access::read> b[[texture(1)]],
                  constant Mix &param[[buffer(0)]],device uchar4* out[[buffer(1)]],uint2 k[[thread_position_in_grid]]){
    for(uint i=0;i<4;i++){
        uint2 p=k*2+uint2(i&1,i/2);
        float3 c=develop(a,b,p,param);
        out[p.y*a.get_width()+p.x]=uchar4(uchar3(c*255+.5),255);
    }
}
kernel void toP010(texture2d<float,access::read> a[[texture(0)]],texture2d<float,access::read> b[[texture(1)]],
                   constant Mix &param[[buffer(0)]],device ushort* out[[buffer(1)]],uint2 k[[thread_position_in_grid]]){
    uint W=a.get_width();
    float3 av=0;
    for(uint i=0;i<4;i++){
        uint2 p=k*2+uint2(i&1,i/2);
        float3 c=develop(a,b,p,param);
        av+=c*.25;
        out[p.y*W+p.x]=ushort(64.5+876*luma(c))<<6;
    }
    float yy=luma(av);
    uint loc=W*(a.get_height()+k.y)+2*k.x;
    out[loc]=ushort(512.5+896*(av.b-yy)/1.8556)<<6;
    out[loc+1]=ushort(512.5+896*(av.r-yy)/1.5748)<<6;
}
