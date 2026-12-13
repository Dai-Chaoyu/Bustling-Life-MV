// Left-to-right movement continues from the lion to the river crossing.
// In the reprise, see the last carriage leave from the platform.
void Stage::railway(){
    if(id!=Viaduct&&id!=Station)return;
    bool near=id==Station;
    float pitch=near?3490:573;
    float speed=near?1950:527;
    float right=near?8420+age*speed:46+age*speed;
    float baseline=near?.785:.588;
    float2 origin=uv(0,baseline);
    float scale=1.f/c.crop.z;
    float y=origin.y;
    float pulse=sin(t*4.55);
    for(int i=0;i<(near?3:7);i++){
        bool cab=!i;
        float w=cab?.828f*pitch:pitch;
        float end=right-(i?.828f*pitch+(i-1)*pitch:0);
        float h=.182*pitch;
        float2 nose=xy(origin.x+end*scale,y);
        if(nose.x<0||nose.x-w*scale>2100)continue;
        float4 rect=cab?float4{.020,.004,.974,.529}:float4{.009,.532,.986,.999};
        float rise=(near?1.6f:.38f)*sin(8*age-i*.89);
        cel("traincel",nose+xy(0,rise),xy(1,.962),xy(w,h)*scale,0,rect);
        if(cab){
            float2 lamp=nose-xy(.033*w,.816*h)*scale;
            spot(air,lamp,41,41,colour(0xffce77,.62),1);
            spot(air,lamp,18,18,colour(0xffe3a7,.477),6);
            spot(air,lamp+xy(79,2),137,24,colour(0xffd880,.173),1);
        }else{
            for(int j=0;j<10;j++){
                float x=end-w*(.125f+.0834f*j);
                float2 window=xy(origin.x+x*scale,y-.539*h*scale);
                float r=w*.044*scale;
                if(!near){
                    spot(air,window,r*1.34,r*1.27,colour(j%3?0xff783e:0xffbf58,.178+.051*sinf(t*2+j)),1);
                    for(int k=0;k<8;k++){
                        float q=rnd(k*361+j*51);
                        float2 v=uv(x/2100,.877+.122*q)+xy(11*sinf(3.91*t+k+j),2*sin(7*t+k));
                        spot(air,v,12+17*q,1.32+1.47*q,colour(0xffbb62,.223+.19*sin(2.1*t+k*113)),7,.013,0,k);
                    }
                }else{
                    if(window.x<0||window.x>2180)continue;
                    spot(light,xy(window.x,y+78),r*1.21,r*.746,colour(0xff972e,.162),1,-.13);
                }
            }
        }
    }
    if(near){
        float w=844+46*u;
        float2 p=xy(637-199*u,915.f);
        float on=smooth(1.16,.47,u)*(.885+.115*pulse);
        float3 ambient=rgb(0xc3d3e8)+float3{.228,.139,.037}*on;
        cel("stationcel",p,xy(.5,1),xy(w,w),-.009*sinf(age*2.7),{0,0,1,1},rgba(ambient),.039*sinf(age*1.62));
        spot(air,p+xy(.256*w,-.669*w),166,170,colour(0xff9752,.122*on),1);
        float q=fractional(age*.634f+.43f);
        spot(air,p+xy(.235*w+117*q,-.645*w-82*q),38+142*q,26+51*q,colour(0xffeecc,.226*sinf(kPi*q)),8,-.41,.33,2*q);
    }
}
