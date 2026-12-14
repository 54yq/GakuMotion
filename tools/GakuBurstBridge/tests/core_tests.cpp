#include "../src/GakuBurstBridge.cpp"
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <thread>
#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#expr); std::exit(1); } } while (0)
namespace gbb {
struct TestStream {
    uint32_t version{2}, padding{}; uintptr_t pointers[6]{1,1,1,1,0,1};
    GbbQuaternion q[2]{{0,0,0,1},{0,0,0,1}};
    GbbVector3 p[2]{}; int rotations{}, positions{}; bool failResolve{};
};
static float Delta(void*) { return 1.0f / 120.0f; }
static int retryHookCalls;
static MH_STATUS WINAPI RetryHookOk(LPVOID) { ++retryHookCalls; return MH_OK; }
static MH_STATUS WINAPI RetryHookFail(LPVOID) { ++retryHookCalls; return MH_ERROR_NOT_CREATED; }
static void Resolve(Handle* h, void* raw) { h->skeleton = static_cast<TestStream*>(raw)->failResolve && h->index == 1 ? -1 : h->index; }
static void Read(Handle* h, void* raw, GbbQuaternion* out) { *out = static_cast<TestStream*>(raw)->q[h->index]; }
static void Write(Handle* h, void* raw, GbbQuaternion* q) { auto* s=static_cast<TestStream*>(raw); s->q[h->index]=*q; ++s->rotations; }
static void Position(Handle* h, void* raw, GbbVector3* p) { auto* s=static_cast<TestStream*>(raw); s->p[h->index]=*p; ++s->positions; }
static void LogCount(void* raw, int32_t, const char*) { ++*static_cast<int*>(raw); }
static void SolverCount(void*, void* raw) { ++*static_cast<int*>(raw); }
static Bridge* cancelDuringResolve{};
static void ResolveAndCancel(Handle* h, void* raw) {
    if (auto* bridge=cancelDuringResolve) {
        cancelDuringResolve=nullptr;
        std::thread stop([bridge]{ CHECK(bridge->Shutdown()==GBB_OK); }); stop.join();
    }
    Resolve(h,raw);
}
struct TestMetadataField { const char* name; int offset; uint32_t flags{}; };
static TestMetadataField metadataFields[65];
static int metadataCount;
static void* MetadataDomain() { return reinterpret_cast<void*>(1); }
static void* MetadataAssembly(void*,const char*) { return reinterpret_cast<void*>(1); }
static void* MetadataImage(void*) { return reinterpret_cast<void*>(1); }
static void* MetadataClass(void*,const char*,const char*) { return reinterpret_cast<void*>(1); }
static int MetadataSize(void*,uint32_t* alignment) { *alignment=4; return 12; }
static void* MetadataFields(void*,void** iterator) {
    auto index=reinterpret_cast<uintptr_t>(*iterator);
    if (index>=static_cast<uintptr_t>(metadataCount)) return nullptr;
    *iterator=reinterpret_cast<void*>(index+1); return &metadataFields[index];
}
static const char* MetadataName(void* raw) { return static_cast<TestMetadataField*>(raw)->name; }
static int MetadataOffset(void* raw) { return static_cast<TestMetadataField*>(raw)->offset; }
static uint32_t MetadataFlags(void* raw) { return static_cast<TestMetadataField*>(raw)->flags; }
static void* MetadataType(void*) { return reinterpret_cast<void*>(1); }
static int MetadataTypeCode(void*) { return 8; }
struct BridgeTestAccess {
    static void Run() {
        Bridge b; b.Clock(); b.originalDelta_ = &Delta; b.resolve_ = &Resolve;
        b.readRotation_ = &Read; b.writeRotation_ = &Write; b.writePosition_ = &Position;
        Snapshot s; s.count=2; s.generation=b.generation_.load(); s.inject=true; s.ticks=Ticks();
        s.poses[0].handle.index=0; s.poses[0].hid=0; s.poses[0].rotation={0,0,0,1}; s.poses[0].position={1,2,3};
        s.poses[1].handle.index=1; s.poses[1].hid=10; s.poses[1].rotation={0,1,0,0};
        TestStream stream; Diagnostic d;
        {
            // A serialized DynamicBone list must bind by handle, then follow
            // only a reciprocal child link. No stream transform is written.
            // DynamicBone offsets from the game's boxed metadata, minus the
            // 16-byte object header. The nested layout uses Byte for both flags.
            const Bridge::BoneStateLayout layout{
                956,296,132,136,284,100,112,124,836,840,852,364,832};
            alignas(16) unsigned char records[2][956]{}, swing[608]{};
            auto field = [&](int row, int offset, const auto& value) {
                std::memcpy(records[row]+offset,&value,sizeof(value));
            };
            field(0,layout.driven,Handle{2,0,0}); field(1,layout.driven,Handle{2,1,1});
            field(0,layout.parent,int32_t{-1}); field(0,layout.child,int32_t{1});
            field(1,layout.parent,int32_t{0}); field(1,layout.child,int32_t{-1});
            field(1,layout.speed,GbbVector3{1,2,3});
            field(1,layout.hits,uint8_t{255}); field(1,layout.hits+1,uint8_t{83});
            field(1,layout.useLimit,uint8_t{1}); field(1,layout.wind,0.5f);
            field(1,layout.globalWind,uint8_t{1});
            ListHeader header{reinterpret_cast<uintptr_t>(records),2,2,0,0};
            const auto pointer=reinterpret_cast<uintptr_t>(&header);
            std::memcpy(swing+Bridge::ListOffsets[0],&pointer,sizeof(pointer));
            GbbSwingBoneState sample[4]{};
            CHECK(Bridge::ReadBoneStates(&b,layout,Handle{2,0,-1},swing,&stream,sample)==2);
            CHECK(sample[1].index==1 && sample[1].child_speed.z==3 && sample[1].hit_checks==255);
            CHECK(sample[1].use_limit==1 && sample[1].use_global_wind==1 && sample[1].wind==0.5f);
            Bridge::StateWork work{};
            work.layout=layout;
            for (unsigned slot=0;slot<2;++slot) {
                work.requests[slot]={Handle{2,static_cast<int>(slot),-1},records[slot],40,s.generation,Delta(nullptr)};
                b.stateRequests_[slot]=work.requests[slot];
                work.samples[slot].before_count=Bridge::ReadBoneStates(&b,layout,work.requests[slot].handle,
                    swing,&stream,work.samples[slot].before,&work.inputFailures[slot]);
            }
            b.FinishBoneStates(work,swing,&stream);
            for (unsigned slot=0;slot<2;++slot) {
                const auto& result=b.stateResults_[slot];
                CHECK(result.size==sizeof(result) && result.source_frame==40 && !result.reason[0]);
                CHECK(result.before_count==(slot==0 ? 2u : 1u) && result.after_count==result.before_count);
                CHECK(result.before[0].index==static_cast<int>(slot) && result.after[0].index==static_cast<int>(slot));
            }
            Bridge::InputLayout inputLayout{};
            inputLayout.parent=260;
            inputLayout.self=272;
            unsigned char properties[212]{};
            properties[profile::SwingPropertyTableValid]=1;
            float output[26]{};
            output[8]=.25f;
            output[14]=4.25f;
            output[24]=std::numeric_limits<float>::quiet_NaN();
            b.readWorldPosition_=+[](Handle* h,void*,GbbVector3* p) { *p={float(h->index),2.f,3.f}; };
            field(1,260,GbbVector3{4.f,5.f,6.f});
            field(1,272,GbbVector3{7.f,8.f,9.f});
            GbbSwingInputSample input{};
            b.ReadNativePropertyOutput(properties,output,input);
            b.ReadInputAnchors(inputLayout,layout,swing,&stream,sample,2,input);
            CHECK(input.property_mask==0xffffu && input.properties[0]==.25f && input.properties[6]==4.25f);
            CHECK(input.count==2 && input.indices[1]==1 && input.anchor_mask==0x333u);
            CHECK(input.stream_anchor[1].z==3.f && input.cached_parent[1].x==4.f && input.cached_self[1].y==8.f);
            CHECK(!input.anchor_reason[0] && input.property_reason[0]);
            CHECK(std::strcmp(input.property_reason,"native_property_output_nonfinite")==0);
            properties[profile::SwingPropertyTableValid]=0;
            output[24]=0.f;
            GbbSwingInputSample defaults{};
            b.ReadNativePropertyOutput(properties,output,defaults);
            CHECK(defaults.property_mask==0x1ffffu && defaults.properties[16]==0.f);
            CHECK(std::strcmp(defaults.property_reason,"native_property_table_uses_defaults")==0);

            std::array<float,26> isolated{};
            for (unsigned i=0;i<isolated.size();++i) isolated[i]=float(i+1);
            CHECK(Bridge::ClearSceneForceFields(isolated.data()));
            CHECK(!Bridge::ClearSceneForceFields(nullptr));
            for (unsigned i=0;i<isolated.size();++i)
                CHECK(isolated[i]==(i>=8 && i<25 ? 0.f : float(i+1)));
            auto partial=layout;
            partial.hits=-1;
            CHECK(Bridge::ReadBoneStates(&b,partial,Handle{2,1,-1},swing,&stream,sample)==1);
            CHECK(sample[0].hit_checks==INT32_MIN && sample[0].child_speed.z==3 && sample[0].wind==0.5f);
            field(1,layout.driven,Handle{2,0,0});
            CHECK(Bridge::ReadBoneStates(&b,layout,Handle{2,0,-1},swing,&stream,sample)==0);
            CHECK(stream.rotations==0 && stream.positions==0);
        }
        CHECK(b.NativePass(s,&stream,d) && d.writes==2 && d.injected && stream.rotations==2 && stream.positions==1);
        CHECK(d.before.w==1 && d.after.y==1 && stream.p[0].x==1);
        stream={}; stream.failResolve=true; d={};
        CHECK(!b.NativePass(s,&stream,d) && stream.rotations==0 && stream.positions==0);
        stream={}; stream.pointers[5]=0; d={}; CHECK(!b.NativePass(s,&stream,d) && stream.rotations==0);
        stream={}; b.fault_.store(true); d={}; CHECK(b.NativePass(s,&stream,d) && !d.injected && stream.rotations==0);
        b.fault_.store(false); ++s.generation; CHECK(!b.NativePass(s,&stream,d) && stream.rotations==0); --s.generation;
        alignas(16) unsigned char job[1024]{}; uintptr_t hair=123,arm=456;
        std::memcpy(job+profile::Hair,&hair,8); std::memcpy(job+profile::Arm,&arm,8);
        ListHeader list{0x1000,2,4,0,0};
        CHECK(ValidListHeader(list,956));
        auto invalid=list; invalid.length=5; CHECK(!ValidListHeader(invalid,956));
        invalid=list; invalid.payload=0; CHECK(!ValidListHeader(invalid,956));
        invalid=list; invalid.payload=UINTPTR_MAX-8; CHECK(!ValidListHeader(invalid,956));
        uintptr_t listPointer=reinterpret_cast<uintptr_t>(&list);
        std::memcpy(job+profile::Swing+88,&listPointer,sizeof(listPointer));
        b.actorLists_[0].layoutVerified=true; b.actorLists_[0].stride=956;
        b.probeActor_=reinterpret_cast<void*>(42); b.probeHair_=hair; b.probeArm_=arm;
        b.actorProbeActive_.store(true); auto timing = b.ObserveActorSwing(job+profile::Swing);
        CHECK(timing.index == 0 && b.actorTimings_[0].start != 0 && b.actorTimings_[0].end == 0);
        CHECK(b.actorLists_[0].samples==1 && b.actorLists_[0].length==2 && b.actorLists_[0].payload==0x1000);
        b.FinishActorTiming(timing);
        CHECK(b.actorTimings_[0].end >= b.actorTimings_[0].start && b.actorTimings_[0].endThread == GetCurrentThreadId());
        uintptr_t otherArm=999; std::memcpy(job+profile::Arm,&otherArm,8);
        b.ObserveActorSwing(job+profile::Swing); b.ObserveActorSwing(nullptr);
        void* observed{}; uint64_t matched{}, other{}, bad{};
        CHECK(b.ReadActorObservation(&observed,&matched,&other,&bad)==GBB_OK && observed==reinterpret_cast<void*>(42));
        CHECK(matched==1 && other==1 && bad==1);
        b.actorProbeActive_.store(false); b.ObserveActorSwing(job+profile::Swing);
        CHECK(b.actorProbeOther_==1);
        ++b.actorTimingEpoch_; b.actorTimings_[0].end = 0; b.FinishActorTiming(timing);
        CHECK(b.actorTimings_[0].end == 0); // Old in-flight completion cannot contaminate a later sample.
        std::memcpy(job+profile::Arm,&arm,8); b.originalSwing_=&SolverCount; b.actorProbeActive_.store(true);
        const auto priorTimingCount=b.actorTimingCount_; int naturalSolverCalls{};
        Bridge::SwingDetour(job+profile::Swing,&naturalSolverCalls);
        CHECK(naturalSolverCalls==1 && b.actorTimingCount_==priorTimingCount+1 &&
              b.actorTimings_[priorTimingCount].end>=b.actorTimings_[priorTimingCount].start);
        b.actorProbeActive_.store(false); b.probeActor_=nullptr;
        s.hair=hair; s.arm=arm; s.ticks=Ticks(); b.current_=s; stream={};
        CHECK(b.BeforeSwing(job+profile::Swing,&stream) && b.matches_.load()==1 && b.nativeTimer_.calls.load()==1);
        CHECK(stream.rotations==2 && b.diagnostic_.writes==2);
        b.current_.ticks=Ticks()-b.frequency_.load(); stream={};
        CHECK(b.BeforeSwing(job+profile::Swing,&stream) && stream.rotations==0 && b.expired_.load()==1);
        b.current_.arm=999; CHECK(!b.BeforeSwing(job+profile::Swing,&stream) && b.identitySkips_.load()==1);
        b.current_=s; b.current_.ticks=Ticks(); stream={}; stream.failResolve=true;
        CHECK(b.BeforeSwing(job+profile::Swing,&stream) && b.fault_.load() && b.failures_.load()==1);
        const auto generation=b.generation_.load(); b.Cancel(false);
        CHECK(b.current_.count==0 && b.generation_.load()>generation && b.fault_.load());
        b.Cancel(true); CHECK(!b.fault_.load());
        b.burst_=reinterpret_cast<HMODULE>(job); b.burstSize_=sizeof(job);
        const auto caller=reinterpret_cast<uintptr_t>(job+8);
        b.CaptureTrace(caller,.01f); b.CaptureTrace(caller,.02f); b.CaptureTrace(caller,.005f);
        CHECK(b.traces_[0].calls==3 && b.traces_[0].caller==8 && b.traces_[0].first==.01f &&
              b.traces_[0].minimum==.005f && b.traces_[0].maximum==.02f);
        for(int i=1;i<33;++i) b.CaptureTrace(caller+i,.01f);
        CHECK(b.traces_[31].calls==1 && b.droppedTraces_.load()==1);
        b.CaptureTrace(reinterpret_cast<uintptr_t>(job)-1,.01f);
        CHECK(b.droppedTraces_.load()==1); // Other modules do not consume slots.
        b.Cancel(true); CHECK(b.traces_[0].calls==3); // Evidence survives Clear.
        b.mainThread_.store(GetCurrentThreadId());
        int logged{};
        GbbConfig config{}; config.size=sizeof(config); config.version=GBB_API_VERSION;
        config.log=&LogCount; config.log_context=&logged;
        CHECK(b.Configure(&config)==GBB_OK);
        b.State(GBB_STATE_READY,GBB_OK,"Test callback before shutdown"); CHECK(logged==1);
        s.generation=b.generation_.load(); s.ticks=Ticks(); b.current_=s;
        const auto beforeShutdown=b.generation_.load(), matches=b.matches_.load(), failed=b.failures_.load();
        int shutdownResult{};
        std::thread shutdown([&]{ shutdownResult=b.Shutdown(); }); shutdown.join();
        CHECK(shutdownResult==GBB_OK && b.stopped_.load() && !b.observing_.load());
        CHECK(b.current_.count==0 && b.generation_.load()>beforeShutdown && b.log_==nullptr && b.logContext_==nullptr);
        CHECK(logged==1 && b.state_==GBB_STATE_SHUTDOWN && b.result_==GBB_E_SHUTDOWN);
        b.State(GBB_STATE_INJECTING,GBB_OK,"Stale main-thread result");
        CHECK(logged==1 && b.state_==GBB_STATE_SHUTDOWN);
        stream={}; d={}; CHECK(!b.NativePass(s,&stream,d) && stream.rotations==0);
        CHECK(!b.BeforeSwing(job+profile::Swing,&stream) && stream.rotations==0);
        CHECK(b.matches_.load()==matches && b.failures_.load()==failed);
        b.originalSwing_=&SolverCount;
        int solverCalls{}; const auto swingCalls=b.swingCalls_.load(), probeCalls=b.probeCalls_.load();
        Bridge::SwingDetour(nullptr,&solverCalls); CHECK(solverCalls==1 && b.swingCalls_.load()==swingCalls);
        CHECK(Bridge::DeltaDetour(nullptr)==1.0f/120.0f && b.probeCalls_.load()==probeCalls);
        const auto stoppedGeneration=b.generation_.load();
        CHECK(b.Shutdown()==GBB_OK && b.generation_.load()==stoppedGeneration);
        CHECK(b.Configure(&config)==GBB_E_SHUTDOWN && b.Clear(0)==GBB_E_SHUTDOWN && b.Publish(nullptr)==GBB_E_SHUTDOWN);
        // Stop while a worker pass holds a copied snapshot. Shutdown must not
        // allow the old pass to publish a failure/fault or start stream writes.
        Bridge racing; racing.Clock(); racing.originalDelta_=&Delta; racing.resolve_=&ResolveAndCancel;
        racing.readRotation_=&Read; racing.writeRotation_=&Write; racing.writePosition_=&Position;
        s.generation=racing.generation_.load(); s.ticks=Ticks(); racing.current_=s;
        cancelDuringResolve=&racing; stream={};
        CHECK(racing.BeforeSwing(job+profile::Swing,&stream));
        CHECK(racing.stopped_.load() && racing.state_==GBB_STATE_SHUTDOWN && stream.rotations==0);
        CHECK(racing.matches_.load()==0 && racing.failures_.load()==0 && !racing.fault_.load() && racing.diagnostic_.sequence==0);
        // Rejected initialization still permits bounded explicit metadata
        // export. Raw boxed offsets remain evidence and the header assumption
        // must not be promoted into an independently observed value.
        racing.metadataLoaded_=true; racing.failedInitialization_=true;
        auto& meta=racing.meta_;
        meta.domainGet=&MetadataDomain; meta.assemblyOpen=&MetadataAssembly; meta.assemblyImage=&MetadataImage;
        meta.classFind=&MetadataClass; meta.valueSize=&MetadataSize; meta.classFields=&MetadataFields;
        meta.fieldName=&MetadataName; meta.fieldOffset=&MetadataOffset; meta.fieldFlags=&MetadataFlags;
        meta.fieldType=&MetadataType; meta.typeCode=&MetadataTypeCode;
        metadataFields[0]={"m_AnimatorBindingsVersion",16};
        metadataFields[1]={"handleIndex",20}; metadataFields[2]={"skeletonIndex",24};
        metadataFields[3]={"Static\\\"\nField",0,0x10}; metadataCount=4;
        std::string abiReport; racing.AppendAbiReport(abiReport);
        CHECK(abiReport.find("\"metadata_report_available\": true")!=std::string::npos);
        CHECK(abiReport.find("\"handle_value_size\":12")!=std::string::npos);
        CHECK(abiReport.find("\"dynamic_bone_value_size\":12")!=std::string::npos);
        CHECK(abiReport.find("\"ActorAnimation.ActorSwingJobDynamicBoneCash\"")!=std::string::npos);
        CHECK(abiReport.find("\"ActorAnimation.ActorSwingJobChainBone\"")!=std::string::npos);
        CHECK(abiReport.find("\"ActorAnimation.ActorSwingJobBreastBoneSetting\"")!=std::string::npos);
        CHECK(abiReport.find("\"handle_fields_unboxed\":{\"m_AnimatorBindingsVersion\":0,\"handleIndex\":4,\"skeletonIndex\":8}")!=std::string::npos);
        CHECK(abiReport.find("\"raw_boxed_offset\":20")!=std::string::npos);
        CHECK(abiReport.find("Static\\\\\\\"\\u000aField")!=std::string::npos);
        CHECK(abiReport.find("\"fields_truncated\":false")!=std::string::npos);
        CHECK(abiReport.find("\"observed\": {\"pointer_size\":8,\"boxed_header_size\"")==std::string::npos);
        for(int i=4;i<65;++i) metadataFields[i]={"Extra",28}; metadataCount=65;
        abiReport.clear(); racing.AppendAbiReport(abiReport);
        CHECK(abiReport.find("\"fields_truncated\":true")!=std::string::npos);
        CHECK(racing.state_==GBB_STATE_SHUTDOWN && racing.failedInitialization_ && !racing.initialized_);
        Bridge retry; retry.Clock(); retry.initialized_=true; retry.failedInitialization_=true;
        retry.discoveryTimedOut_=true; retry.deltaTarget_=reinterpret_cast<void*>(1); retry.originalDelta_=&Delta;
        retryHookCalls=0;
        CHECK(!retry.RetryTimedOutDiscovery(&RetryHookFail) && retry.failedInitialization_ && retry.discoveryTimedOut_ && retryHookCalls==1);
        CHECK(retry.RetryTimedOutDiscovery(&RetryHookOk) && !retry.failedInitialization_ && !retry.discoveryTimedOut_ && retry.deltaEnabled_ && retryHookCalls==2);
        retry.failedInitialization_=true; retry.discoveryTimedOut_=false;
        CHECK(!retry.RetryTimedOutDiscovery(&RetryHookOk) && retry.failedInitialization_ && retryHookCalls==2);
        Bridge observe; observe.Clock(); observe.mainThread_.store(GetCurrentThreadId());
        observe.initialized_=true; observe.readOnlyProbeActive_=true;
        GbbFrame frame{}; frame.size=sizeof(frame); frame.version=GBB_API_VERSION;
        frame.actor=reinterpret_cast<void*>(1); frame.animator=reinterpret_cast<void*>(2); frame.bone_count=2;
        frame.bones[0].transform=reinterpret_cast<void*>(3); frame.bones[0].humanoid_id=0; frame.bones[0].local_rotation.w=1;
        frame.bones[1].transform=reinterpret_cast<void*>(4); frame.bones[1].humanoid_id=10; frame.bones[1].local_rotation.w=1;
        CHECK(observe.BeginReadOnlyProbe()==GBB_E_UNAVAILABLE);
        CHECK(observe.Publish(&frame)==GBB_PENDING && observe.current_.count==0);
        CHECK(observe.EndReadOnlyProbe()==GBB_OK && !observe.readOnlyProbeActive_ && observe.current_.count==0);
        observe.current_.count=1;
        CHECK(observe.BeginReadOnlyProbe()==GBB_E_UNAVAILABLE && observe.current_.count==1);
        Bridge timed; timed.Clock(); timed.mainThread_.store(GetCurrentThreadId()); timed.initialized_=true;
        timed.swingTarget_=reinterpret_cast<void*>(1); timed.actorTimingCount_=1; timed.actorTimings_[0].start=42;
        CHECK(timed.BeginReadOnlyProbe()==GBB_OK && timed.actorTimingCount_==0 && timed.actorTimings_[0].start==0);
        CHECK(timed.EndReadOnlyProbe()==GBB_OK);
        selfReset();
    }
    static void selfReset() { Bridge::self_=&instance; }
};
}
static void TestProfile() {
    using namespace gbb;
    auto* bytes=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x200000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE)); CHECK(bytes);
    auto* dos=reinterpret_cast<IMAGE_DOS_HEADER*>(bytes); dos->e_magic=IMAGE_DOS_SIGNATURE; dos->e_lfanew=0x80;
    auto* nt=reinterpret_cast<IMAGE_NT_HEADERS64*>(bytes+0x80); nt->Signature=IMAGE_NT_SIGNATURE;
    nt->FileHeader.Machine=IMAGE_FILE_MACHINE_AMD64; nt->OptionalHeader.Magic=IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt->OptionalHeader.SizeOfImage=0x200000;
    bytes[0x160000]=1; // valid minimal UNWIND_INFO
    RUNTIME_FUNCTION functions[2]{};
    for(int i=0;i<2;++i) {
        const auto& v=profile::Variants[i]; functions[i]={v.begin,v.end,0x160000};
        std::memcpy(bytes+v.begin,profile::Entry,sizeof(profile::Entry));
        bytes[v.returned-6]=0xff; bytes[v.returned-5]=0x15;
        int32_t displacement=profile::DeltaSlot-v.returned; std::memcpy(bytes+v.returned-4,&displacement,4);
    }
    void* target=reinterpret_cast<void*>(&gbb::Delta); std::memcpy(bytes+profile::DeltaSlot,&target,8);
    CHECK(RtlAddFunctionTable(functions,2,reinterpret_cast<DWORD64>(bytes)));
    for(const auto& v:profile::Variants) {
        auto caller=reinterpret_cast<uintptr_t>(bytes+v.returned);
        CHECK(profile::VerifyCaller(caller,reinterpret_cast<HMODULE>(bytes),target)==reinterpret_cast<uintptr_t>(bytes+v.begin));
        bytes[v.begin]=0x90; CHECK(!profile::VerifyCaller(caller,reinterpret_cast<HMODULE>(bytes),target)); bytes[v.begin]=profile::Entry[0];
        CHECK(!profile::VerifyCaller(caller+1,reinterpret_cast<HMODULE>(bytes),target));
        CHECK(!profile::VerifyCaller(caller,reinterpret_cast<HMODULE>(bytes),reinterpret_cast<void*>(1)));
    }
    nt->FileHeader.Machine=IMAGE_FILE_MACHINE_I386;
    CHECK(!profile::VerifyCaller(reinterpret_cast<uintptr_t>(bytes+profile::Variants[0].returned),reinterpret_cast<HMODULE>(bytes),target));
    CHECK(RtlDeleteFunctionTable(functions)); CHECK(VirtualFree(bytes,0,MEM_RELEASE));
}
// This path reads an exact local PE as data. The copied game instructions are
// inspected and used to build trampolines, but are never executed.
static void TestCampusMetadata() {
    using namespace gbb;
    struct Klass { int bytes; };
    struct Field { Klass* owner; const char* name; int code, offset; Klass* type; };
    static Klass job{896}, swing{640}, array{16};
    static Field fields[] = {
        {&job,"_quartzDriverHairJobBones",0x15,80,&array},
        {&job,"_quartzDriverHumanoidArmJobBones",0x15,144,&array},
        {&job,"_swingJobSkeleton",0x11,240,&swing},
        {&swing,"_time",0x0c,556,nullptr},
        {&array,"m_Buffer",0x0f,0,nullptr},
        {&array,"m_Length",0x08,8,nullptr},
    };
    Il2CppAccess meta{};
    meta.classParent=[](void*) -> void* { return nullptr; };
    meta.fieldFind=[](void* owner,const char* name) -> void* {
        for (auto& f : fields) if (f.owner==owner && !std::strcmp(f.name,name)) return &f;
        return nullptr;
    };
    meta.fieldFlags=[](void*) -> uint32_t { return 0; };
    meta.fieldType=[](void* field) { return field; };
    meta.typeCode=[](void* field) { return static_cast<Field*>(field)->code; };
    meta.classFromType=[](const void* type) -> void* { return static_cast<const Field*>(type)->type; };
    meta.valueSize=[](void* klass,uint32_t*) { return static_cast<Klass*>(klass)->bytes; };
    meta.fieldOffset=[](void* field) { return static_cast<Field*>(field)->offset + profile::BoxHeader; };
    meta.className=[](void*) { return "NativeArray`1"; };
    meta.classNamespace=[](void*) { return "Unity.Collections"; };
    profile::JobLayout result;
    CHECK(meta.JobLayout(&job,&swing,result) && !result.Legacy());
    CHECK(result.swing==240 && result.time==556 && result.hair==80 && result.arm==144);
    fields[2].offset=208;
    CHECK(meta.JobLayout(&job,&swing,result) && result.Legacy());
    fields[2].offset=240;
    for (auto& f : fields) {
        const int saved=f.offset;
        f.offset=900;
        CHECK(!meta.JobLayout(&job,&swing,result));
        f.offset=saved;
    }
    fields[1].offset=80; CHECK(!meta.JobLayout(&job,&swing,result)); fields[1].offset=144;
    fields[4].offset=8; CHECK(!meta.JobLayout(&job,&swing,result)); fields[4].offset=0;
    fields[2].type=&array; CHECK(!meta.JobLayout(&job,&swing,result)); fields[2].type=&swing;
    fields[3].code=0x08; CHECK(!meta.JobLayout(&job,&swing,result)); fields[3].code=0x0c;
    CHECK(meta.JobLayout(&job,&swing,result));
}
static void TestSwingDiscovery() {
    using namespace gbb;
    constexpr uint32_t imageSize = 0x4000, unwind = 0x3000, slot = 0x3020;
    constexpr uint32_t swing = 0x1100, quartz = 0x1400, wrapper = 0x1500, duplicate = 0x1700;
    constexpr uint32_t deltaCall = swing + 0x64;
    constexpr int32_t swingOffset = 0xf0, timeOffset = 0x238;
    auto* bytes = static_cast<unsigned char*>(VirtualAlloc(nullptr, imageSize, MEM_RESERVE|MEM_COMMIT, PAGE_EXECUTE_READWRITE));
    CHECK(bytes);
    auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(bytes);
    dos->e_magic = IMAGE_DOS_SIGNATURE; dos->e_lfanew = 0x80;
    auto* nt = reinterpret_cast<IMAGE_NT_HEADERS64*>(bytes + dos->e_lfanew);
    nt->Signature = IMAGE_NT_SIGNATURE;
    nt->FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64;
    nt->FileHeader.NumberOfSections = 2;
    nt->FileHeader.SizeOfOptionalHeader = sizeof(IMAGE_OPTIONAL_HEADER64);
    nt->OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC;
    nt->OptionalHeader.SizeOfImage = imageSize;
    nt->OptionalHeader.SizeOfHeaders = 0x400;
    auto* sections = IMAGE_FIRST_SECTION(nt);
    sections[0].VirtualAddress = 0x1000; sections[0].Misc.VirtualSize = 0x1000;
    sections[0].Characteristics = IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_EXECUTE;
    sections[1].VirtualAddress = 0x3000; sections[1].Misc.VirtualSize = 0x1000;
    sections[1].Characteristics = IMAGE_SCN_MEM_READ | IMAGE_SCN_MEM_WRITE;

    bytes[unwind] = 1;
    RUNTIME_FUNCTION functions[] = {
        {swing, swing + 0x200, unwind}, {quartz, quartz + 0x50, unwind},
        {wrapper, wrapper + 0x100, unwind}, {duplicate, duplicate + 0x100, unwind}
    };
    const auto base = reinterpret_cast<DWORD64>(bytes);
    CHECK(RtlAddFunctionTable(functions, static_cast<DWORD>(std::size(functions)), base));
    const auto module = reinterpret_cast<HMODULE>(bytes);
    const auto delta = reinterpret_cast<void*>(&gbb::Delta);
    std::memcpy(bytes + slot, &delta, sizeof(delta));
    auto copy = [&](uint32_t at, std::initializer_list<unsigned char> op) {
        std::memcpy(bytes + at, op.begin(), op.size());
    };
    auto relativeTarget = [&](uint32_t returned, uint32_t target) {
        const int32_t displacement = static_cast<int32_t>(target) - static_cast<int32_t>(returned);
        std::memcpy(bytes + returned - 4, &displacement, sizeof(displacement));
    };
    auto writeWrapper = [&](uint32_t entry, const profile::QuartzVariant& form) {
        const auto quartzArgs = entry + 0x30;
        std::memcpy(bytes + quartzArgs, form.quartzArgs, form.quartzArgsSize);
        bytes[quartzArgs + form.quartzArgsSize] = 0xe8;
        relativeTarget(quartzArgs + form.quartzArgsSize + 5, quartz);
        const auto swingArgs = entry + 0x68;
        std::memcpy(bytes + swingArgs, form.swingArgs, form.swingArgsSize);
        std::memcpy(bytes + swingArgs + 3, &swingOffset, sizeof(swingOffset));
        bytes[swingArgs + form.swingArgsSize] = 0xe8;
        const auto returned = swingArgs + form.swingArgsSize + 5;
        relativeTarget(returned, swing);
        return returned;
    };

    for (unsigned cpu = 0; cpu < 2; ++cpu) {
        const auto& form = profile::QuartzVariants[cpu];
        std::memset(bytes + 0x1000, 0x90, 0x1000);
        std::memcpy(bytes + swing, profile::Entry, sizeof(profile::Entry));
        bytes[swing + 11] = 0x58; // A different stack reservation.
        std::memcpy(bytes + quartz, form.prefix, 12);
        const auto wrapperReturn = writeWrapper(wrapper, form);
        copy(swing + 0x20, {0x48, 0x89, 0xcf}); // mov rdi, rcx
        copy(deltaCall, {0xff, 0x15});
        relativeTarget(deltaCall + 6, slot);
        const auto load = swing + 0x40;
        const auto add = deltaCall + 6;
        const auto store = add + 0x20;
        if (cpu == 0) {
            copy(load, {0xf3, 0x0f, 0x10, 0xb7}); // movss xmm6, [rdi+clock]
            copy(add, {0xf3, 0x0f, 0x58, 0xc6}); // addss xmm0, xmm6
            copy(store, {0xf3, 0x0f, 0x11, 0x87}); // movss [rdi+clock], xmm0
        } else {
            copy(load, {0xc5, 0xfa, 0x10, 0xb7}); // vmovss xmm6, [rdi+clock]
            copy(add, {0xc5, 0xca, 0x58, 0xc0}); // vaddss xmm0, xmm6, xmm0
            copy(store, {0xc5, 0xfa, 0x11, 0x87}); // vmovss [rdi+clock], xmm0
        }
        std::memcpy(bytes + load + 4, &timeOffset, sizeof(timeOffset));
        std::memcpy(bytes + store + 4, &timeOffset, sizeof(timeOffset));
        const auto found = profile::ScanSwing(module, swingOffset, timeOffset);
        CHECK(found.count == 1);
        const auto& candidate = found.values[0];
        CHECK(candidate.entry == swing && candidate.wrapperReturn == wrapperReturn && candidate.deltaSlot == slot);
        CHECK(profile::ObservedDelta(module, candidate, base + deltaCall + 6, delta));
        CHECK(!profile::ObservedDelta(module, candidate, base + deltaCall + 7, delta));
        CHECK(!profile::ObservedDelta(module, candidate, base + deltaCall + 6, bytes));
        CHECK(!profile::ScanSwing(module, swingOffset, profile::SwingTime).count);
        CHECK(!profile::ScanSwing(module, profile::Swing, timeOffset).count);
        // December Campus build moves the subjob by 32 bytes but retains the old clock.
        constexpr int32_t retainedClock = 556;
        std::memcpy(bytes + load + 4, &retainedClock, sizeof(retainedClock));
        std::memcpy(bytes + store + 4, &retainedClock, sizeof(retainedClock));
        const auto current = profile::ScanSwing(module, 240, retainedClock);
        CHECK(current.count == 1 && current.AllowsWrapper(swing, base, base + wrapperReturn));
        CHECK(!current.AllowsWrapper(swing, base, base + wrapperReturn + 1));
        CHECK(!profile::ScanSwing(module, 208, retainedClock).count);
        std::memcpy(bytes + load + 4, &timeOffset, sizeof(timeOffset));
        std::memcpy(bytes + store + 4, &timeOffset, sizeof(timeOffset));

        bytes[add + 2] ^= 1;
        CHECK(!profile::ScanSwing(module, swingOffset, timeOffset).count);
        bytes[add + 2] ^= 1;
        sections[1].Characteristics |= IMAGE_SCN_MEM_EXECUTE;
        CHECK(!profile::ScanSwing(module, swingOffset, timeOffset).count);
        sections[1].Characteristics &= ~IMAGE_SCN_MEM_EXECUTE;
        if (cpu == 1) {
            const auto duplicateReturn = writeWrapper(duplicate, form);
            const auto shared = profile::ScanSwing(module, swingOffset, timeOffset);
            CHECK(shared.count == 2);
            CHECK(shared.values[0].wrapperReturn == wrapperReturn && shared.values[1].wrapperReturn == duplicateReturn);
            for (unsigned i = 0; i < shared.count; ++i) {
                const auto& site = shared.values[i];
                CHECK(site.entry == swing && site.deltaReturn == deltaCall + 6 && site.deltaSlot == slot);
                CHECK(profile::ObservedDelta(module, site, base + deltaCall + 6, delta));
            }
            CHECK(!profile::VerifyCaller(base + deltaCall + 6, module, delta));
            CHECK(shared.AllowsWrapper(swing, base, base + wrapperReturn));
            CHECK(shared.AllowsWrapper(swing, base, base + duplicateReturn));
            CHECK(!shared.AllowsWrapper(swing, base, base + duplicateReturn + 1));
            CHECK(!shared.AllowsWrapper(swing + 1, base, base + duplicateReturn));

            auto conflicts = shared;
            CHECK(!conflicts.Add(shared.values[1]));
            CHECK(!conflicts.Add({swing, deltaCall + 7, slot, duplicateReturn + 1}));
            CHECK(!conflicts.Add({swing, deltaCall + 6, slot + 8, duplicateReturn + 1}));
            CHECK(!conflicts.Add({swing + 1, deltaCall + 6, slot, duplicateReturn + 1}));
        }
    }
    CHECK(RtlDeleteFunctionTable(functions)); CHECK(VirtualFree(bytes, 0, MEM_RELEASE));
}
static void TestSceneForceReaderProfile() {
    using namespace gbb;
    auto* bytes=static_cast<unsigned char*>(VirtualAlloc(nullptr,0x1000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    CHECK(bytes);
    const auto base=reinterpret_cast<uintptr_t>(bytes);
    bytes[0x800]=1; // valid minimal UNWIND_INFO
    auto v=profile::SwingPropertyReaders[0];
    v.reader=0x100; v.end=0x110; v.callReturn=0x220;
    RUNTIME_FUNCTION function{v.reader,v.end,0x800};
    CHECK(RtlAddFunctionTable(&function,1,base));
    std::memset(bytes+v.reader,0x90,v.end-v.reader);
    v.fingerprint=14695981039346656037ull;
    for (uint32_t i=v.reader; i<v.end; ++i) v.fingerprint=(v.fingerprint^bytes[i])*1099511628211ull;
    const auto args=v.callReturn-5-sizeof(v.callArguments);
    std::memcpy(bytes+args,v.callArguments,sizeof(v.callArguments));
    bytes[v.callReturn-5]=0xe8;
    const int32_t displacement=static_cast<int32_t>(v.reader)-static_cast<int32_t>(v.callReturn);
    std::memcpy(bytes+v.callReturn-4,&displacement,sizeof(displacement));
    CHECK(profile::MatchesSwingPropertyReader(base,0x1000,v));
    CHECK(!profile::MatchesSwingPropertyReader(base,0x200,v));
    bytes[args]^=1; CHECK(!profile::MatchesSwingPropertyReader(base,0x1000,v)); bytes[args]^=1;
    bytes[v.callReturn-4]^=1; CHECK(!profile::MatchesSwingPropertyReader(base,0x1000,v)); bytes[v.callReturn-4]^=1;
    bytes[v.end-1]^=1; CHECK(!profile::MatchesSwingPropertyReader(base,0x1000,v)); bytes[v.end-1]^=1;
    ++v.end; CHECK(!profile::MatchesSwingPropertyReader(base,0x1000,v));
    CHECK(RtlDeleteFunctionTable(&function)); CHECK(VirtualFree(bytes,0,MEM_RELEASE));
}
int wmain() {
    gbb::BridgeTestAccess::Run(); TestProfile(); TestCampusMetadata(); TestSwingDiscovery(); TestSceneForceReaderProfile();
    std::puts("Core tests: stream/write gates, bounded traces, SSE/AVX PE/unwind guards and forwarding-only any-thread shutdown passed.");
    return 0;
}
