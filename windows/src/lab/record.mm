#import <AVFoundation/AVFoundation.h>
#import <AppKit/AppKit.h>
#define GL_SILENCE_DEPRECATION
#import <OpenGL/gl.h>
#include <string>
#include <memory>
#include <chrono>
#include <thread>
#include <stdexcept>

void revealRun(const char* path){
 @autoreleasepool {[[NSWorkspace sharedWorkspace] openURL:[NSURL fileURLWithPath:[NSString stringWithUTF8String:path]]];}
}
void finishGPU(){glFinish();}
struct Encoder{
 AVAssetWriter* writer;
 AVAssetWriterInput* stream;
 AVAssetWriterInputPixelBufferAdaptor* adapter;
 int w,h,n=0;
 void require(bool ok,const char* text){
  if(!ok)throw std::runtime_error(std::string(text)+": "+(writer.error.localizedDescription.UTF8String?:"AVFoundation"));
 }
};
void* startMovie(const char* file,int w,int h){
 @autoreleasepool {
  auto p=std::make_unique<Encoder>();p->w=w;p->h=h;
  NSURL* path=[NSURL fileURLWithPath:[NSString stringWithUTF8String:file]];
  p->writer=[[AVAssetWriter alloc]initWithURL:path fileType:AVFileTypeMPEG4 error:nil];
  p->stream=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:@{
    AVVideoCodecKey:AVVideoCodecTypeH264,AVVideoWidthKey:@(w),AVVideoHeightKey:@(h),
    AVVideoCompressionPropertiesKey:@{AVVideoAverageBitRateKey:@(8000000),AVVideoMaxKeyFrameIntervalKey:@(30)}}];
  p->adapter=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:p->stream sourcePixelBufferAttributes:@{
   (NSString*)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
   (NSString*)kCVPixelBufferWidthKey:@(w),(NSString*)kCVPixelBufferHeightKey:@(h)}];
  p->require([p->writer canAddInput:p->stream],"Cannot add H.264 stream");
  [p->writer addInput:p->stream];
  p->require([p->writer startWriting],"Cannot open movie");
  [p->writer startSessionAtSourceTime:kCMTimeZero];
  return p.release();
 }
}
void pushMovie(void* handle,const unsigned char* pixels,int w,int h){
 @autoreleasepool {
  auto& enc=*static_cast<Encoder*>(handle);
  enc.require(w==enc.w&&h==enc.h,"Window was resized");
  for(int j=0;!enc.stream.readyForMoreMediaData;j++){
   enc.require(j<15000&&enc.writer.status==AVAssetWriterStatusWriting,"Encoder not ready");
   std::this_thread::sleep_for(std::chrono::milliseconds(2));
  }
  CVPixelBufferRef buffer=nullptr;
  enc.require(CVPixelBufferPoolCreatePixelBuffer(kCFAllocatorDefault,enc.adapter.pixelBufferPool,&buffer)==kCVReturnSuccess,"Video buffer");
  CVPixelBufferLockBaseAddress(buffer,0);
  for(int y=0;y<h;y++){
   auto* dst=(unsigned char*)CVPixelBufferGetBaseAddress(buffer)+y*CVPixelBufferGetBytesPerRow(buffer);
   for(int x=0;x<w;x++,pixels+=4,dst+=4){
    dst[0]=pixels[2];dst[1]=pixels[1];dst[2]=pixels[0];dst[3]=255;
   }
  }
  CVPixelBufferUnlockBaseAddress(buffer,0);
  bool ok=[enc.adapter appendPixelBuffer:buffer withPresentationTime:CMTimeMake(enc.n++,30)];
  CVPixelBufferRelease(buffer);enc.require(ok,"H.264 frame");
 }
}
void endMovie(void* handle,bool save){
 @autoreleasepool {
  std::unique_ptr<Encoder> enc(static_cast<Encoder*>(handle));
  if(!save){[enc->writer cancelWriting];return;}
  [enc->stream markAsFinished];
  dispatch_semaphore_t done=dispatch_semaphore_create(0);
  [enc->writer finishWritingWithCompletionHandler:^{dispatch_semaphore_signal(done);}];
  auto result=dispatch_semaphore_wait(done,dispatch_time(DISPATCH_TIME_NOW,30*NSEC_PER_SEC));
  enc->require(!result&&enc->writer.status==AVAssetWriterStatusCompleted,"Cannot finish recording");
 }
}
