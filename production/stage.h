#include "timeline.h"
constexpr float kPi=3.141592653589793f, tau=2*kPi;
float sat(float x){return clamp(x,0.f,1.f);}
float mix1(float a,float b,float w){return a+(b-a)*w;}
float smooth(float a,float b,float x){x=sat((x-a)/(b-a));return x*x*(3-2*x);}
float sqr(float a){return a*a;}
float fractional(float a){return a-floorf(a);}
float bell(float x){return expf(-x*x);}
float2 xy(float x,float y){return float2{x,y};}
float3 rgb(int c){return float3{float(c>>16),float((c>>8)&255),float(c&255)}/255.f;}
float4 rgba(float3 c,float a=1){return float4{c.x,c.y,c.z,a};}
float4 colour(int c,float a=1){return rgba(rgb(c),a);}
float2 spin(float2 p,float a){float s=sinf(a),c=cosf(a);return xy(p.x*c-p.y*s,p.y*c+p.x*s);}
float2 dir(float a){return xy(cosf(a),sinf(a));}
float rnd(unsigned int x){
    x^=x>>16;x*=0x7feb352du;x^=x>>15;x*=0x846ca68bu;x^=x>>16;
    return (x>>8)*(1.f/16777216.f);
}
float signedR(unsigned int x){return rnd(x)*2-1;}

