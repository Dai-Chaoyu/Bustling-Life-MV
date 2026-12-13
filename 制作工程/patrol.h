// Godot solves the paired limbs in their anatomical planes. Each joint then
// advances along the alley in 3D and is projected through the moving camera.
struct Officer {
    const Stage &shot;
    static constexpr float stride=.740f, cadence=.859f;
    float phase,advance,sway,h;
    Pose joints[2];
    float2 centre,shoulders;
    float2 project(float forward,float lateral,float elevation) const {
        float depth=.626f*forward-.7798f*lateral;
        float scale=1.f/(1.f+depth/3.12f);
        float right=.7798f*forward+.626f*lateral;
        return shot.uv(.437f+.543f*(3.f/7)*right*scale,.376f+(.563f-.543f*elevation)*scale);
    }
    Officer(const Stage &s):shot(s),phase(s.age*cadence+.106f),advance(s.age*cadence*stride) {
        sway=.016*cosf(tau*(phase-.197f));
        h=project(advance,0,0).y-project(advance,0,1).y;
        for(int j=0;j<2;j++){
            auto pose=samplePose(0,phase+j*.5f);
            float sign=j==0?1:-1;
            for(int k=0;k<JointCount;k++){
                float lateral=sign*.046f;
                if(k==Hip)lateral=.054f*sign+sway;
                if(k==Knee)lateral=.053f*sign+.42f*sway;
                if(k>=Shoulder)lateral=(k==Shoulder?.115f:.14f)*sign+.72f*sway;
                joints[j][k]=project(advance+pose[k].x,lateral,pose[k].y);
            }
        }
        centre=project(advance,0,0);
        shoulders=.5f*(joints[0][Shoulder]+joints[1][Shoulder]);
    }
};

// Per-vertex joint weights blend at the knee, ankle, and elbow. All dimensions
// refer to a 920 × 613 view of the transparent texture, not the output resolution.
void Stage::skin(float4 bounds,array<float2,4> src,array<float2,4> dst,float widthScale,float3 light,bool sleeve,float sheetWidth,float material){
    auto bone=[&](float2 tex,int j){
        float2 a=src[j],d=src[j+1]-a,ab=dst[j+1]-dst[j];
        float along=simd_dot(tex-a,d)/simd_length_squared(d);
        float across=simd_dot(tex-a,simd_normalize(xy(-d.y,d.x)));
        float2 perp=simd_normalize(xy(-ab.y,ab.x));
        return dst[j]+ab*along+perp*(across*widthScale);
    };
    auto vertex=[&](float2 v){
        float2 tex=bounds.xy+(bounds.zw-bounds.xy)*v;
        float jointWeight=smooth(src[1].y-58,src[1].y+53,tex.y);
        float endWeight=smooth(src[2].y-33,src[2].y+32,tex.y);
        float2 a=bone(tex,0),b=bone(tex,1),c=bone(tex,2);
        float2 q=a+(b-a)*jointWeight;
        q+=(c-q)*endWeight;
        float shade=1-.095f*bell((tex.y-src[1].y)*.043f);
        if(id==Patrol&&!sleeve)shade*=.69f+.31f*smooth(192,419,tex.y);
        point(q,tex/xy(sheetWidth,2.f*sheetWidth/3.f),rgba(light*shade),{material,0,0,0});
    };
    constexpr int rows=39,cols=6;
    for(int y=0;y<rows;y++)for(int x=0;x<cols;x++){
        float a=x/float(cols),b=(x+1)/float(cols);
        float c=y/float(rows),d=(y+1)/float(rows);
        vertex(xy(a,c));vertex(xy(b,c));vertex(xy(a,d));
        vertex(xy(b,c));vertex(xy(b,d));vertex(xy(a,d));
    }
}

