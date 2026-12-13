// Positions are the fraction of available overscan to the left/above a shot.
// frame 0 is WAV sample 0. The musical clock advances by 800 samples per frame.
struct Camera { float zoom, x, y; };
struct Cut {
    int start;
    Plate id;
    const char *art;
    Camera from, to;
    float blend=0;
    int wipe=0;
};
const vector<Cut> cuts={
    // Overture: the little town, an inscription in light, looking up at lanterns.
    {0,Prologue,"00",{1.105,.46,.25},{1.001,.40,.82}},
    {1668,Lamps,"clear",{1.14,.08,.18},{1.035,.65,.82},.76,1},
    {2348,Street,"01",{1.08,.10,.30},{1.255,.73,.32}},
    {2988,Ink,"inkplate",{1.175,.34,.625},{1.095,.89,.72}},
    {3415,Peach,"blossom",{1.18,.37,.22},{1.03,.80,.59},.42,1},
    {3841,Trees,"flowers",{1.17,.03,.66},{1.12,.95,.38}},
    {4481,Nuts,"04",{1.065,.23,.55},{1.24,.68,.61}},
    {4908,Girl,"05",{1.144,.31,.24},{1.021,.46,.24},.36},
    {5548,Gift,"giftplate",{1.014,.893,.29},{1.182,.684,.358}},
    {6188,Pool,"water",{1.11,.30,.53},{1.028,.62,.56},.54,2},
    {6828,EmptyBridge,"span",{1.102,.08,.86},{1.174,.89,.315},.43},
    {7468,Drum,"drum",{1.19,.65,.72},{1.028,.51,.64}},
    {7894,Lion,"lionplate",{1.085,.02,.66},{1.045,.92,.13}},
    {8319,Viaduct,"viaduct",{1.18,.04,.49},{1.019,.935,.76}},
    {8962,Door,"doorplate",{1.121,.209,.68},{1.084,.886,.56},.43},
    // Reunion. The bowl at the empty seat cuts to the unfinished hospital meal.
    {9601,Fold,"10",{1.142,.75,.45},{1.034,.23,.58}},
    {10241,Tea,"11",{1.057,.32,.49},{1.208,.739,.64}},
    {10668,Table,"12",{1.205,.668,.38},{1.004,.58,.47}},
    {11521,Serving,"14",{1.042,.59,.39},{1.207,.36,.68}},
    {12161,Bowl,"bowlplate",{1.264,.52,.51},{1.015,.285,.546},.44},
    // Bar 60. Outside her window. Follow the footfall into distant landscapes.
    {12801,Corridor,"officeplate",{1.154,.451,.691},{1.023,.79,.324}},
    {13121,Hospital,"med",{1.082,.78,.78},{1.12,.28,.43}},
    {13548,Patrol,"market",{1.21,.065,.43},{1.078,.89,.613}},
    {14081,Pinwheel,"twirl",{1.10,.12,.32},{1.116,.883,.61}},
    {14508,Safe,"bluelamp",{1.08,.53,.55},{1.155,.69,.43}},
    {14827,Jungle,"jungle",{1.165,.92,.78},{1.038,.11,.16}},
    {15254,Ice,"ice",{1.044,.56,.54},{1.044,.56,.54}},
    {15681,Boots,"isolate",{1.048,.75,.78},{1.19,.47,.61}},
    {15787,March,"march",{1.024,.38,.61},{1.024,.38,.61}},
    // Rubato. Face, letter, reverse shot. Allow rests and level horizons.
    {16231,Reading,"read",{1.013,.38,.57},{1.18,.22,.38},.51},
    {17152,Paper,"postcard",{1.14,.446,.65},{1.024,.645,.51}},
    {18069,Window,"windowplate",{1.081,.609,.45},{1.235,.747,.53},1.12},
    {18998,Crane,"missing",{1.135,.414,.58},{1.015,.759,.69},.92},
    {19688,Call,"call",{1.052,.78,.43},{1.237,.545,.46}},
    {20384,Coast,"coastletter",{1.164,.67,.62},{1.038,.54,.42},.68},
    {21070,Isle,"island",{1.097,.87,.53},{1.016,.45,.59},.7},
    {21753,Desert,"sand",{1.026,.39,.48},{1.026,.39,.48},1.14},
    {22455,Sentry,"sentry",{1.012,.48,.44},{1.266,.686,.325},.64},
    {23142,Guard,"moon",{1.035,.55,.56},{1.035,.55,.56}},
    {23636,Return,"00",{1.168,.57,.89},{1.063,.51,.77},1.05},
    // Accelerando. Wind, clockwork, eyes. No luminous projectile before bar 117.
    {24001,Trees,"flowers",{1.221,.76,.58},{1.084,.415,.51}},
    {24233,Station,"station",{1.145,.19,.558},{1.11,.81,.58}},
    {24473,Pinwheel,"twirl",{1.475,.92,.78},{1.242,.61,.46}},
    {24703,Drum,"drum",{1.053,.11,.42},{1.278,.71,.714}},
    {24918,Clasp,"handclasp",{1.132,.255,.572},{1.013,.74,.49}},
    {25156,Comfort,"care",{1.174,.294,.375},{1.006,.391,.735}},
    {25370,Tower,"clock",{1.038,.5,.5},{1.274,.50,.52}},
    {25595,Sentry,"sentry",{1.447,.649,.22},{1.61,.664,.232}},
    {25756,River,"river",{1.059,.501,.94},{1.014,.534,.16}},
    // Fireworks. A wide view, a face, the reverse shore and back into the sky.
    {26664,Family,"family",{1.174,.04,.878},{1.014,.43,.66}},
    {27303,Eaves,"roof",{1.021,.51,.59},{1.172,.425,.226}},
    {27943,Eye,"eye",{1.148,.50,.641},{1.002,.428,.480}},
    {28370,City,"urban",{1.111,.11,.65},{1.002,.50,.505}},
    {29010,Ward,"ward",{1.05,.86,.70},{1.135,.30,.41}},
    {29437,River,"river",{1.035,.275,.38},{1.267,.56,.458}},
    {30077,Pool,"water",{1.018,.711,.484},{1.175,.38,.594},.33,2},
    {30716,Family,"family",{1.035,.54,.39},{1.149,.155,.63}},
    {31357,Panorama,"finale",{1.243,.58,.49},{1.003,.57,.57}},
    {32289,River,"river",{1.042,.41,.373},{1.048,.54,.872},.99},
    // The last high D and low D are separated by a full breath.
    {32583,Message,"phone",{1.039,.472,.325},{1.206,.697,.411},.52},
    {32965,Sleeping,"restplate",{1.192,.73,.631},{1.021,.54,.415},.93},
    {33818,Guard,"moon",{1.22,.85,.593},{1.037,.715,.46},1.32},
    {34675,Night,"silent",{1.104,.115,.763},{1.001,.457,.57},.81},
    {35570,Night,"silent",{1,.5,.5},{1,.5,.5}}
};
int shotAt(int f){
    return int(upper_bound(cuts.begin(),cuts.end(),f,[](int t,const Cut& c){return t<c.start;})-cuts.begin())-1;
}
