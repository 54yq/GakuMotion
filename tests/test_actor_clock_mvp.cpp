#include <windows.h>
#include "GkLivePhysicsClockPolicy.hpp"
#include "GkLiveWindLeasePolicy.hpp"
#include "GkLiveArmSnapshotSchedule.hpp"
#include <array>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <cstdint>
#include <limits>
#include <string>
#include <vector>
#include <algorithm>
#include "GkExactMethod.hpp"
namespace GakuMotion {
struct Core {
 uintptr_t liveOwnerToken{42};int liveOwnerScene{7};bool liveViewingConfirmed{true},liveTakeoverActive{},liveTakeoverFault{},liveActorClockFault{},liveActorClockAvailable{};
 struct {bool confirmed{true},paused{true};}liveObservation;
 std::string liveActorClockNotice;
 static Core& Instance(){static Core c;return c;}
};
}
HMODULE g_gameAssembly{};
bool internalMissing{},internalThrows{},publicThrows{},throwPastEnd{},invalidOutput{};int publicReads{},outputCount=1,foreignIndex=-1,nonAnimationIndex=-1;
bool gameClipFixture{}, mixedBranch{};
int emptyOutputIndex=-1, invalidOutputSourceIndex=-1;
bool emptyInput{}, detached{}, rejectPort{}, failDisconnect{}, failReconnect{};
float edgeWeight=.75f;
unsigned char emptyHandleVersion=0;
void* g_animatorKlass=reinterpret_cast<void*>(99);
void* HelperGetActorAnimator(void*){return reinterpret_cast<void*>(2);}
void* FindClass(const char*,const char*,const char* name){
 if(!std::strcmp(name,"PlayableOutputHandle"))return reinterpret_cast<void*>(33);
 if(!std::strcmp(name,"PlayableHandle"))return reinterpret_cast<void*>(31);
 if(!std::strcmp(name,"AnimationClipPlayable"))return reinterpret_cast<void*>(34);
 if(!std::strcmp(name,"MotionClipPlayable"))return gameClipFixture?reinterpret_cast<void*>(37):nullptr;
 if(!std::strcmp(name,"ClipParam"))return reinterpret_cast<void*>(38);
 return reinterpret_cast<void*>(1);
}
namespace GroundShadowProbeBootstrap {
struct Metadata {
 void* (*classFromType)(void*)=+[](void* type){return type;};
 const void* Find(void* owner,const char* name,bool,GakuMotion::ExactMethodMetadata::Type,std::initializer_list<GakuMotion::ExactMethodMetadata::Type>) const {
  if(owner==reinterpret_cast<void*>(33)&&!std::strcmp(name,"IsValid"))return reinterpret_cast<void*>(11);
  if(!std::strcmp(name,"op_Explicit"))return reinterpret_cast<void*>(12);
  if(!std::strcmp(name,"GetTarget"))return reinterpret_cast<void*>(13);
  const char* isolationNames[]{"GetOutputHandle","ConnectInternal","DisconnectInternal","GetInputWeightFromIndex","SetInputWeightFromIndex"};
  for(uintptr_t i=0;i<5;++i)if(!std::strcmp(name,isolationNames[i]))return reinterpret_cast<void*>(i+40);
  const char* loopNames[]{"GetRootPlayableCount","GetTime","GetRootPlayableInternal","GetInputCount","GetInputHandle","SetTime","SetDone"};
  for(uintptr_t i=0;i<7;++i)if(!std::strcmp(name,loopNames[i]))return reinterpret_cast<void*>(i+14);
  const char* clipNames[]{"GetSourcePlayable","GetPlayableType","GetDuration","GetSpeed","GetTimeWrapMode","IsDone","SetSpeed","SetTimeWrapMode",
   "GetScriptInstance","get_length","get_animationLength"};
  for(uintptr_t i=0;i<11;++i)if(!std::strcmp(name,clipNames[i]))return reinterpret_cast<void*>(i+21);
  const char* names[]{"IsValid","IsPlaying","GetTimeUpdateMode","SetTimeUpdateMode","Play","Stop","GetOutputInternal","GetOutput","GetHandle","IsNull"};
  for(uintptr_t i=0;i<10;++i)if(!std::strcmp(name,names[i]))return i==6&&internalMissing?nullptr:reinterpret_cast<void*>(i+1);
  return nullptr;
 }
};struct Api {Metadata method;};inline Api Resolve(HMODULE){return {};}}
int FakeValueSize(void*,uint32_t* align){*align=8;return 16;}
void* FakeClassFromType(void* type){return type;}
FARPROC FakeGetProcAddress(HMODULE,const char* name){
 if(!std::strcmp(name,"il2cpp_class_value_size"))return reinterpret_cast<FARPROC>(&FakeValueSize);
 if(!std::strcmp(name,"il2cpp_class_from_system_type"))return reinterpret_cast<FARPROC>(&FakeClassFromType);
 return nullptr;
}
int modeValue=3,playingValue=0,validValue=1,reply{};bool failPlay{},failStop{};int writes{};
double times[]{145.0,145.0}; bool failNodeRead{},failNodeWrite{};int nodeWrites{};
double clipTime=1.0, clipDuration=4.0, clipSpeed=1.5;
int clipWrap=1, clipDone=0, clipWrites=0;
bool failParkTime{};
double wrapperTime=2.0, wrapperSpeed=1.25, wrapperLength=8.0;
float wrapperAnimationLength=9.0f;
int wrapperWrap=1, wrapperDone=0;
void* HandleReply(unsigned char id, unsigned char version=0){
 static std::array<unsigned char,16> handle{};
 handle[0]=id;
 handle[sizeof(uintptr_t)]=version;
 return handle.data();
}
void* Invoke(const void* m,void* self,void** args,void** ex){
 *ex=nullptr;
 switch(reinterpret_cast<uintptr_t>(m)){
 case 40:return HandleReply(detached?0:rejectPort?8:mixedBranch?5:gameClipFixture?4:2);
 case 41:reply=!failReconnect;if(reply)detached=false;return &reply;
 case 42:detached=true;edgeWeight=0;if(failDisconnect)*ex=reinterpret_cast<void*>(1);break;
 case 43:return &edgeWeight;
 case 44:edgeWeight=*static_cast<float*>(args[1]);break;
 case 1:reply=*static_cast<unsigned char*>(self)==9?0:validValue;return &reply;
 case 2:reply=playingValue;return &reply;
 case 3:reply=modeValue;return &reply;
 case 4:++writes;modeValue=*static_cast<int*>(args[0]);break;
 case 5:++writes;if(failPlay){*ex=reinterpret_cast<void*>(1);break;}playingValue=1;break;
 case 6:++writes;if(failStop){*ex=reinterpret_cast<void*>(1);break;}playingValue=0;break;
 case 7:if(internalThrows){*ex=reinterpret_cast<void*>(1);break;}reply=*static_cast<int*>(args[0])<outputCount;if(reply)std::memcpy(args[1],args[0],sizeof(int));return &reply;
 case 8:{++publicReads;const int i=*static_cast<int*>(args[0]);if(publicThrows||(throwPastEnd&&i>=outputCount)){*ex=reinterpret_cast<void*>(1);break;}static std::array<unsigned char,16> output{};std::memcpy(output.data(),&i,sizeof(i));return output.data();}
 case 9:return self;
 case 10:{int i{};std::memcpy(&i,self,sizeof(i));reply=i>=outputCount;return &reply;}
 case 11:reply=!invalidOutput;return &reply;
 case 12:{int i{};std::memcpy(&i,args[0],sizeof(i));if(i==nonAnimationIndex){*ex=reinterpret_cast<void*>(1);break;}return args[0];}
 case 13:{int i{};std::memcpy(&i,self,sizeof(i));return reinterpret_cast<void*>(uintptr_t(i==foreignIndex?3:2));}
 case 14:reply=1;return &reply;
 case 15:{if(failNodeRead){*ex=reinterpret_cast<void*>(1);break;}int i{};std::memcpy(&i,self,4);return i<2?&times[i]:i==4?&wrapperTime:&clipTime;}
 case 16:{static std::array<unsigned char,16> h{};return h.data();}
 case 17:{const auto id=*static_cast<unsigned char*>(self);reply=id==2?(emptyInput?2:1):id==0||id==4||(mixedBranch && id==5);return &reply;}
 case 18:{const auto id=*static_cast<unsigned char*>(self);
          if(id==2&&emptyInput&&*static_cast<int*>(args[0])==1)return HandleReply(0,emptyHandleVersion);
          if(id==2) return HandleReply(gameClipFixture?4:detached?0:3);
          if(id==4 && mixedBranch) return HandleReply(5);
          if(id==4 || id==5) return HandleReply(detached?0:3);
          return HandleReply(1);}
 case 19:{const auto id=*static_cast<unsigned char*>(self);const double value=*static_cast<double*>(args[0]);
          if(id==3||id==4){++clipWrites;if(failParkTime){failParkTime=false;*ex=reinterpret_cast<void*>(1);break;}(id==4?wrapperTime:clipTime)=value;}
          else {++nodeWrites;if(failNodeWrite){*ex=reinterpret_cast<void*>(1);break;}times[id]=value;}break;}
 case 20:{const auto id=*static_cast<unsigned char*>(self);if(id==3||id==4){++clipWrites;(id==4?wrapperDone:clipDone)=*static_cast<unsigned char*>(args[0]);}else ++nodeWrites;break;}
 case 21:{const int i=*static_cast<int*>(self);
          if(i==emptyOutputIndex)return HandleReply(0,emptyHandleVersion);
          return HandleReply(i==invalidOutputSourceIndex?9:2);}
 case 22:{const auto id=*static_cast<unsigned char*>(self);
          return id?reinterpret_cast<void*>(uintptr_t(id==3?34:id==4?37:36)):nullptr;}
 case 23:return &clipDuration;
 case 24:return *static_cast<unsigned char*>(self)==4?&wrapperSpeed:&clipSpeed;
 case 25:return *static_cast<unsigned char*>(self)==4?&wrapperWrap:&clipWrap;
 case 26:return *static_cast<unsigned char*>(self)==4?&wrapperDone:&clipDone;
 case 27:(*static_cast<unsigned char*>(self)==4?wrapperSpeed:clipSpeed)=*static_cast<double*>(args[0]);++clipWrites;break;
 case 28:(*static_cast<unsigned char*>(self)==4?wrapperWrap:clipWrap)=*static_cast<int*>(args[0]);++clipWrites;break;
 case 29:return reinterpret_cast<void*>(37);
 case 30:return &wrapperLength;
 case 31:return &wrapperAnimationLength;
 }return nullptr;
}
struct {
 void*(*invoke)(const void*,void*,void**,void**)=Invoke;
 void*(*findField)(void*,const char*)=+[](void*,const char*){return reinterpret_cast<void*>(1);};
 void*(*fieldType)(void*)=+[](void*){return reinterpret_cast<void*>(38);};
 uint32_t(*fieldFlags)(void*)=+[](void*){return uint32_t{0};};
 void(*readField)(void*,void*,void*)=+[](void*,void*,void* out){*static_cast<void**>(out)=reinterpret_cast<void*>(38);};
 void*(*objectClass)(void*)=+[](void* object){return object;};
} g_faceRuntime;
struct {void*(*unbox)(void*)=+[](void* p){return p;};}g_safeBones;
struct {void(*logInfo)(const char*,...){};}g_hostContext;
#define GetProcAddress FakeGetProcAddress
#include "GkLiveActorClockMvp.hpp"
#include "GkMotionPoseStart.hpp"
#undef GetProcAddress
#define CHECK(x) do{if(!(x)){std::printf("FAIL line %d\n",__LINE__);return 1;}}while(0)
struct ClockTest : LiveActorClockMvp { static int Run(){
 MotionPoseStart leader, follower;
 auto* binding=reinterpret_cast<void*>(10);
 leader.Accept(binding,12,2.f,1,false,true);CHECK(leader.Ready(1,false));
 leader.Complete(true,1);leader.Accept(binding,13,2.01f,1.01,false,true);CHECK(!leader.Ready(1.01,false));
 follower.Accept(binding,13,2.f,1.01,false,true);CHECK(follower.Ready(1.01,false));
 leader.Accept(binding,14,5.f,1.02,true,true);CHECK(!leader.Ready(1.02,true));
 leader.Accept(binding,15,6.f,1.03,false,true);CHECK(leader.Ready(1.03,false));
 leader.Complete(false,1.03);CHECK(!leader.Ready(1.04,false));
 CHECK(!leader.Ready(4,false));leader.Accept(binding,16,7.f,4,false,true);CHECK(leader.Ready(4,false));
 leader.Complete(true,4);leader.Accept(reinterpret_cast<void*>(12),17,8.f,5,false,true);CHECK(leader.Ready(5,false));
 using GakuMotion::live_physics_clock::ValidEmptyTrack;
 CHECK(ValidEmptyTrack(1,true,true,1.f));
 CHECK(!ValidEmptyTrack(0,true,true,1.f));
 CHECK(!ValidEmptyTrack(2,true,true,1.f));
 CHECK(!ValidEmptyTrack(1,false,true,1.f));
 CHECK(!ValidEmptyTrack(1,true,false,1.f));
 CHECK(!ValidEmptyTrack(1,true,true,0.f));
 CHECK(!ValidEmptyTrack(1,true,true,std::numeric_limits<float>::quiet_NaN()));
 using GakuMotion::live_physics_clock::ShouldRun;
 CHECK(ShouldRun(true,false,2,true,false,true));
 CHECK(!ShouldRun(true,false,2,false,true,true));
 CHECK(!ShouldRun(true,false,2,false,true,false)); // paused preview cannot start a new lease
 CHECK(!ShouldRun(true,false,2,false,false,true));
 CHECK(!ShouldRun(false,false,2,false,true,true));
 CHECK(!ShouldRun(true,true,2,false,true,true));
 CHECK(!ShouldRun(true,false,1,false,true,true));
 CHECK(ShouldRun(true,false,2,false,true,false,true,false,true));
 CHECK(!ShouldRun(true,false,2,false,true,true,false,false,true));
 CHECK(!ShouldRun(true,true,2,false,true,true,true,false,true));
 using GakuMotion::live_physics_clock::CanPublish;
 CHECK(!ShouldRun(true,false,2,false,true,false,true)); // An owned clock stops on transport pause.
 CHECK(ShouldRun(true,false,2,true,false,false,true));
 CHECK(CanPublish(false,true,false,true));
 CHECK(!CanPublish(false,true,false,false));
 CHECK(!CanPublish(false,false,false,true));
 CHECK(!ShouldRun(false,false,2,false,true,false,true));
 CHECK(!ShouldRun(true,true,2,false,true,false,true));
 CHECK(!ShouldRun(true,false,1,false,true,false,true));
 CHECK(!ShouldRun(true,false,2,false,false,false,true));
 CHECK(!ShouldRun(true,false,2,false,false,true,false,true)); // A cold preview cannot acquire a clock.
 CHECK(!CanPublish(false,false,true,false,true));
 CHECK(!ShouldRun(true,true,2,false,false,false,true,true));
 CHECK(!ShouldRun(true,false,1,false,false,false,true,true));
 {
  int mode=3, plays=0, sets=0;
  unsigned char playing=0;
  bool fail=true;
  auto restore=[&]{return GakuMotion::live_physics_clock::RestoreRunningGraph(
    [&](int& m,unsigned char& p){m=mode;p=playing;return true;},
    [&]{++sets;mode=1;return true;},
    [&]{++plays;if(fail)return false;playing=1;return true;});};
  CHECK(!restore() && mode==1 && !playing);
  fail=false;CHECK(restore() && restore() && playing && sets==1 && plays==2);
  mode=2;playing=0;CHECK(restore() && mode==2 && !playing && plays==2);
 }
 using GakuMotion::live_physics_clock::StopBeforeDestroy;
 int independentPlaying = 1, stopCalls = 0, destroyCalls = 0;
 const auto independentState = [&] { return independentPlaying; };
 const auto destroyIndependent = [&] { ++destroyCalls; return independentPlaying == 0; };
 CHECK(!StopBeforeDestroy(independentState, [&] { ++stopCalls; return false; }, destroyIndependent));
 CHECK(stopCalls == 1 && destroyCalls == 0);
 CHECK(!StopBeforeDestroy(independentState, [&] { return true; }, destroyIndependent));
 CHECK(destroyCalls == 0);
 CHECK(StopBeforeDestroy(independentState, [&] { ++stopCalls; independentPlaying = 0; return true; }, destroyIndependent));
 CHECK(stopCalls == 2 && destroyCalls == 1);
 CHECK(StopBeforeDestroy(independentState, [&] { ++stopCalls; return false; }, destroyIndependent));
 CHECK(stopCalls == 2 && destroyCalls == 2);
 GakuMotion::live_arm_snapshot::Schedule samples;
 void* sampleA=reinterpret_cast<void*>(1); void* sampleB=reinterpret_cast<void*>(2);
 CHECK(samples.Due(42,7,sampleA,10.0) && !samples.Due(42,7,sampleA,10.9));
 CHECK(samples.Due(42,7,sampleB,10.2) && samples.Due(42,7,sampleA,11.0));
 CHECK(samples.Due(43,7,sampleA,11.1) && !samples.Due(0,7,sampleA,12));
 GakuMotion::live_wind::Lease wind;
 CHECK(!wind.Begin(0,7,9,{4.f,3.f}));
 CHECK(wind.Begin(42,7,9,{4.f,3.f}) && wind.Matches(42,7,9));
 CHECK(!wind.Begin(42,7,9,{9.f,9.f}));
 CHECK(!wind.Matches(43,7,9) && !wind.Matches(42,8,9) && !wind.Matches(42,7,10));
 wind.Observe({0.f,0.f}); auto restored=wind.RestoreValues({0.f,0.f});
 CHECK(restored.power==4.f && restored.fluctuation==3.f);
 wind.Observe({5.f,2.f}); restored=wind.RestoreValues({0.f,0.f});
 CHECK(restored.power==5.f && restored.fluctuation==2.f);
 restored=wind.RestoreValues({6.f,1.f}); CHECK(restored.power==6.f && restored.fluctuation==1.f);
 wind.Clear(); CHECK(!wind.active && !wind.Matches(42,7,9));
 CHECK(!wind.Begin(42,7,9,{NAN,3.f}));
 CHECK(wind.Begin(42,7,9,{4.f,3.f}));
 CHECK(!wind.OwnerLost(42,7,false)); // Ordinary exit still restores the same owner's wind.
 CHECK(!wind.OwnerLost(0,0,false));  // A transient gap is not a scene change.
 CHECK(wind.OwnerLost(0,0,true));
 CHECK(wind.OwnerLost(43,7,false));
 CHECK(wind.OwnerLost(42,8,false));
 wind.Clear();
 CHECK(wind.Begin(43,8,9,{2.f,1.f})); // The manager can be the same in the next Live.
 restored=wind.RestoreValues({0.f,0.f});
 CHECK(restored.power==2.f && restored.fluctuation==1.f);
 CHECK(!wind.OwnerLost(43,8,false));
 auto& c=GakuMotion::Core::Instance();
 valid=reinterpret_cast<void*>(1);playing=reinterpret_cast<void*>(2);mode=reinterpret_cast<void*>(3);
 setMode=reinterpret_cast<void*>(4);play=reinterpret_cast<void*>(5);stop=reinterpret_cast<void*>(6);
 owner=42;scene=7;offered=true;
 c.liveObservation.paused=false;CHECK(!Start(1)&&writes==0);
 c.liveObservation.paused=true;c.liveTakeoverActive=true;CHECK(!Start(1)&&writes==0);c.liveTakeoverActive=false;
 CHECK(Start(1)&&active&&modeValue==1&&playingValue==1);
 CHECK(!Start(2));CHECK(RestoreGraph()&&!active&&modeValue==3&&playingValue==0);
 offered=true;failPlay=true;CHECK(!Start(3)&&active&&modeValue==1);CHECK(RestoreGraph()&&modeValue==3&&playingValue==0);failPlay=false;
 offered=true;CHECK(Start(3.5));failStop=true;CHECK(!RestoreGraph()&&playingValue==1);failStop=false;playingValue=0;modeValue=3;
 offered=true;CHECK(Start(4));c.liveOwnerToken=99;const int before=writes;
 CHECK(!RestoreGraph()&&writes==before&&!active); // no writes to a previous scene graph
 c.liveOwnerToken=42;modeValue=3;playingValue=0;offered=true;c.liveActorClockFault=true;
 CHECK(!Start(5));c.liveActorClockFault=false;validValue=0;CHECK(!Start(5));
 validValue=1;offered=false;active=false;modeValue=3;playingValue=0;
 auto offer=[&](){Offer(graph.data(),reinterpret_cast<void*>(1),reinterpret_cast<void*>(2),reinterpret_cast<void*>(3),true);};
 offer();CHECK(offered&&c.liveActorClockAvailable&&verifiedOutputs==1);
 outputCount=2;offer();CHECK(offered&&verifiedOutputs==2); // two outputs can belong to one actor
 outputCount=4;offer();CHECK(offered&&verifiedOutputs==4);
 foreignIndex=1;offer();CHECK(!offered&&!c.liveActorClockAvailable);foreignIndex=-1;
 nonAnimationIndex=2;offer();CHECK(!offered);nonAnimationIndex=-1;
 invalidOutput=true;offer();CHECK(!offered);invalidOutput=false;
 publicThrows=true;offer();CHECK(!offered&&!c.liveActorClockNotice.empty());publicThrows=false;
 throwPastEnd=true;offer();CHECK(offered&&verifiedOutputs==4); // explicit internal end confirms bounds
 internalMissing=true;offer();CHECK(!offered);internalMissing=false;
 internalThrows=true;offer();CHECK(!offered);internalThrows=false;throwPastEnd=false;
 outputCount=33;offer();CHECK(!offered); // reject truncated enumeration
 outputCount=0;offer();CHECK(!offered);
 outputCount=2;offer();CHECK(offered&&c.liveActorClockNotice.find("不可用")==std::string::npos);
 CHECK(!CanAttemptRoleClock(true,false) && CanAttemptRoleClock(true,true) && CanAttemptRoleClock(false,false));
 {
  PhotographyClips photo;
  const auto graphWritesBefore=writes;
  auto sample=[&](double t){return photo.Update(graph.data(),reinterpret_cast<void*>(1),reinterpret_cast<void*>(2),t);};
  playingValue=1;modeValue=1;
  foreignIndex=1;CHECK(!sample(1) && !photo.clips.ClipCount());foreignIndex=-1;
  CHECK(sample(2) && photo.clips.ClipCount()==1 && detached && clipSpeed==1.5 && writes==graphWritesBefore);
  CHECK(sample(3) && playingValue==1 && modeValue==1 && writes==graphWritesBefore);
  foreignIndex=1;CHECK(!sample(4) && !detached && edgeWeight==.75f && clipSpeed==1.5 && clipTime==1.0);foreignIndex=-1;
  CHECK(sample(5) && photo.Release() && photo.Release() && clipTime==1.0 && clipSpeed==1.5 && writes==graphWritesBefore);
  rejectPort=true;CHECK(!sample(5.1) && !detached);rejectPort=false;
  failDisconnect=true;CHECK(!sample(5.2) && !detached && edgeWeight==.75f);failDisconnect=false;
  CHECK(sample(5.3));failReconnect=true;CHECK(!photo.Release() && detached);
  failReconnect=false;CHECK(photo.Release() && !detached && edgeWeight==.75f);
  gameClipFixture=true;mixedBranch=true;
  CHECK(sample(5.5) && detached && photo.clips.ClipCount()==1 && writes==graphWritesBefore);
  CHECK(sample(5.8) && photo.Release() && !detached && edgeWeight==.75f);
  mixedBranch=false;gameClipFixture=false;
  CHECK(sample(6));
  clipTime=2.25;clipSpeed=0.75;
  CHECK(photo.Release() && clipTime==2.25 && clipSpeed==0.75 && writes==graphWritesBefore);
  clipTime=1.0;clipSpeed=1.5;
  playingValue=0;modeValue=3;
 }
 CHECK(CaptureLoop(10,2.0)&&nodes.size()==2&&std::abs(loopWindow-1.85)<0.001);
 c.liveTakeoverActive=true;
 CHECK(Start(10,true) && mmdSession && playingValue==1 && modeValue==1);
 CHECK(inputIsolation.ClipCount()==1 && detached && clipTime==1.0 && clipSpeed==1.5 && clipWrap==1);
 const bool ownsClock = active && mmdSession && SameOwner();
 CHECK(!ShouldRun(true,false,2,false,true,false,ownsClock));
 CHECK(CanPublish(false,true,false,ownsClock));
 CHECK(TickLoop(10.5) && inputIsolation.ClipCount()==1 && detached && playingValue==1);
 // Time changes upstream do not reattach an isolated clip.
 const int clipWritesBeforeSwitch=clipWrites;
 clipTime=clipDuration;
 CHECK(TickLoop(11) && inputIsolation.ClipCount()==1 && clipWrites==clipWritesBeforeSwitch && playingValue==1);
 CHECK(ShouldRun(true,false,2,true,false,false,ownsClock));
 CHECK(CanPublish(true,false,false,ownsClock));
 times[0]+=1.9;times[1]+=1.9;
 CHECK(TickLoop(11.9) && loops==0 && nodeWrites==0);
 CHECK(!ShouldRun(true,false,2,false,false,true,ownsClock));
 CHECK(TickLoop(200) && RestoreGraph() && !detached && clipTime==clipDuration && modeValue==3);
 clipTime=1.0;clipDuration=0.0;offer();
 CHECK(Start(17,true) && inputIsolation.ClipCount()==1 && detached && TickLoop(18) && RestoreGraph() && !detached);
 clipDuration=4.0;offer();failDisconnect=true;
 CHECK(Start(18,true) && inputIsolation.ClipCount()==0 && !detached && edgeWeight==.75f);
 failDisconnect=false;CHECK(RestoreGraph());
 offer();CHECK(Start(18,true) && detached);
 detached=false;edgeWeight=.42f;
 CHECK(TickLoop(18.5) && inputIsolation.ClipCount()==0 && playingValue==1 && edgeWeight==.42f);
 CHECK(RestoreGraph());edgeWeight=.75f;
 modeValue=1;playingValue=1;offer();const int borrowedWrites=writes;
 CHECK(offered && Start(19,true) && borrowedRunningGraph && inputIsolation.ClipCount()==1 && writes==borrowedWrites);
 CHECK(TickLoop(19.1) && RestoreGraph() && modeValue==1 && playingValue==1 && clipSpeed==1.5 && writes==borrowedWrites);
 offer();CHECK(Start(19.2,true) && borrowedRunningGraph);
 const int clipsBeforeLoss=clipWrites;
 c.liveOwnerToken=99;CHECK(!RestoreGraph() && writes==borrowedWrites && clipWrites==clipsBeforeLoss && detached);c.liveOwnerToken=42;detached=false;edgeWeight=.75f;
 clipTime=1.0;clipSpeed=1.5;clipWrap=1;
 c.liveTakeoverActive=false;offer();CHECK(!offered);
 modeValue=3;playingValue=0;offer();failNodeRead=true;const int oldWrites=nodeWrites;
 CHECK(!CaptureLoop(20,1) && nodeWrites==oldWrites);failNodeRead=false;
 CHECK(CaptureLoop(20,0.05) && loopWindow==0.1 && Start(20));
 failNodeWrite=true;CHECK(!TickLoop(20.2));failNodeWrite=false;
 const int beforeLoss=nodeWrites;
 c.liveOwnerToken=99;CHECK(!TickLoop(21) && nodeWrites==beforeLoss && !RestoreGraph());c.liveOwnerToken=42;
 modeValue=3;playingValue=0;c.liveTakeoverActive=true;c.liveActorClockFault=false;
 auto originalActor=actor;
 LiveFollowerClock1::Offer(LiveFollowerClock1::graph.data(),reinterpret_cast<void*>(1),reinterpret_cast<void*>(2),reinterpret_cast<void*>(3),true);
 CHECK(LiveFollowerClock1::offered && LiveFollowerClock1::actor==2 && actor==originalActor);
 CHECK(LiveFollowerClock1::Start(25,true) && LiveFollowerClock1::active && !LiveFollowerClock2::active && !active);
 CHECK(LiveFollowerClock1::RestoreGraph() && modeValue==3 && playingValue==0 && clipSpeed==1.5);
 LiveDynamicFollowerClock later;
 later.Offer(later.graph.data(),reinterpret_cast<void*>(1),reinterpret_cast<void*>(2),reinterpret_cast<void*>(3),true);
 CHECK(later.offered && later.Start(27,true) && later.active && !LiveFollowerClock1::active);
 CHECK(later.RestoreGraph() && !later.active && modeValue==3 && playingValue==0 && clipTime==1.0);
 gameClipFixture=true;clipDuration=(std::numeric_limits<double>::max)();offer();
 CHECK(Start(28,true) && inputIsolation.ClipCount()==1 && detached);
 CHECK(wrapperTime==2.0 && wrapperSpeed==1.25 && clipTime==1.0 && TickLoop(29));
 CHECK(RestoreGraph() && clipTime==1.0 && clipSpeed==1.5 && wrapperTime==2.0 && wrapperSpeed==1.25);
 outputCount=4;emptyOutputIndex=0;emptyInput=true;emptyHandleVersion=7;offer();
 CHECK(Start(30,true) && verifiedOutputs==4 && inputIsolation.ClipCount()==1 && detached);
 emptyHandleVersion=8;
 CHECK(TickLoop(31) && inputIsolation.ClipCount()==1);
 emptyOutputIndex=-1;
 CHECK(TickLoop(32) && inputIsolation.ClipCount()==0 && playingValue==1 && clipTime==1.0);
 CHECK(RestoreGraph());
 invalidOutputSourceIndex=3;offer();
 const int beforeInvalidOutput=clipWrites;
 CHECK(Start(33,true) && inputIsolation.ClipCount()==0 && playingValue==1 && clipWrites==beforeInvalidOutput);
 CHECK(RestoreGraph());
 std::puts("actor clock MVP: gating, reversible clip isolation, physics clock, restoration and owner loss passed");return 0;
}};
int main(){ return ClockTest::Run(); }