// Godot 4 Skeleton2D / TwoBoneIK. A gait is sampled in the sagittal plane.
enum Joint {Hip, Knee, Ankle, Toe, Heel, Shoulder, Elbow, Wrist, HeldElbow, HeldWrist, JointCount};
using Pose=array<float2,JointCount>;
constexpr int phases=960;
array<array<Pose,phases>,3> gait;
Pose samplePose(int kind,float phase){
    float v=phases*fractional(phase);
    int a=min(phases-1,(int)v),b=(a+1)%phases;
    Pose result;
    for(int j=0;j<JointCount;j++)result[j]=gait[kind][a][j]+(gait[kind][b][j]-gait[kind][a][j])*(v-a);
    return result;
}
struct Hit{int f,q,lo,hi,v,n;};
vector<Hit> keys;
array<float4,35570> lights{},chords{};
void readScore(){
    ifstream bones("production/cache/animation/walk.bin",ios::binary);
    bones.read(reinterpret_cast<char*>(gait.data()),sizeof(gait));
    if(!bones||bones.gcount()!=sizeof(gait)||bones.peek()!=EOF)throw runtime_error("Run production/rigging/bake.sh");
    for(int profile=0;profile<3;profile++)for(auto &pose:gait[profile]){
        if(pose[Knee].y<=pose[Ankle].y||pose[Knee].y>=pose[Hip].y)throw runtime_error("Knee continuity failed");
        for(auto p:pose)if(!isfinite(p.x)||!isfinite(p.y))throw runtime_error("Invalid pose");
    }
    ifstream wave("production/cache/piano.bin",ios::binary);
    wave.read((char*)lights.data(),sizeof(lights));
    if(!wave||wave.gcount()!=sizeof(lights))throw runtime_error("Missing score.py output");
    ifstream midi("production/cache/attacks.txt");
    Hit hit;
    while(midi>>hit.f>>hit.q>>hit.lo>>hit.hi>>hit.v>>hit.n){
        keys.push_back(hit);
        for(int j=0;j<=90&&hit.f+j<35570;j++){
            float attack=smooth(-1,3,j)*expf(-j/19.f)*hit.v/104.f;
            float4 k{attack*(hit.q%1920==0?1.f:.23f),attack*sat((hit.hi-67)/30.f),
                attack*sat((62-hit.lo)/30.f),attack*min(1.f,.2f*hit.n)};
            chords[hit.f+j]=simd_max(chords[hit.f+j],k);
        }
    }
    if(keys.size()!=2134||keys.back().f!=35080||keys.front().f!=137)throw runtime_error("Run sync.py first");
}
int frameAt(float quarter){
    int tick=lround(480*quarter);
    auto it=lower_bound(keys.begin(),keys.end(),tick,[](Hit h,int t){return h.q<t;});
    if(it==keys.end())return keys.back().f;
    if(it==keys.begin()||it->q==tick)return it->f;
    auto prev=it-1;
    return lround(mix1(prev->f,it->f,(tick-prev->q)/float(it->q-prev->q)));
}
float4 paint(float4 a,float4 b,float t){return a+(b-a)*t;}
float2 curve(float2 a,float2 b,float2 d,float t){return a*sqr(1-t)+b*(2*t*(1-t))+d*t*t;}
struct Stage{
    int f,idx;
    Plate id;
    float t,u,age,z,sy,pulse;
    Scene c{};
    vector<Particle> air,light;
    vector<InkPoint> mesh;
    const char *sheet=nullptr,*sheet2=nullptr;
    Stage(int i,int frame,float aspect):f(frame),idx(i),id(cuts[i].id),t(f/120.f) {
        const auto &cut=cuts[i]; const auto &end=cuts[i+1];
        age=(f-cut.start)/120.f;
        float length=(end.start-cut.start)/120.f+end.blend;
        u=sat(age/length);
        float k=.39f*u+.61f*smooth(0,1,u);
        if(id==EmptyBridge||id==Patrol||id==Jungle||id==Lamps)k=.74f*u+.26f*k;
        if(id==Paper||id==Window||id==Reading||id==Guard||id==Night)k=smooth(0,1,u);
        if(id==Lion)k=1-sqr(1-u);
        if(id==River&&t<223)k=smooth(214.91,217.13,t)*.69f+.31f*u;
        if(id==Panorama)k=smooth(0,.76,u);
        z=1.f/mix1(1.f/cut.from.zoom,1.f/cut.to.zoom,k);
        float cropx=min(1.f,(7.f/3)/aspect)/z,cropy=min(1.f,aspect/(7.f/3))/z;
        float pan=mix1(cut.from.x,cut.to.x,k),tilt=mix1(cut.from.y,cut.to.y,k);
        c.crop={(1-cropx)*pan,(1-cropy)*tilt,cropx,cropy};
        sy=900/cropy;
        c.clock={t,age,u,(float)id};
        c.music=lights[f];c.sync=chords[f];
        c.light={1,0,0,0};
        pulse=.48*c.music.y+.35*c.sync.x+.17*c.sync.y;
        air.reserve(800);light.reserve(100);mesh.reserve(600);
    }
    float2 uv(float x,float y)const{return xy(2100*(x-c.crop.x)/c.crop.z,900*(y-c.crop.y)/c.crop.w);}
    float2 world(float2 p)const{return uv(p.x/2100,p.y/900);}
    void spot(vector<Particle>& target,float2 p,float w,float h,float4 col,int kind=0,float angle=0,float soft=0,float seed=0){
        if(col.w<=.0005f||w<.02||h<.02||p.x<-w-h||p.x>2100+w+h||p.y<-h-w||p.y>900+h+w)return;
        target.push_back({{p.x,p.y,w,h},col,{angle,float(kind),soft,seed}});
    }
    void glow(float x,float y,float r,int tint,float power,float ratio=1){
        float2 p=uv(x,y);float v=power*(.91f+pulse*.25f+.074f*sinf(3.1*t+17*x));
        spot(light,p,r*z,r*z*ratio,colour(tint,v),1);
        spot(light,p,r*z*.39,r*z*.39*ratio,colour(tint,v*.55),0);
    }
    void beam(vector<Particle>& target,float2 a,float2 b,float w,float4 col,int kind=0,float soft=0){
        float2 d=b-a;
        spot(target,(a+b)*.5f,simd_length(d)*.67f+w*.4f,w,col,kind,atan2f(d.y,d.x),soft);
    }
    void point(float2 p,float2 st,float4 col,float4 style={0,0,0,0}){
        mesh.push_back({{p.x,p.y,st.x,st.y},col,style});
    }
    void tri(float2 a,float2 b,float2 d,float4 col){
        point(a,{0,0},col);point(b,{1,0},col);point(d,{1,1},col);
    }
    void strip(float2 a,float2 b,float2 d,float2 e,float4 ca,float4 cb,float sa=0,float sb=1,float4 type={0,0,0,0}){
        point(a,{sa,-1},ca,type);point(b,{sa,1},ca,type);point(d,{sb,-1},cb,type);
        point(d,{sb,-1},cb,type);point(b,{sa,1},ca,type);point(e,{sb,1},cb,type);
    }
    void line(float2 a,float2 b,float w,float v,float4 col,float4 other={-1,0,0,0},int brush=6){
        float2 e=b-a;float len=simd_length(e);if(len<.00001)return;
        float2 d=xy(-e.y,e.x)/len*.5f;
        strip(a-d*w,a+d*w,b-d*v,b+d*v,col,other.x<0?col:other,0,1,{float(brush),0,0,0});
    }
    void arc(float2 a,float2 m,float2 b,float w,float v,float4 col,int n=12){
        float2 last=a;
        for(int i=1;i<=n;i++){
            float k=(float)i/n;
            float2 cur=curve(a,m,b,k);
            line(last-(cur-last)*.044f,cur,mix1(w,v,k-1.f/n),mix1(w,v,k),col);
            last=cur;
        }
    }
    void oval(float2 p,float w,float h,float4 col,float a=0,int n=20){
        float2 r=xy(w,h),prev=p+spin(xy(w,0),a);
        for(int i=1;i<=n;i++){
            float2 cur=p+spin(dir(tau*i/n)*r,a);
            tri(p,prev,cur,col);prev=cur;
        }
    }
    // Project a hand-painted cel from its local pivot onto the camera plane.
    void cel(const char *image,float2 anchor,float2 pivot,float2 extent,float angle,
             float4 bounds={0,0,1,1},float4 tint={1,1,1,1},float yaw=0,float pitch=0){
        if(!sheet)sheet=image;
        if(strcmp(sheet,image)){
            assert(!sheet2 || !strcmp(sheet2,image));
            sheet2=image;
        }
        float material=strcmp(sheet,image)?8:7;
        auto vertex=[&](float u0,float v0){
            float2 p=(xy(u0,v0)-pivot)*extent;
            float depth=sinf(yaw)*p.x+sinf(pitch)*p.y;
            p*=xy(cosf(yaw),cosf(pitch));
            p=anchor+spin(p,angle)*(3380.f/(3380.f+depth));
            point(p,bounds.xy+(bounds.zw-bounds.xy)*xy(u0,v0),tint,{material,0,0,0});
        };
        int steps=(yaw||pitch)?10:1;
        for(int j=0;j<steps;j++)for(int i=0;i<steps;i++){
            float a=i/float(steps),b=(i+1)/float(steps),m=j/float(steps),n=(j+1)/float(steps);
            vertex(a,m);vertex(a,n);vertex(b,m);
            vertex(b,m);vertex(a,n);vertex(b,n);
        }
    }
    void flakes(int n,float speed,float wind,float op,bool mild=false);
    void weather();
    void lantern(float2 p,float r,float a,float phase,bool pattern);
    void festival();
    void walk(float2 p,float h,float phase,int role,float heading,float slope);
    void procession();
    void koi(float2 nose,float len,float angle,float phase,float opacity);
    void swim();
    void performance();
    void railway();
    void paperStage();
    void feast();
    void patrol();
    void departures();
    void skin(float4 bounds,array<float2,4> src,array<float2,4> dst,float widthScale,float3 light,bool sleeve,float sheetWidth=920,float material=7);
    void salute();
    void animate(){
        weather();festival();procession();swim();performance();paperStage();feast();railway();departures();salute();
    }
};
#include "weather.h"
#include "festival.h"
#include "figures.h"
#include "koi.h"
#include "paper.h"
#include "feast.h"
#include "railway.h"
#include "departures.h"
#include "fireworks.h"