void Stage::patrol(){
    Officer actor(*this);
    const float h=actor.h,phase=actor.phase;
    float2 p=actor.centre;
    float3 tint=rgb(0xfff7ed)*(.738f+.273f*bell((u-.643f)*3.36f));
    // The bootprints are locations on the street. They never travel with the camera.
    for(int i=0;i<13;i++){
        int step=int(floor(2*phase))-i;
        float x=(step*.5f-.106f)*actor.stride+.19f;
        float2 q=actor.project(x,step%2?-.046f:.046f,0);
        if(q.y>960||q.x<0)continue;
        oval(q,h*.063,h*.012,colour(0x3c3d51,.24f*smooth(12,0,i)),-.282,14);
    }
    line(p+xy(0,-3),p+xy(-252,122),h*.153,h*.352,colour(0x091427,.45),colour(0x182336,0),5);
    sheet="patrolcel";
    // The only resting point of the shoe changes from heel to toe. Build the
    // leather upper and tread in 3D, so an on-ground sole cannot face the lens.
    auto trouser=[&](int side){
        const auto &q=actor.joints[side];
        const auto local=samplePose(0,phase+side*.5f);
        float2 front=simd_normalize(local[Toe]-local[Heel]),up=xy(-front.y,front.x);
        float lat=side?-.046f:.046f;
        float3 vlight=tint*(side?.88f:1.007f);
        struct Facet{float depth;float2 a,b,c;float3 color;};
        vector<Facet> faces;
        auto vertex=[&](float v,float offset,float height){
            float2 v2=local[Heel]+front*(v*.145f)+up*height;
            float f=actor.advance+v2.x,l=lat+offset;
            float2 p=actor.project(f,l,v2.y);
            return float3{p.x,p.y,.626f*f-.7798f*l-.118f*v2.y};
        };
        auto face=[&](float3 a,float3 b,float3 c,float3 d,float3 tone){
            faces.push_back({(a.z+b.z+c.z)/3,a.xy,b.xy,c.xy,tone*vlight});
            faces.push_back({(a.z+c.z+d.z)/3,a.xy,c.xy,d.xy,tone*vlight});
        };
        const float widths[]={.020,.032,.034,.033,.031,.033,.035,.035,.031,.027,.014};
        const float uppers[]={.042,.084,.096,.098,.086,.054,.043,.039,.036,.032,.021};
        auto section=[&](int x,int y){
            float a=y*(kPi/12);
            return vertex(x*.1f,-widths[x]*cosf(a),.014+(uppers[x]-.014)*powf(max(0.f,sinf(a)),.722));
        };
        auto sole=[&](int x,int side,float height){return vertex(x*.1f,side*widths[x],height);};
        for(int i=0;i<10;i++){
            for(int j=0;j<12;j++){
                float shine=.50+.53*bell((j-7.4)*.29)+.22*bell((j-10.6)*.8);
                float3 leather=rgb(0x282735)*shine+rgb(0xcc8b48)*(.554f*bell((j-8)*1.32f)*smooth(3,7,i)+.151f*bell((j-10)*1.66f)*smooth(7,2,i));
                face(section(i,j),section(i,j+1),section(i+1,j+1),section(i+1,j),leather);
            }
            for(int side:{-1,1}){
                face(sole(i,side,0),sole(i,side,.014),sole(i+1,side,.014),sole(i+1,side,0),rgb(0x171722));
                face(sole(i,side,.011),sole(i,side,.014),sole(i+1,side,.014),sole(i+1,side,.011),rgb(0x695345));
            }
            face(sole(i,-1,0),sole(i+1,-1,0),sole(i+1,1,0),sole(i,1,0),rgb(i%2?0x171626:0x373342));
        }
        for(int x:{0,10}){
            for(int j=0;j<12;j++){
                face(vertex(.1f*x,0,0),section(x,j),section(x,j+1),vertex(.1f*x,0,.012),rgb(0x1d1b28));
            }
            face(sole(x,-1,0),sole(x,-1,.014),sole(x,1,.014),sole(x,1,0),rgb(0x141422));
        }
        stable_sort(faces.begin(),faces.end(),[](const Facet& a,const Facet& b){return a.depth>b.depth;});
        float pinch=min(local[Toe].y,local[Heel].y);
        float2 m=actor.project(actor.advance+local[Heel].x+.061,lat,0);
        oval(m,h*.073,h*.018,colour(0x2a2137,.436*smooth(.071,0,pinch)),-.209,20);
        for(auto &face:faces)tri(face.a,face.b,face.c,rgba(face.color));
        float2 cuff=q[Ankle]+.051f*(q[Knee]-q[Ankle]);
        oval(q[Ankle],.039*h,.033*h,rgba(rgb(0x15192a)*vlight));
        skin(float4{666,66,863,447},
            array<float2,4>{xy(780,87),xy(755,304),xy(725,447),xy(730,578)},
            array<float2,4>{q[Hip],q[Knee],q[Ankle],q[Ankle]-.28f*(q[Knee]-q[Ankle])},h*.000891f,vlight,false);
        float2 unit=simd_normalize(q[Ankle]-q[Knee]);
        float2 hem=xy(unit.y,-unit.x)*h*.032f;
        line(cuff-hem,cuff+hem,h*.008,h*.009,colour(0x171726),colour(0x342e3a));
    };
    float leading=samplePose(0,phase)[Ankle].x-samplePose(0,phase+.5f)[Ankle].x;
    int back=leading*.626f>.046f*.7798f*2?0:1;
    trouser(back);trouser(1-back);
    auto arm=[&](int side){
        auto &q=actor.joints[side];
        float2 glove=q[Wrist]+simd_normalize(q[Wrist]-q[Elbow])*(.037f*h);
        float2 hand=q[Wrist]-(glove-q[Wrist])*.74f;
        skin(float4{446,126,585,537},
            array<float2,4>{xy(507,177),xy(511,302),xy(536,425),xy(536,514)},
            array<float2,4>{q[Shoulder]+xy(side?.013f:-.007f,.008f)*h,q[Elbow],hand,glove},h*.000924f,tint*(side?.711f:1.129f),true);
    };
    arm(1);
    float bodyRotation=.025f*sinf(tau*(phase+.07))-.016f;
    float yaw=.067f+.171f*sinf(tau*phase-.18);
    cel("patrolcel",actor.shoulders,xy(.515,.349),xy(.357,.648)*h,bodyRotation,
        {.071,0,.399,1},rgba(tint*1.115f),yaw,.012);
    arm(0);
    float breath=fractional(.548f*age+.39f);
    spot(air,actor.shoulders+xy(.064+.112*breath,-.096-.082*breath)*h,h*(.05+.14*breath),h*(.035+.065*breath),
            colour(0xffedda,.216*sinf(kPi*breath)),8,-.298,.01,4*breath);
}
