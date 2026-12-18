#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <CoreText/CoreText.h>
#include <png.h>
#include <unistd.h>
#include <cstdio>
#include <cstdlib>
#include <cassert>
#include <cmath>
#include <algorithm>
#include <array>
#include <memory>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#include <map>
#include <chrono>
#include "film.h"
using namespace std;
#include "stage.h"

static void check(bool ok, const string &message) {
    if(!ok){ fprintf(stderr,"%s\n",message.c_str()); exit(1); }
}
static void metalError(NSError *error) {
    if(error) check(false,[[error localizedDescription] UTF8String]);
}
static id<MTLDevice> gpu;
static id<MTLCommandQueue> metalQueue;
static id<MTLLibrary> library;
static id<MTLRenderPipelineState> backdrop, brushes, forms;
static id<MTLComputePipelineState> yuv, proof;
static int width, height;
static id<MTLTexture> attach(MTLPixelFormat fmt,int w,int h,MTLTextureUsage use,bool pyramid=false){
    auto desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt width:w height:h mipmapped:pyramid];
    desc.usage=use;
    if(use & MTLTextureUsageRenderTarget) desc.storageMode=MTLStorageModePrivate;
    id<MTLTexture> tex=[gpu newTextureWithDescriptor:desc];
    check(tex!=nil,"Metal texture allocation failed");return tex;
}
static id<MTLTexture> upload(const void *bytes,int w,int h,bool pyramid=false) {
    id<MTLTexture> tex=attach(MTLPixelFormatRGBA8Unorm,w,h,MTLTextureUsageShaderRead,pyramid);
    [tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:bytes bytesPerRow:w*4];
    if(pyramid){
        id<MTLCommandBuffer> cb=[metalQueue commandBuffer];
        id<MTLBlitCommandEncoder> blit=[cb blitCommandEncoder];
        [blit generateMipmapsForTexture:tex];
        [blit endEncoding];[cb commit];[cb waitUntilCompleted];metalError(cb.error);
    }
    return tex;
}
static map<string,id<MTLTexture>> art;
static id<MTLTexture> picture(string name){
    auto it=art.find(name);if(it!=art.end())return it->second;
    string filename="production/assets/"+name+".png";
    png_image data{};data.version=PNG_IMAGE_VERSION;
    check(png_image_begin_read_from_file(&data,filename.c_str()),"Missing PNG "+filename);
    data.format=PNG_FORMAT_RGBA;
    vector<unsigned char> rgba(PNG_IMAGE_SIZE(data));
    check(png_image_finish_read(&data,nullptr,rgba.data(),0,nullptr),"PNG decode failed "+filename);
    bool small=(name=="runnercel"||name=="boycel"||name=="climbcel"||name=="doctorcel"||name=="girlcel");
    auto tex=upload(rgba.data(),data.width,data.height,small);png_image_free(&data);
    art.emplace(name,tex);return tex;
}
static id<MTLTexture> lettering(){
    const int w=2048,h=272;
    vector<unsigned char> pix(w*h*4,0);
    auto space=CGColorSpaceCreateDeviceRGB();
    auto ctx=CGBitmapContextCreate(pix.data(),w,h,8,4*w,space,kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
    auto url=[NSURL fileURLWithPath:@"/Library/Fonts/Crimson-Roman.otf"];
    auto provider=CGDataProviderCreateWithURL((__bridge CFURLRef)url);
    CGFontRef font=provider?CGFontCreateWithDataProvider(provider):nullptr;
    CTFontRef face=font?CTFontCreateWithGraphicsFont(font,177,nil,nil):CTFontCreateWithName(CFSTR("Baskerville"),177,nil);
    NSDictionary *attributes=@{(__bridge id)kCTFontAttributeName:(__bridge id)face,
        (__bridge id)kCTKernAttributeName:@38.0,(__bridge id)kCTForegroundColorFromContextAttributeName:@YES};
    auto string=[[NSAttributedString alloc] initWithString:@"Bustling Life" attributes:attributes];
    auto line=CTLineCreateWithAttributedString((__bridge CFAttributedStringRef)string);
    CGContextSetRGBFillColor(ctx,1,1,1,1);
    CGRect bounds=CTLineGetImageBounds(line,ctx);
    CGContextSetTextPosition(ctx,w*.5-CGRectGetMidX(bounds),h*.5-CGRectGetMidY(bounds));
    CTLineDraw(line,ctx);CGContextRelease(ctx);CGColorSpaceRelease(space);
    CFRelease(line); CFRelease(face);
    if(font) CGFontRelease(font); if(provider)CGDataProviderRelease(provider);
    return upload(pix.data(),w,h);
}
static id<MTLRenderPipelineState> graphics(NSString *v,NSString *f,bool blend){
    MTLRenderPipelineDescriptor *p=[MTLRenderPipelineDescriptor new];
    p.vertexFunction=[library newFunctionWithName:v];p.fragmentFunction=[library newFunctionWithName:f];
    auto attachment=p.colorAttachments[0];attachment.pixelFormat=MTLPixelFormatRGBA16Float;
    if(blend){
        attachment.blendingEnabled=YES; attachment.sourceRGBBlendFactor=MTLBlendFactorOne;
        attachment.sourceAlphaBlendFactor=MTLBlendFactorOne;
        attachment.destinationRGBBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
        attachment.destinationAlphaBlendFactor=MTLBlendFactorOneMinusSourceAlpha;
    }
    NSError *err=nil;
    auto out=[gpu newRenderPipelineStateWithDescriptor:p error:&err];metalError(err);return out;
}
static id<MTLComputePipelineState> compute(NSString *name){
    NSError *err=nil;auto pipe=[gpu newComputePipelineStateWithFunction:[library newFunctionWithName:name] error:&err];metalError(err);return pipe;
}
static id<MTLTexture> canvas[2],lightField,title,english;
static void initMetal(){
    gpu=MTLCreateSystemDefaultDevice();check(gpu!=nil,"Metal device unavailable");
    metalQueue=[gpu newCommandQueue];
    fprintf(stderr,"Painting %dx%d, %s\n",width,height,gpu.name.UTF8String);
    NSError *err=nil;
    NSString *src=[NSString stringWithContentsOfFile:@"production/src/paint.metal" encoding:NSUTF8StringEncoding error:&err];metalError(err);
    NSString *header=[NSString stringWithContentsOfFile:@"production/src/film.h" encoding:NSUTF8StringEncoding error:&err];metalError(err);
    header=[header stringByReplacingOccurrencesOfString:@"#pragma once" withString:@""];
    src=[src stringByReplacingOccurrencesOfString:@"#include \"film.h\"" withString:header];
    NSString *acting=[NSString stringWithContentsOfFile:@"production/src/expression.metal" encoding:NSUTF8StringEncoding error:&err];metalError(err);
    src=[src stringByReplacingOccurrencesOfString:@"#include \"expression.metal\"" withString:acting];
    library=[gpu newLibraryWithSource:src options:nil error:&err];
    if(!library)metalError(err);
    backdrop=graphics(@"fullScreen",@"background",false);
    brushes=graphics(@"spriteVertex",@"spriteFragment",true);
    forms=graphics(@"meshVertex",@"meshFragment",true);
    proof=compute(@"toRGB");yuv=compute(@"toP010");
    for(auto &c:canvas)c=attach(MTLPixelFormatRGBA16Float,width,height,MTLTextureUsageShaderRead|MTLTextureUsageRenderTarget);
    lightField=attach(MTLPixelFormatRGBA16Float,width,height,MTLTextureUsageShaderRead|MTLTextureUsageRenderTarget);
    title=picture("title");english=lettering();
}
static id<MTLRenderCommandEncoder> pass(id<MTLCommandBuffer> buf,id<MTLTexture> out){
    MTLRenderPassDescriptor *d=[MTLRenderPassDescriptor renderPassDescriptor];auto a=d.colorAttachments[0];
    a.texture=out;a.loadAction=MTLLoadActionClear;a.storeAction=MTLStoreActionStore;
    a.clearColor=MTLClearColorMake(0,0,0,0);return [buf renderCommandEncoderWithDescriptor:d];
}
struct Stream {
    id<MTLBuffer> buf=nil;size_t cap=0;
    void send(id<MTLRenderCommandEncoder> enc,const void *ptr,size_t bytes) {
        if(bytes>cap){cap=bytes+65536;buf=[gpu newBufferWithLength:cap options:MTLResourceStorageModeShared];}
        check(buf!=nil,"vertex memory exhausted");memcpy(buf.contents,ptr,bytes);[enc setVertexBuffer:buf offset:0 atIndex:0];
    }
};
struct Slot {
    Stream lights[2],air[2],figure[2];
    id<MTLBuffer> result=nil;
    id<MTLCommandBuffer> work=nil;
    int frame=0;
};
static void spriteDraw(id<MTLRenderCommandEncoder> enc,const vector<Particle>& a,Stream& stream){
    if(a.empty())return;
    [enc setRenderPipelineState:brushes];stream.send(enc,a.data(),sizeof(Particle)*a.size());
    [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:a.size()];
}
static void scenePass(int index,int f,Slot& slot,int stage){
    const Cut &cut=cuts[index];
    auto tex=picture(cut.art);
    Stage s(index,f,(float)tex.width/tex.height);
    s.animate();
    auto enc=pass(slot.work,lightField);
    spriteDraw(enc,s.light,slot.lights[stage]);[enc endEncoding];
    enc=pass(slot.work,canvas[stage]);
    [enc setRenderPipelineState:backdrop];
    [enc setFragmentBytes:&s.c length:sizeof(Scene) atIndex:0];
    [enc setFragmentTexture:tex atIndex:0];[enc setFragmentTexture:lightField atIndex:1];
    [enc setFragmentTexture:title atIndex:2];[enc setFragmentTexture:english atIndex:3];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    if(!s.mesh.empty()){
        [enc setRenderPipelineState:forms];slot.figure[stage].send(enc,s.mesh.data(),s.mesh.size()*sizeof(InkPoint));
        [enc setFragmentTexture:s.sheet?picture(s.sheet):tex atIndex:4];
        [enc setFragmentTexture:s.sheet2?picture(s.sheet2):tex atIndex:5];
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:s.mesh.size()];
    }
    spriteDraw(enc,s.air,slot.air[stage]);[enc endEncoding];
}
static void submit(Slot& slot,int f,bool still){
    slot.frame=f;
    if(!slot.result)slot.result=[gpu newBufferWithLength:width*height*(still?4:3) options:MTLResourceStorageModeShared];
    slot.work=[metalQueue commandBuffer];
    int i=shotAt(f);
    float amt=cuts[i].blend?smooth(0,cuts[i].blend,(f-cuts[i].start)/120.f):1;
    bool both=i>0&&amt<1;
    if(both)scenePass(i-1,f,slot,0);
    scenePass(i,f,slot,both?1:0);
    const float t=f/120.f;
    Mix param{{both?amt:0,smooth(0,1.22f,t)*(1-smooth(292.8f,296.407f,t)),t,(float)cuts[i].wipe}};
    auto enc=[slot.work computeCommandEncoder];
    [enc setComputePipelineState:still?proof:yuv];
    [enc setTexture:canvas[0] atIndex:0];[enc setTexture:canvas[both?1:0] atIndex:1];
    [enc setBytes:&param length:sizeof(Mix) atIndex:0];
    [enc setBuffer:slot.result offset:0 atIndex:1];
    [enc dispatchThreads:MTLSizeMake(width/2,height/2,1) threadsPerThreadgroup:MTLSizeMake(16,8,1)];
    [enc endEncoding];[slot.work commit];
}
static void receive(Slot& slot,const string &dir){
    if(!slot.work)return;
    [slot.work waitUntilCompleted];metalError(slot.work.error);
    if(!dir.empty()){
        char name[64];snprintf(name,64,"/%05d.png",slot.frame);
        png_image png{};png.version=PNG_IMAGE_VERSION;png.width=width;png.height=height;png.format=PNG_FORMAT_RGBA;
        check(png_image_write_to_file(&png,(dir+name).c_str(),0,slot.result.contents,0,nullptr),"Cannot write proof");
        png_image_free(&png);
    }else{
        size_t n=width*height*3;
        check(fwrite(slot.result.contents,1,n,stdout)==n,"Video pipe interrupted");
    }
    slot.work=nil;
}
int main(int argc,char **argv){@autoreleasepool{
    readScore();
    if(argc<3)return 2;
    bool still=string(argv[1])=="proof";
    vector<int> frames;
    width=atoi(argv[2]);height=width*3/7;
    check(width>=336&&width%14==0,"width must be a multiple of 14");
    if(still){
        if(argc<5)return 2;
        for(int i=4;i<argc;i++){
            if(string(argv[i])=="all"){for(size_t k=0;k+1<cuts.size();k++) frames.push_back((cuts[k].start+cuts[k+1].start)/2);}
            else frames.push_back(atoi(argv[i]));
        }
    }else{
        check(argc==6&&string(argv[1])=="frames","Usage: painter frames width in out step");
        int first=atoi(argv[3]),end=atoi(argv[4]),step=atoi(argv[5]);
        check(first>=0&&first<end&&end<=35570&&step>0,"invalid frame range");
        for(int f=first;f<end;f+=step)frames.push_back(f);
    }
    initMetal();
    array<Slot,3> ring;
    auto start=chrono::steady_clock::now();
    for(size_t i=0;i<frames.size()+ring.size();i++)@autoreleasepool{
        auto &slot=ring[i%ring.size()];receive(slot,still?argv[3]:"");
        if(i<frames.size()){
            check(frames[i]>=0&&frames[i]<35570,"out of bounds");
            submit(slot,frames[i],still);
            if(i&&i%360==0){
                double sec=chrono::duration<double>(chrono::steady_clock::now()-start).count();
                fprintf(stderr,"frame %d, %zu of %zu, %.1f fps\n",frames[i],i,frames.size(),i/sec);
            }
        }
    }
    fprintf(stderr,"Finished %zu frames in %.2fs\n",frames.size(),chrono::duration<double>(chrono::steady_clock::now()-start).count());
    return 0;
}}
