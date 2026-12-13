// Cues are in quarter notes, measured from the start of the supplied MIDI.
// The onsets are evaluated on the WAV timebase. Radius is in stage units.
enum Bloom { Peony, Willow, Halo, Brocade, Fan, Dahlia, Frost };
struct Cue {float q,x,y,r;Bloom style;int tint;float duration=.84;};
const int lemon=0xffac34, jade=0x36f8d3, whitegold=0xffc360, plum=0xff2539,
    tangerine=0xff470a, violet=0xbc72ff, silk=0xff8917, silverblue=0xa6dbff;
const vector<Cue> show={
    {466,.555,.367,276,Peony,whitegold,.89},
    {468,.29,.452,164,Dahlia,plum},{469,.749,.353,224,Brocade,silk},
    {471,.47,.222,145,Halo,jade},{472,.352,.292,273,Willow,whitegold},
    {474,.63,.333,285,Peony,plum},{475,.201,.448,118,Frost,lemon},
    {476,.757,.302,222,Dahlia,jade},{477,.624,.218,145,Halo,lemon},
    {479,.471,.323,262,Brocade,silk},{480,.587,.354,314,Willow,whitegold},
    {482,.81,.396,175,Peony,plum},{484,.341,.288,209,Halo,jade},
    {484.5,.698,.251,265,Brocade,lemon},{486,.464,.478,150,Frost,tangerine},
    {488,.604,.312,351,Dahlia,plum},{489,.397,.353,133,Peony,whitegold},
    {490,.739,.391,211,Peony,violet},{492,.453,.407,320,Willow,silk},
    {494,.654,.211,221,Halo,jade},{496,.602,.42,363,Peony,whitegold},
    {498,.30,.603,150,Peony,plum},{499,.702,.551,184,Halo,lemon},
    {500,.424,.341,312,Brocade,tangerine},{502,.521,.282,428,Willow,whitegold},
    {504,.493,.41,371,Dahlia,plum},{506,.521,.34,234,Peony,whitegold},
    {508,.412,.257,201,Halo,jade},{510,.567,.462,227,Frost,lemon},
    {512,.573,.302,277,Willow,lemon},{514,.317,.382,178,Peony,plum},
    {516,.69,.276,183,Dahlia,tangerine},{518,.456,.373,259,Halo,jade},
    {520,.31,.345,189,Fan,silk},{520,.627,.335,192,Fan,silk},
    {522,.46,.231,245,Peony,whitegold},{523,.597,.324,155,Dahlia,plum},
    {524,.37,.358,244,Brocade,plum},{526,.515,.239,204,Halo,jade},
    {527,.216,.372,136,Peony,lemon},{528,.336,.263,305,Willow,whitegold},
    {531,.515,.417,189,Peony,plum},{532,.506,.21,238,Frost,jade},
    {532.5,.248,.301,235,Brocade,tangerine},{533,.742,.273,236,Brocade,tangerine},
    {534,.555,.255,192,Dahlia,violet},{536,.40,.24,285,Willow,whitegold},
    {538,.641,.315,286,Peony,plum},{540,.267,.456,134,Halo,lemon},
    {540.5,.764,.417,142,Halo,lemon},{542,.548,.36,284,Willow,silk},
    {550,.64,.328,175,Peony,whitegold},{554,.43,.352,137,Halo,jade},
    {555.5,.435,.345,200,Dahlia,plum},{556,.618,.311,296,Brocade,whitegold},
    {558,.806,.326,153,Peony,lemon},{559,.344,.272,214,Frost,jade},
    {560,.704,.323,253,Halo,plum},{561,.55,.267,222,Dahlia,silk},
    {562,.68,.457,145,Brocade,lemon},{563,.377,.459,156,Brocade,whitegold},
    {564,.59,.382,382,Willow,whitegold},{566,.339,.327,201,Peony,tangerine},
    {567,.793,.246,193,Peony,plum},{568,.483,.325,201,Peony,jade},
    {569,.235,.289,196,Halo,plum},{570,.749,.327,244,Brocade,lemon},
    {571,.486,.229,196,Dahlia,silverblue},{572,.349,.29,286,Willow,silk},
    {572,.662,.286,283,Willow,silk},{574,.517,.359,211,Peony,plum},
    {575,.144,.33,153,Peony,violet},{575,.834,.363,161,Peony,violet},
    {576,.479,.176,224,Brocade,jade},{578,.276,.241,248,Dahlia,plum},
    {578,.70,.251,257,Dahlia,plum},{580,.502,.305,326,Willow,lemon},
    {581,.164,.286,183,Frost,silk},{581,.826,.257,177,Frost,silk},
    {582,.35,.277,220,Brocade,tangerine},{582,.68,.23,217,Brocade,tangerine},
    {583,.49,.216,242,Halo,jade},{584,.28,.30,243,Peony,whitegold},
    {584,.725,.31,242,Peony,whitegold},{584.5,.523,.295,354,Willow,whitegold,.91}
};
void Stage::salute(){
    constexpr int launch=25810;
    if(f<launch||f>32965)return;
    if(id==Pool){
        for(int i=0;i<247;i++){
            int k=191*i+31;
            float a=fractional(rnd(k)+t*(.17+.26*rnd(k+1)));
            float2 p=xy(2200*rnd(k+2)-50+21*sinf(i+4*t),a*1010-44);
            float w=.42+.48*sinf(4*t+i);
            spot(air,p,4+rnd(k+4)*21,1.4+.7*w,colour(i%2?lemon:plum,.33*w),7,0,0,i);
        }
        return;
    }
    if(id!=River&&id!=Family&&id!=Panorama&&id!=Ward&&id!=Eaves&&id!=City&&id!=Eye)return;
    bool reflect=id==Eye;
    float brightness=0;
    light.reserve(46000);
    for(int index=0;index<int(show.size());index++){
        auto &s=show[index];
        const int burst=frameAt(s.q);
        int lift=index?max(launch,burst-int(round(s.duration*120))):launch;
        if(f<lift||f-burst>551)continue;
        // A separate shell is seen each time the view changes to the far bank.
        if(id==City&&(s.x<.255||s.x>.801))continue;
        if(id==Ward&&s.x>.628)continue;
        if(id==Family&&s.x<.299)continue;
        if(id==Panorama&&s.q<564)continue;
        unsigned first=17393*index+4971;
        bool willow=s.style==Willow, ring=s.style==Halo;
        float local=(f-burst)/120.f;
        float x=s.x,y=s.y;
        float y0=.751f-.152f*abs(2*x-1);
        if(id==Panorama)y0=.664-.058*abs(x*2-1);
        if(id==Ward||id==City)y0=.626;
        if(id==Family)y0=.812;
        if(id==Eaves)y0=1.12;
        if(index==0)y0=.746;
        float offset=index==0?-.002f:(.029f*signedR(first));
        float3 shell=rgb(s.tint),honey=rgb(0xff8a16),white=rgb(0xffdb92);
        auto dotLight=[&](float2 p,float r,float3 tint,float energy,int style=0){
            spot(light,p,r,r,rgba(tint,energy),style);
        };
        // A falling golden stroke seen in both pupils.
        if(reflect){
            if(local<0||local>1.48)continue;
            for(int side=0;side<2;side++){
                float2 p=uv((side?.662:.302)+.052*(x-.50),.552+.135*(y-.333));
                float r=sy*.045*s.r/260;
                float refl=.91f*smooth(1.33,.43,local);
                dotLight(p,r*1.42,shell,.26*refl,1);
                for(int i=0;i<65;i++){
                    float a=tau*rnd(first+i*17),scale=rnd(i+first+39);
                    float2 pos=p+dir(a)*(r*scale*(1-expf(-3.2*local)))+xy(0,r*local*local*.236);
                    dotLight(pos,2.49+scale*1.8,shell,refl*(.22+scale));
                }
            }
            brightness+=bell(local*2.14);continue;
        }
        auto path=[&](float q){
            float lift=1-sqr(1-q);
            float trim=(.78*q+.22*lift);
            float drift=.0016*sinf(12*q+first*.003)*sin(kPi*q);
            return uv(mix1(x+offset,x,q)+drift,mix1(y0,y,trim));
        };
        float delta=(burst-lift)/120.f;
        if(local<.306&&delta>0){
            float a=sat(1+local/delta),amplitude=smooth(.306,0,local);
            float2 top=path(a);
            float radius=(index==0?1.36:1.0)*max(.72f,s.r/292.f);
            float spark=smooth(.15,0,fabsf(1+local/delta));
            dotLight(path(0),49*radius,honey,spark*.87,1);
            dotLight(top,39*radius,honey,amplitude*.38,1);
            dotLight(top,11*radius,white,amplitude*2.77);
            dotLight(top,29*radius,honey,amplitude*.75,6);
            float2 prev=top;
            for(int k=1;k<36;k++){
                float a0=1+local/delta-k*.0092;
                if(a0<=0)break;
                if(a0>1)continue;
                float2 cur=path(a0);
                float alpha=1-k/36.f;
                beam(light,prev,cur,1.94*radius*alpha+.68,rgba(honey,alpha*1.02));
                prev=cur;
            }
            for(int j=0;j<227;j++){
                unsigned seed=j*29+first;
                float at=rnd(seed),w=(1-at)*delta+local;
                if(w<0||w>.416)continue;
                float2 loc=path(at)+xy(w*signedR(seed+1)*41,w*w*139-w*rnd(seed+7)*39);
                dotLight(loc,radius*(1.8+rnd(seed+2)*1.54),honey,smooth(.39,0,w)*(.46+.54*rnd(seed+3)));
            }
        }
        if(local<0)continue;
        float life=willow?3.94f:(ring?1.69f:(s.style==Frost?2.24f:2.51f));
        if(local>life)continue;
        float2 O=uv(x,y);
        float R=s.r*z*(index==0?1.116f:1.045f);
        float hit=expf(-local*7.89),shine=smooth(life,.09,local);
        float drift=R*.032;
        brightness+=(.604*hit+.48*expf(-1.94*local))*s.r/265;
        dotLight(O,R*(.30+.86*local),shell,.39*shine*expf(-local*.97),1);
        dotLight(O,R*.451,white,hit*.71);dotLight(O,39,white,hit*2.6,6);
        dotLight(O,R*1.57,honey,hit*.221,1);
        dotLight(O,R*1.32,shell,.114*shine,1);
        // Dust and reflected skylight linger after each crescendo.
        float2 diffuse=O+xy(0,R*.33);
        spot(light,diffuse,1.066*R,.726*R,rgba(shell,.092*shine),8,.04,0,first*.0031+t*.53);
        float theta=tau*rnd(first+19);
        for(int w=0;w<6;w++){
            float2 smoke=O+dir(1.375*w+theta)*(.235f*R*sqrtf(local))+xy(local*drift,-local*14);
            spot(light,smoke,R*(.24f+.125f*local),R*(.27f+.042f*local),rgba(shell,.056*shine),8,theta+w,0,theta+w*5+local*.23);
        }
        int count=willow?253:(ring?149:(s.style==Frost?291:(s.style==Brocade?245:227)));
        for(int j=0;j<count;j++){
            unsigned seed=first+j*113;
            float w=rnd(seed+3),h=rnd(seed+4),k=rnd(seed+5);
            float a=local-.044f*w;
            float life0=life*(.62+.377*h);
            if(a<=0||a>life0)continue;
            float lat=1-2*(j+.5f)/count;
            float rad=sqrtf(max(0.f,1-lat*lat)),theta0=theta+2.3999632f*j+.087f*w;
            bool core=!willow&&(j%6==0);
            float velocity=.77+.24*k;
            if(ring){lat=.10*signedR(seed+8);rad=.98;velocity=.96+.046*k;theta0=theta+j*tau/count;}
            if(s.style==Dahlia)velocity*=.83+.212*cosf(theta0*9+theta);
            if(s.style==Fan){theta0=-kPi*.5f+1.29*signedR(seed+9);velocity=.76+.24*k;}
            if(willow)velocity=.52+.61*k;
            if(core)velocity*=.472;
            float2 v=dir(theta0)*float(rad*velocity*R);
            float depth=lat*velocity*.231;
            float drag=willow?.99:1.65;
            float gravity=(willow?.587f:.39f)*R;
            auto particle=[&](float seconds) {
                float q=(1-expf(-drag*seconds));
                float drop=gravity*(seconds-q/drag)/drag;
                float lateral=seconds*seconds*drift*(.42+.35*w);
                float k=q*1.15f/(1+q*depth);
                return O+v*k+xy(lateral+.031f*R*seconds*signedR(seed+1),drop);
            };
            float fade=smooth(life0,.48*life0,a);
            float flicker=.89+.11*sin(17*a+97*h);
            if(s.style==Frost||s.style==Brocade||a>1.62)
                flicker=.27+.73*sqr(.5+.5*sinf(a*(15+29*k)+theta0));
            float3 col=core?white:shell;
            if(willow||s.style==Brocade||s.style==Peony)col+=(honey-col)*smooth(.47,2.11,a)*.84f;
            col+=(white-col)*(.374*expf(-a*4.9)+.091*k);
            float2 head=particle(a);
            float gain=(.686+1.086*w)*fade*flicker*(1-.183*lat);
            float r=(2.38+3.91*k)*(.97+.238*R/227)*(1-.177*lat);
            float stretch=willow?1.19:(s.style==Brocade?.714:(s.style==Dahlia?.514:.426));
            stretch*=.69+.45*w;
            int samples=willow?26:15;
            if(ring)samples=6;
            float2 prev=head;
            for(int j1=1;j1<=samples;j1++){
                float m=j1/float(samples);
                float dt=m*min(stretch,a*.96f);
                float2 q=particle(a-dt);
                float m0=(1-m)*fade;
                float power=powf(m0,.79)*(.64+.44*w)*(.47+.53*flicker);
                if(a<.34)power*=.24+.76*smooth(.06,.34,a);
                float3 tint=willow?honey:col;
                beam(light,prev,q,r*(.216+.274*m0),rgba(tint,power),11);
                if((willow||s.style==Brocade)&&j1%2==0){
                    float glitter=sqr(.5+.5*sinf(28*(a-dt)+seed*.02+j1));
                    dotLight(q+xy(signedR(seed+j1)*2,m*2.3),r*.84,white,.82*glitter*m0);
                }
                prev=q;
            }
            dotLight(head,r*3.23,col,.175*gain,1);
            dotLight(head,r,col,gain*1.24);
            if(j%5==0)dotLight(head,r*3.43,white,.52*gain,6);
            if(s.style==Frost&&j%4==0&&a>1.064){
                float d=a-1.064;
                for(int m=0;m<7;m++){
                    float2 sp=particle(1.064)+dir(theta0+m*.898f)*(31*sqrtf(d))+xy(8*d,57*d*d);
                    dotLight(sp,2.9,white,smooth(.71,.1,d)*1.06);
                }
            }
        }
        // Smaller cold points fill the core, preserving an unbroken dark sky between phrases.
        for(int n=0;n<215;n++){
            int k=first+9041*n;
            float d=local-.041*rnd(k+6);
            if(d<0||d>1.31)continue;
            float2 pos=O+dir(tau*rnd(k))*((1-expf(-d*2.6f))*R*.469f*rnd(k+1))+xy(0,42*d*d);
            dotLight(pos,2.15+2.27*rnd(k+5),n%3?white:shell,1.04*smooth(1.28,.045,d)*rnd(k+4));
        }
    }
    c.light.z=min(.95f,brightness);
    if(reflect)c.light.x=.782f+.245f*min(brightness,1.f);
    if(id==Panorama)c.light.x=.934;
    if(id==River&&t>269)c.light.y=.432*smooth(269.,274.3,t);
}
