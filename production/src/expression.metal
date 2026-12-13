// Hand-drawn lashes and upper lids. Registration is in the local detail
// coordinates of each painted portrait. Only the new lid covers the iris.
float blink(float f,float close,float down,float pause,float up){
    float d=f-close;
    return ss(-down,0,d)*ss(pause+up,pause,d);
}
float3 lid(float3 col,float2 q,float4 corners,float4 shape,float closure,
           float3 paper,float3 dark,float opacity=1.0){
    float u=(q.x-corners.x)/(corners.z-corners.x);
    if(closure<.005||u<-.19||u>1.19)return col;
    float t=saturate(u);
    float line=mix(corners.y,corners.w,t);
    float arch=saturate(4*t*(1-t));
    float h=shape.x,d=shape.y,tilt=shape.z,width=shape.w;
    float k=pow(arch,.795f);
    float upper=line-h*k*(1+tilt*(1-2*t));
    float lower=line+d*k;
    float stretch=saturate(closure*1.07);
    float edge=mix(upper,lower,stretch);
    float dist=q.y-edge;
    if(dist>width*2.1||q.y<upper-5*width)return col;
    float strength=ss(-.146,.031,u)*ss(1.106,.963,u);
    float fleck=hash21(floor(q))-.5;
    float grain=noise(q*.318)-.5;
    float weight=ss(upper-width*4.3,upper-width*.42,q.y)*ss(width*.99,-.37*width,dist);
    float rim=.124*exp2(-sq((dist+width*1.87)/(width*1.69)));
    float soft=ss(0,.41,closure)*strength*opacity;
    float3 shade=paper*(.984+.03*grain+.083*fleck+.075*(1-t)-.077*(1-k)-rim);
    shade-=.16*paper*exp2(-sq((q.y-upper+width*1.39)/(.61*width)))*k;
    float3 val=mix(col,shade,soft*weight);
    float brush=width*(.096+.78*sqrt(arch)+.125*grain);
    float lash=(1-ss(max(.25f,brush*.42f),brush+1.2,abs(dist+.29*grain)))*soft;
    val=mix(val,dark*(1.03+.31*grain),lash);
    if(width>4.1&&closure>.26){
        float side=t<.5?-1.:1.;
        float root=abs(2*t-1);
        float x=fract(15.46*u-.077*side*dist)-.5;
        float flick=ss(.19,.043,abs(x))*ss(.28,.91,root)*ss(-width*1.62,-width*.81,dist)*ss(0,-width*.37,dist);
        val=mix(val,dark,.911*flick*soft*closure);
    }
    return val;
}
float3 acting(float3 col,float2 p,int id,float f){
    constexpr float3 inkBrown=float3(.212,.081,.054);
    constexpr float3 walnut=float3(.115,.065,.058);
    if(id==Girl){
        float w=max(blink(f,5081,10,5,17),blink(f,5393,9,4,16));
        float2 q=(p*float2(1862,845)-float2(420,203))*1.5;
        col=lid(col,q,float4(172,120,262,131),float4(45,6,-.025,5.3),w,float3(.912,.568,.361),inkBrown);
        col=lid(col,q,float4(398,151,514,163),float4(46,4,.26,5.8),w,float3(.938,.608,.394),inkBrown);
        float glimmer=ss(0,16,abs(f-5140))*.17+.47*exp2(-sq((f-5254)/53));
        col+=float3(1,.75,.35)*(1-w)*glimmer*(mask(q,226,105,4.6,4.2)+mask(q,445,135,5,4.1));
    }
    if(id==Serving){
        float w=blink(f,11783,13,6,19);
        float2 q=(p*float2(1860,845)-float2(788,250))*1.5;
        col=lid(col,q,float4(116,140,218,196),float4(3,23,-.2,5),w,float3(.858,.478,.305),inkBrown);
        col=lid(col,q,float4(374,235,491,254),float4(9,27,.51,5),w,float3(.867,.486,.324),inkBrown);
    }
    if(id==Reading){
        float w=max(blink(f,16531,10,7,21),blink(f,16873,17,22,30));
        float2 q=(p*float2(1870,841)-float2(630,193))*1.5;
        col=lid(col,q,float4(96,84,254,151),float4(17,6,-.27,5.46),w,float3(.53,.273,.146),walnut);
        col=lid(col,q,float4(360,204,447,232),float4(21,7,.075,4.36),w,float3(.581,.322,.177),walnut);
        float gleam=.27+.42*ss(16353,16867,f);
        col+=float3(.99,.76,.48)*gleam*(mask(q,173,129,4.3,3.4)+mask(q,210,146,6.3,1.54)+mask(q,432,235,4.1,1.55));
    }
    if(id==Window){
        float w=max(blink(f,18322,13,9,24),blink(f,18849,11,7,22));
        float2 q=(p*float2(1913,822)-float2(1190,281))*1.5;
        col=mix(col,float3(.988,.648,.39),w*.84*mask(q,119,133,9,13));
        col=lid(col,q,float4(115,181,175,183),float4(42,4,.56,4.27),w,float3(.938,.567,.319),inkBrown);
        float2 r=(p*float2(1913,822)-float2(945,316))*1.5;
        col=lid(col,r,float4(122,143,176,140),float4(34,4,.35,3.32),w,float3(.402,.301,.308),float3(.16,.118,.14),.71);
    }
    if(id==Crane){
        float w=blink(f,19303,21,63,31);
        float2 q=(p*float2(1833,858)-float2(579,173))*1.5;
        col=lid(col,q,float4(248,165,310,191),float4(-.7,17,-.2,3.82),w,float3(.693,.393,.249),walnut);
        col=lid(col,q,float4(331,205,361,203),float4(7,8,.33,3.13),w,float3(.708,.401,.256),walnut);
    }
    if(id==Sentry){
        float w=blink(f,22715,13,11,24);
        float2 q=(p*float2(1870,841)-float2(1020,125))*1.5;
        col=lid(col,q,float4(263,202,350,184),float4(23,-.11,.57,4),w,float3(.517,.307,.202),walnut);
        col=lid(col,q,float4(158,230,192,207),float4(11,5,.48,3.5),w,float3(.428,.261,.185),walnut);
        float spark=(.27+.42*ss(22735,23045,f))*(1-w);
        col+=float3(1,.721,.399)*spark*mask(q,288,181,2.88,2.78);
    }
    return col;
}
