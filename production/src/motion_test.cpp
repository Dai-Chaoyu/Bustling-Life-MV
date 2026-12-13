#include <png.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <fstream>
#include <iostream>
#include <cassert>
#include <vector>
#include "film.h"
using namespace std;
#include "stage.h"

// A disconnected foot can be hidden in a contact sheet. Rasterize only the
// character alpha, with the very same vertices and ink as the film.
struct Silhouette {
    static constexpr int W=416,H=492;
    int texW,texH;
    vector<unsigned char> tex;
    array<unsigned char,W*H> coverage{};
    Silhouette(const char *name){
        png_image img{};img.version=PNG_IMAGE_VERSION;
        string src=string("production/assets/")+name+".png";
        assert(png_image_begin_read_from_file(&img,src.c_str()));
        img.format=PNG_FORMAT_RGBA;
        tex.resize(PNG_IMAGE_SIZE(img));texW=img.width;texH=img.height;
        assert(png_image_finish_read(&img,nullptr,tex.data(),0,nullptr));png_image_free(&img);
    }
    int disconnected(const Stage& s,int actor=-1){
        coverage.fill(0);
        float2 centre;float h;
        auto part=[&](const InkPoint& v){return (v.style.x==7||v.style.x==8)&&v.style.y==actor;};
        if(actor>=0){
            float2 lo=xy(1e6,1e6),hi=-lo;
            for(const auto& v:s.mesh)if(part(v)){
                lo=simd_min(lo,v.xyuv.xy);hi=simd_max(hi,v.xyuv.xy);
            }
            assert(hi.y-lo.y>112&&hi.x-lo.x>31);
            centre=xy((lo.x+hi.x)*.5f,hi.y);
            h=hi.y-lo.y;
        }else if(s.id==Patrol){
            Officer a(s);centre=a.centre;h=a.h;
        }else{
            Departure d(s);centre=d.origin;h=d.h;
        }
        auto project=[&](float2 d){return (d-centre)*(390.f/h)+xy(W*.5f,443);};
        auto cross=[](float2 d,float2 e){return d.x*e.y-d.y*e.x;};
        for(size_t n=0;n<s.mesh.size();n+=3){
            const InkPoint& v=s.mesh[n];
            if(v.colour.w<.57)continue;
            // Only test the person. The swinging pole and its lantern have separate materials.
            if(actor>=0){if(!part(v))continue;}
            else if(s.id!=Patrol&&v.style.x!=7&&v.style.x!=9)continue;
            auto t0=v.xyuv,t1=s.mesh[n+1].xyuv,t2=s.mesh[n+2].xyuv;
            float2 o=project(t0.xy),b=project(t1.xy),c=project(t2.xy);
            float2 lo=simd_min(o,simd_min(b,c)),hi=simd_max(o,simd_max(b,c));
            float2 u=b-o,w=c-o;
            float den=cross(u,w);
            if(abs(den)<1.e-5)continue;
            if(!(lo.x>1&&lo.y>1&&hi.x<W-1&&hi.y<H-1)){
                cerr<<s.f<<" invalid geometry "<<lo.x<<" "<<lo.y<<" "<<hi.x<<" "<<hi.y<<endl;
                abort();
            }
            for(int j=lo.y;j<=int(hi.y);j++)for(int i=lo.x;i<=int(hi.x);i++){
                float2 d=xy(i+.5,j+.5)-o;
                float x=cross(d,w)/den,y=cross(u,d)/den;
                if(x<-.0001||y<-.0001||x+y>1.0001)continue;
                if(v.style.x==7||v.style.x==8){
                    float2 uv=t0.zw+(t1.zw-t0.zw)*x+(t2.zw-t0.zw)*y;
                    if(uv.x<-.0001||uv.y<-.0001||uv.x>1.0001||uv.y>1.0001){
                        cerr<<"texture bound at frame "<<s.f<<" "<<uv.x<<","<<uv.y<<endl;
                        abort();
                    }
                    if(uv.x<0||uv.x>=1||uv.y<0||uv.y>=1)continue;
                    int k=int(uv.y*texH)*texW+int(uv.x*texW);
                    if(tex.at(4*k+3)<126)continue;
                }
                coverage[j*W+i]=1;
            }
        }
        int main=0,second=0;
        vector<int> queue;
        for(int k=0;k<W*H;k++)if(coverage[k]){
            queue.clear();queue.push_back(k);coverage[k]=0;
            for(size_t j=0;j<queue.size();j++){
                for(int v:{-1,1,-W,W,-W+1,-W-1,W-1,W+1}){
                    int n=queue[j]+v;
                    if(coverage[n]){queue.push_back(n);coverage[n]=0;}
                }
            }
            if(int(queue.size())>main){second=main;main=queue.size();}
            else second=max(second,int(queue.size()));
        }
        assert(main>15650);
        return second;
    }
};
int main(){
    readScore();
    assert(frameAt(236)==12801&&frameAt(300)==16231&&frameAt(432)==24001);
    assert(frameAt(464)==25810&&frameAt(show.front().q)==25916);
    assert(cuts.front().start==0&&cuts.back().start==35570);
    Silhouette mask("patrolcel"),child("girlcel"),medic("doctorcel");
    Silhouette uphill("climbcel"),girl("runnercel"),boy("boycel");
    int awayFrames=0,mealFrames=0,profiles=0,profileMax=0;
    array<int,6> viewFrames{},islands{};
    int patrolFrames=0,maxPatrol=0,maxCluster=0,walkingFrames=0,first=-1,firstBloom=0;
    double worstSlip=0;
    for(size_t i=0;i+1<cuts.size();i++){
        const auto &shot=cuts[i];
        assert(shot.start<cuts[i+1].start);
        png_image img{};img.version=PNG_IMAGE_VERSION;
        string src=string("production/assets/")+shot.art+".png";
        assert(png_image_begin_read_from_file(&img,src.c_str()));
        float aspect=float(img.width)/img.height;png_image_free(&img);
        int end=cuts[i+1].start+ceilf(cuts[i+1].blend*120);
        for(int f=shot.start;f<end;f++){
            Stage s(i,f,aspect);
            auto crop=s.c.crop;
            assert(crop.x>=-1e-5&&crop.y>=-1e-5&&crop.x+crop.z<=1.00001&&crop.y+crop.w<=1.00001);
            if(s.id==Patrol){
                s.patrol();
                Officer actor(s);
                int cluster=mask.disconnected(s);
                maxPatrol=max(maxPatrol,cluster);
                maxCluster=max(maxCluster,cluster);
                for(int j=0;j<2;j++){
                    float phase=actor.phase+.5f*j;
                    if(fractional(phase)>.6f)continue;
                    float x=actor.stride*(floorf(phase)-.5f*j-.106f)+.195f;
                    bool toe=fractional(phase)>.09;
                    auto plant=actor.project(x+(toe?.106f:-.039f),j?-.046:.046,0);
                    auto actual=actor.joints[j][toe?Toe:Heel];
                    worstSlip=max(worstSlip,simd_length(plant-actual)*1.92);
                }
                patrolFrames++;
            }else if(s.id==Door||s.id==Corridor){
                s.departures();
                int cluster=(s.id==Door?child:medic).disconnected(s);
                maxCluster=max(maxCluster,cluster);
                awayFrames++;
            }else if(s.id==March||s.id==EmptyBridge){
                s.procession();walkingFrames++;
                assert(!s.mesh.empty()&&s.sheet);
                if(s.id==March)assert(!strcmp(s.sheet,"climbcel"));
                else assert(!strcmp(s.sheet,"boycel")&&s.sheet2&&!strcmp(s.sheet2,"runnercel"));
                for(const auto &v:s.mesh)for(int i=0;i<4;i++)assert(isfinite(v.xyuv[i])&&isfinite(v.colour[i]));
                int lo=s.id==March?0:2,hi=s.id==March?2:6;
                for(int j=lo;j<hi;j++){
                    int area=(j<2?uphill:j<4?girl:boy).disconnected(s,j);
                    islands[j]=max(islands[j],area);
                    profileMax=max(profileMax,area);
                    viewFrames[j]++;profiles++;
                }
            }
            if(s.id==Bowl||s.id==Nuts){
                s.feast();
                if(s.id==Bowl){
                    assert(s.sheet&&s.sheet2&&!strcmp(s.sheet,"spooncel")&&!strcmp(s.sheet2,"dumplingcel"));
                    assert(f<12374||abs(s.c.steam[1].x-.5187)<.0001);
                    mealFrames++;
                }
                for(auto &v:s.mesh){
                    for(int k=0;k<4;k++)assert(isfinite(v.xyuv[k]));
                    assert(v.xyuv.z>=0&&v.xyuv.z<=1.000001&&v.xyuv.w>=0&&v.xyuv.w<=1.000001);
                }
            }
            if(f<=25916){
                s.light.clear();
                s.salute();
                if(!s.light.empty()&&first<0)first=f;
                if(s.c.light.z>0&&firstBloom==0)firstBloom=f;
            }
        }
    }
    cout<<"Cuts "<<cuts.size()-1<<" | patrol "<<patrolFrames<<" | child & doctor "<<awayFrames<<" | runners & mountain "<<walkingFrames<<endl;
    cout<<"Patrol largest separate component "<<maxPatrol<<" px. All figures, largest separate component "<<maxCluster<<" px at 390px height | stance drift "<<worstSlip<<" px at 4032x1728"<<endl;
    cout<<"First ascent "<<first<<" | first bloom "<<firstBloom<<endl;
    cout<<"Side view silhouettes "<<profiles<<" | largest disconnected component "<<profileMax<<"px"<<endl;
    // 444 frames uphill and 62 frames of the dissolve. 640 frames crossing the bridge.
    assert(walkingFrames==506+640);
    for(int j=0;j<6;j++){
        assert(viewFrames[j]==(j<2?444+62:640));
        cout<<"Profile "<<j<<" runs "<<viewFrames[j]<<" frames | separate component "<<islands[j]<<" px"<<endl;
    }
    assert(profiles==2*(444+62)+4*640&&profileMax<16);
    assert(awayFrames==959&&maxPatrol==0&&mealFrames==640);
    assert(maxCluster<16&&patrolFrames==533&&walkingFrames>=1084&&worstSlip<.08);
    assert(first==25810&&firstBloom==25916);
    return 0;
}
