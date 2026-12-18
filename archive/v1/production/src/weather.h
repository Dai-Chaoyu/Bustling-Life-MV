// Wind, snow and mist run on the recording clock even through a dissolve.
void Stage::flakes(int n,float speed,float wind,float op,bool mild){
    const float time=t+1.6f;
    for(int i=0;i<n;i++){
        unsigned seed=i*29+987;
        float q=rnd(seed+2),s=rnd(seed+3),a=rnd(seed+4)*tau;
        float depth=.24f+q*q*(q>.974?2.62f:1.42f);
        float drift=(.53+depth*.48),r=.55+depth*(.55+1.41*s);
        float y=fractional(rnd(seed)+time*speed*(.67+.57*s)*drift/1240)*1240-170;
        float x=fractional(rnd(seed+1)+(wind*(time+.163*sin(2.63*time+a*.22))*drift+26*sin(1.35*time+a)+15*sin(.5*time+5*a)-c.crop.x*1600*depth)/2790)*2790-345;
        y-=c.crop.y*depth*178;
        if(x< -30||x>2130||y< -30||y>930)continue;
        float alpha=(.27+.56*s)*(.78+.22*sinf(a+.8*time))*op;
        if(mild){
            float2 p=xy(x/2100,y/900)*c.crop.zw+c.crop.xy;
            if(id==Window||id==Sleeping)alpha*=smooth(.54,.49,p.x)*smooth(.81,.72,p.y);
            if(id==Corridor)alpha*=smooth(.38,.36,p.x)*smooth(.46,.32,p.y-.3*(.37-p.x));
            if(id==Crane)alpha*=smooth(.615,.637,p.x)*smooth(.643,.587,p.y);
            if(id==Hospital)alpha*=smooth(.44,.466,p.x)*smooth(.611,.585,p.x)*smooth(.477,.38,p.y);
            if(id==Table)alpha*=smooth(.682,.703,p.x)*smooth(.445,.39,p.y);
            if(id==Bowl)alpha*=smooth(.07,.08,p.x)*smooth(.33,.317,p.x)*smooth(.57,.5,p.y);
        }
        if(alpha<.01)continue;
        if(depth>2.4){r*=2.43;alpha*=.36;}
        float v=hypotf(speed,wind)*drift;
        float rot=atan2f(speed,wind+22*cos(a+time));
        spot(air,xy(x,y),r+.00275*v,r,colour(i%7==0?0xfff4d7:0xd6ecff,alpha),2,rot,depth>2.4?.9:.36);
    }
}
void Stage::weather(){
    const int gold=0xffad51,coral=0xff5d2e;
    auto dust=[&](int count,float intensity,int tint,float velocity){
        for(int i=0;i<count;i++){
            unsigned a=i*103+49;
            float seed=tau*rnd(a+2);
            float d=rnd(a+5),amp=.43+.51*d;
            float x=fractional(rnd(a)+(velocity*.17*t+sin(seed+t*.71)*18+9*cos(4*seed+.46*t)-c.crop.x*1408*amp)/2350)*2350-125;
            float y=fractional(rnd(a+1)-(t*velocity*(.31+d)+8*sin(.4*t+seed)-11*cos(2*seed+.82*t)+c.crop.y*344*amp)/1040)*1040-70;
            float alpha=intensity*(.16+.74*sqr(.5+.5*sin(1.7*t+seed*3.76)))*(.7+pulse*.47);
            float r=.7+3.19*rnd(a+6);
            spot(air,xy(x,y),r*1.3,r,colour(tint,alpha),0,seed);
            if(i%8==0)spot(air,xy(x,y),r*3,r*3,colour(tint,.18*alpha),1);
        }
    };
    auto stars=[&](int count,float bottom,float visibility){
        for(int i=0;i<count;i++){
            int seed=i*79+269;
            float x=rnd(seed),y=rnd(seed+3)*bottom;
            if((id==Sentry||id==Guard||id==Reading)&&x>.71)continue;
            if(id==Prologue&&x<.32&&y<.28)continue;
            float2 p=uv(x,y);
            float m=visibility*(.18+.59*rnd(seed+4))*(.67+.31*sin(t*(.78+1.4*rnd(seed+8))+seed));
            if(id==Prologue)m*=smooth(.09,.40,fabs(x-.5)+.42*fabs(y-.36));
            float r=rnd(seed+6);r=1.34+2.5*r*r*r;
            spot(air,p,r,r,colour(i%3?0xffe6b6:0xc1edff,m),0);
            if(r>3.22) spot(air,p,r*4.6,r*4.6,colour(0xffd59b,.52*m),6,.03);
        }
    };
    auto petals=[&](int count,float factor,bool square){
        for(int i=0;i<count;i++){
            int a=i*17+309;float phase=tau*rnd(a+6),d=.4+1.22*rnd(a);
            float v=t+.22*sin(.83*t);
            float fall=fractional(rnd(a+1)+v*(.035+.076*rnd(a+4))*d*factor);
            float y=fall*1100-100+17*sin(phase+v*3.3);
            float x=fractional(rnd(a+2)+v*.049*factor*d+(.017+.069*rnd(a+5))*sin(phase+v*1.29)-c.crop.x*.51)*2520-210;
            float r=d*(square?5.7:6.6)*(.62+.63*rnd(a+3));
            float tilt=phase+1.28*sin(v*1.64+phase);
            float turn=.13+.91*fabs(cos(phase+2*v*d));
            int tint=square?(i%4==0?0xffbe43:(i%2?0xdc2b18:0xff5a2a)):(i%3?0xd92827:0xf69996);
            if(!square&&(id==Trees||id==Peach||id==Safe||id==Pinwheel))tint=i%3?0xffacb2:0xe95562;
            spot(air,xy(x,y),r*turn,r*(square?1.58:1.15),colour(tint, .73+.11*sin(phase+v)),square?3:4,tilt,.05,sin(phase+v));
        }
    };
    auto haze=[&](float baseline,int tone,float op,float vel){
        for(int i=0;i<11;i++){
            int seed=i*113+7;
            float2 p=uv(fractional(rnd(seed)+t*vel)*1.92-.46,baseline+signedR(seed+1)*.124);
            float r=275+432*rnd(seed+4);
            spot(air,p,r,r*(.107+.162*rnd(seed+2)),colour(tone,op),8,.025f*signedR(seed+5),0,rnd(seed+3)*19+t*.129);
        }
    };
    switch(id){
        case Prologue:
            c.light.x=.89+.097*smooth(1,8,t);stars(180,.55,smooth(.7,7,t)*.86);
            glow(.131,.869,146,coral,.154*smooth(.4,2.5,t));glow(.289,.814,87,gold,.14*smooth(1,3,t));
            if(t>7.82)flakes(182,49,34,.4*smooth(7.82,12,t));break;
        case Lamps:petals(42,1.72,false);dust(115,.45,0xffdc89,29);break;
        case Street:flakes(218,85,39,.54);c.steam[0]={.933,.598,.234,.46};
            glow(.23,.244,365,gold,.102);glow(.91,.47,174,gold,.084);glow(.16,.679,175,coral,.108);break;
        case Ink:dust(145,.6,0xffbc52,32);petals(15,.9,false);break;
        case Peach:petals(49,1.19,false);dust(112,.36,0xffbe85,34);break;
        case Trees:petals(98,t>200?1.68:1.23,false);glow(.217,.13,237,coral,.088);dust(154,.41,0xffda9b,41);break;
        case Nuts:c.steam[0]={.413,.622,.56,.41};c.steam[1]={.719,.63,.47,.27};c.steam[2]={.254,.69,.43,.23};
            glow(.431,.622,182,gold,.1);dust(105,.60,0xffbd67,72);break;
        case Girl:flakes(136,94,40,.48);c.steam[0]={.39,.67,.258,.284};glow(.073,.331,198,gold,.155);break;
        case Gift:glow(.482,.45,430,0xff9936,.116);dust(124,.61,0xffdb73,55);break;
        case Pool:c.light.x=t>210?.77:.927;dust(173,.63,0xffd573,29);break;
        case Lion:petals(246,1.64,true);dust(247,.76,0xffc36b,75);break;
        case Drum:petals(75,1.64,true);dust(134,.53,0xff9d57,98);break;
        case Viaduct:flakes(350,67,62,.58);stars(158,.395,.88);c.light.x=.944;break;
        case Station:flakes(659,109,223,.725);c.light.x=.836;break;
        case EmptyBridge:case Bridge:petals(40,.92,false);flakes(129,55,33,.48);break;
        case Door:flakes(385,77,28,.66);glow(.784,.479,294,gold,.12);glow(.664,.239,153,coral,.143);break;
        case Fold:dust(233,.44,0xffefcf,-33);glow(.139,.14,348,gold,.085);break;
        case Tea:c.steam[0]={.665,.557,.429,.357};glow(.028,.234,346,gold,.116);dust(76,.37,0xffbb77,29);break;
        case Table:c.steam[0]={.471,.737,.348,.29};c.steam[1]={.383,.772,.28,.225};c.steam[2]={.705,.665,.31,.21};
            glow(.511,.117,356,gold,.119);glow(.933,.162,140,gold,.147);flakes(345,69,43,.64,true);dust(83,.39,0xffd193,23);break;
        case Serving:c.steam[0]={.411,.702,.274,.295};c.steam[1]={.85,.884,.304,.26};glow(.04,.375,290,gold,.137);dust(60,.48,gold,31);break;
        case Bowl:c.steam[0]={.126,.777,.299,.21};
            glow(.875,.119,354,coral,.169);flakes(515,69,43,.69,true);break;
        case Patrol:flakes(680,82,49,.77);glow(.899,.158,279,gold,.252);glow(.206,.44,262,gold,.089);c.steam[0]={.214,.534,.181,.35};break;
        case Pinwheel:case Safe:petals(41,1.15,false);dust(108,.43,0xffc58f,27);break;
        case Hospital:flakes(578,74,44,.76,true);glow(.859,.132,223,gold,.144);break;
        case Corridor:flakes(574,74,44,.76,true);glow(.277,.017,284,gold,.128);c.light.x=.923;break;
        case Clasp:case Jungle:{
            c.light.x=.878;glow(.684,.696,164,gold,.21);
            haze(.393,0xabdfef,.097,-.014);
            for(int i=0;i<710;i++){
                unsigned a=43*i+2011;float k=rnd(a+1),spd=.39+1.32*k;
                float x=fractional(rnd(a+2)-.13*t*spd)*2270-92,y=fractional(rnd(a+3)+t*.93*spd)*1100-100;
                bool lit=x>1210&&x<1710&&y>563;
                spot(air,xy(x,y),.6f+k*.58f,6.f+15.f*k,colour(lit?0xffdc94:0xb3dae1,.13+.21*rnd(a+4)),0,.289);
            }
            break;
        }
        case Ice:flakes(769,71,289,.718);haze(.59,0xe2f6ff,.16,-.08);c.light.x=.869;break;
        case Boots:flakes(412,142,-132,.71);
            for(int i=0;i<362;i++){
                unsigned a=i*61+11;
                float j=age-.082-rnd(a)*.15;if(j<0||j>.8)continue;
                float h=rnd(a+1)*420,dx=signedR(a+2);
                float2 p=uv(.456+.091*dx,.821)+xy(j*dx*491,j*(655*j-233-h));
                float r=.81+5*rnd(a+3);spot(air,p,r,r*.76,colour(0xf6feff,.87*smooth(.68,.31,j)),9,h);
            }break;
        case March:flakes(1191,117,-239,.779);haze(.469,0xe2eff4,.09,-.044);glow(.107,.314,92,gold,.28);c.light.x=.88;break;
        case Sentry:case Reading:flakes(id==Reading?190:435,97,-162,.638);
            glow(id==Reading?.021:.976,.295,202,0xffb365,.158);break;
        case Paper:flakes(102,91,-80,.451);glow(.126,.06,293,gold,.106);break;
        case Window:case Sleeping:flakes(352,62,33,.76,true);glow(id==Window?.177:.192,.247,285,gold,.141);
            if(id==Sleeping)c.light.x=.978-.216*u;break;
        case Crane:flakes(552,73,32,.75,true);glow(.062,.152,268,gold,.144);c.steam[0]={.749,.779,.211,.15};break;
        case Comfort: glow(.39,.452,327,gold,.095);dust(78,.341,0xffcc93,31);break;
        case Call:dust(41,.34,0xffbe77,24);glow(.528,.441,252,gold,.091);break;
        case Coast:case Isle:{
            bool coast=id==Coast;
            float k=.5+.5*sinf(1.32*t);
            float wave=.5+.5*sinf(3.47*t);
            float2 source=coast?uv(.111,.462):uv(.929,.237);
            float alpha=coast?.147f:.2f+.35f*k;
            spot(light,source,coast?74:160,coast?46:147,colour(gold,alpha),1);
            if(!coast) {
                float rad=.067+.176*sinf(1.05*t);
                float2 ray=spin(xy(-1,0),rad);
                spot(light,source+ray*1050.f,1050,315,colour(0xffdb91,.198+.134*k),12,rad,0,t*.146);
                spot(light,source,37+54*k,37+54*k,colour(0xffedb4,.69),6);
            }
            float2 q=coast?uv(.283,.812):uv(.711,.663);
            if(!coast)glow(.181,.459,44,0xffb842,.134+.178*wave);
            for(int i=0;i<439;i++){
                unsigned a=i*67+193;float d=rnd(a),j=fractional(t*.629+rnd(a+1)*.52+d*.076);
                float r=1.1+2.6*d;
                float2 p=q+xy(j*(289*signedR(a+3)-107)+111*signedR(a+4),j*(790*j-348-399*d)-81*signedR(a+5));
                spot(air,p,r*.57,r,colour(0xc4e4dd,(coast?.13:.49)*smooth(.94,.28,j)*(.31+.69*wave)),2,.83+j,.53);
            }
            break;
        }
        case Desert:stars(97,.301,.577);haze(.764,0xf1c17f,.194,.059);glow(.846,.698,61,gold,.29);
            for(int i=0;i<780;i++){
                float speed=.141+.236*rnd(i*31),x=fractional(rnd(i+2559)+speed*t),y=.71+.33*rnd(i+88)-.134*x+.046*sin(2*t+i+9*x);
                spot(air,uv(x,y),3+21*speed,.8,colour(0xf3b773,.194),7,-.053);
            }break;
        case Guard:flakes(254,51,-51,.54);haze(.644,0xa6cae6,.198,-.017);stars(123,.34,.59);glow(.134,.13,82,gold,.13);break;
        case Return:c.light.y=smooth(.05,.86,u);stars(141,.484,.687);flakes(176,52,35,.46);break;
        case Tower:glow(.068,.208,306,gold,.13);dust(133,.39,0xffebba,29);break;
        case Night:flakes(239,44,26,.59);glow(.143,.818,112,gold,.314);glow(.941,.45,56,0xffc877,.135+.187*smooth(292.29,292.54,t));
            stars(236,.42,.92);c.light.x=.96;break;
        default:break;
    }
    if(id==Prologue||id==Viaduct||id==River||id==EmptyBridge||id==City||id==Night||id==Panorama||id==Pool){
        int n=id==Pool?213:105;
        for(int i=0;i<n;i++){
            float x=rnd(99*i+52),y=.883+.117*rnd(99*i+93);
            if(id==Prologue&&x<.617)continue;
            if(id==Panorama&&(x<.52||x>.79))continue;
            if(id==City&&x<.37)continue;
            if(id==Night&&(x>.785||x<.079))continue;
            if(id==Pool)y=rnd(99*i+65);
            float s=(t*(2.31+2.93*rnd(i+1))+i*13.1),v=.5+.5*sinf(s);
            float2 p=uv(x+.006*cos(s*.62),y+.003*sin(s*.53));
            float a=id==Pool?.159:(id==Night?.104:.236);
            if((id==River||id==City)&&f<25810)a=.064;
            spot(air,p,4+14*rnd(i+412),.39+1.48*v,colour(i%4?0xffca70:0xb1e8fc,a*v*v),7,.015*sinf(s),0,s);
        }
    }
}
