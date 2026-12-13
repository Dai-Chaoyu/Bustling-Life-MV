#pragma once
#ifdef __METAL_VERSION__
#include <metal_stdlib>
using namespace metal;
#else
#include <simd/simd.h>
using float2=simd_float2;
using float3=simd_float3;
using float4=simd_float4;
#endif
// All coordinates used by the animators are on a 2100 x 900 stage.
enum Plate {
    Prologue,Lamps,Street,Ink,Trees,Peach,Nuts,Girl,Gift,Pool,Lion,Bridge,Door,
    Fold,Tea,Table,Serving,Bowl,Patrol,Safe,Hospital,Corridor,March,Sentry,Paper,
    Window,Call,Crane,Guard,Drum,Tower,River,Family,Eaves,Eye,City,
    Panorama,Sleeping,Return,Night,EmptyBridge,Pinwheel,Jungle,Isle,Coast,
    Ice,Boots,Desert,Reading,Ward,Clasp,Comfort,Message,Viaduct,Station
};
struct Scene {
    float4 crop;   // normalised origin, extent
    float4 clock;  // global time, shot time, camera progress, plate number
    float4 music;  // recording RMS, spectral flux, treble, bass
    float4 sync;   // beat emphasis, high keys, low keys, chord size
    float4 light;  // exposure, dusk, firework illumination, colour temperature
    float4 steam[3];
};
struct Particle {
    float4 box;    // centre x/y, radii
    float4 colour; // RGB and opacity
    float4 kind;   // rotation, brush, softness, phase
};
struct InkPoint {
    float4 xyuv;
    float4 colour;
    float4 style;
};
struct Mix {
    float4 f;      // dissolve, master fade, global seconds, brush transition type
};
