#pragma once
// Borrow only verified clip-to-graph edges. Never change graph outputs,
// job playables, clip sampling times or the actor's native clock.
class ActorInputIsolation
{
    struct alignas(16) Handle {
        std::array<unsigned char, 16> bytes{};
        bool Empty() const
        {
            uintptr_t pointer{};
            std::memcpy(&pointer, bytes.data(), sizeof(pointer));
            return pointer == 0;
        }
        bool operator==(const Handle& other) const
        {
            if (Empty() && other.Empty()) return true;
            return std::memcmp(bytes.data(), other.bytes.data(), sizeof(uintptr_t) + sizeof(uint32_t)) == 0;
        }
    };

    struct Edge {
        Handle parent, source;
        int port{};
        float weight{};
        bool detached{}, reconnected{};
    };
    Handle graph;
    std::vector<Handle> outputs;
    std::vector<Edge> edges;
    const void *outputAt{}, *outputSource{}, *nodeValid{}, *nodeType{}, *inputCount{}, *inputAt{},
        *reverse{}, *connect{}, *disconnect{}, *getWeight{}, *setWeight{}, *graphValid{};
    void *nativeClipType{}, *motionClipType{};
    using ClassFromType = void*(*)(void*);
    ClassFromType classFromType{};
    double nextCheck{};
    static bool Fail(const char* reason)
    {
        if (g_hostContext.logInfo)
            g_hostContext.logInfo("[GakuMotion][ActorInputIsolation] unavailable=%s", reason);
        return false;
    }
    static void* Call(const void* method, void* object, void** args = nullptr)
    {
        void* ex = nullptr;
        void* boxed = g_faceRuntime.invoke(method, object, args, &ex);
        return ex ? nullptr : boxed;
    }
    template<class T>
    static bool Read(const void* method, void* object, T& value, void** args = nullptr)
    {
        void* boxed = Call(method, object, args);
        void* data = boxed ? g_safeBones.unbox(boxed) : nullptr;
        if (!data) return false;
        std::memcpy(&value, data, sizeof(T));
        return true;
    }
    bool ReadOutput(void* graph, int index, Handle& source) const
    {
        Handle handle;
        unsigned char present{};
        void* args[]{&index, handle.bytes.data()};
        return Read(outputAt, graph, present, args) && present &&
            Read(outputSource, handle.bytes.data(), source);
    }


    bool Valid(Handle& node) const {
        unsigned char valid{};
        return !node.Empty() && Read(nodeValid,node.bytes.data(),valid) && valid;
    }
    bool Source(Edge& e,Handle& value) const {
        int count{};
        void* args[]{&e.port};
        return Valid(e.parent) && Read(inputCount,e.parent.bytes.data(),count) && e.port<count &&
            Read(inputAt,e.parent.bytes.data(),value,args);
    }
    bool Reverse(Edge& e,Handle& dest) const {
        int zero=0; void* args[]{&zero};
        return Valid(e.source) && Read(reverse,e.source.bytes.data(),dest,args);
    }
    bool Weight(Edge& e,float& value) const {
        void* args[]{&e.port};
        return Read(getWeight,e.parent.bytes.data(),value,args) && std::isfinite(value);
    }
    bool Clip(Handle& h,bool& clip) const {
        if (!Valid(h)) return false;
        auto* type=Call(nodeType,h.bytes.data());
        auto* klass=type ? classFromType(type) : nullptr;
        if (!klass) return false;
        clip=klass==nativeClipType || klass==motionClipType;
        return true;
    }
public:
    bool Prepare(void* graphClass,void* graphValue,unsigned actorOutputCount) {
        if (!graphValue || !actorOutputCount || actorOutputCount>32 || !edges.empty()) return false;
        *this = {};
        const auto metadata = GroundShadowProbeBootstrap::Resolve(g_gameAssembly).method;
        auto unityType = [](const char* name) {
            void* type = FindClass("UnityEngine.CoreModule.dll", "UnityEngine.Playables", name);
            return type ? type : FindClass("UnityEngine.DirectorModule.dll", "UnityEngine.Playables", name);
        };
        void* handle = unityType("PlayableHandle");
        void* output = unityType("PlayableOutputHandle");
        motionClipType = FindClass("vl-unity.Runtime.dll","VL.Animation","MotionClipPlayable");
        nativeClipType = FindClass("UnityEngine.AnimationModule.dll", "UnityEngine.Animations", "AnimationClipPlayable");
        using ValueSize = int(*)(void*, uint32_t*);
        auto size = reinterpret_cast<ValueSize>(GetProcAddress(g_gameAssembly, "il2cpp_class_value_size"));
        classFromType = reinterpret_cast<ClassFromType>(GetProcAddress(g_gameAssembly, "il2cpp_class_from_system_type"));
        uint32_t alignment{};
        if (!handle || !output || !nativeClipType || !size || !classFromType ||
            size(handle, &alignment) != sizeof(Handle) || size(output, &alignment) != sizeof(Handle))
            return Fail("playable_types");
        outputAt = metadata.Find(graphClass, "GetOutputInternal", false, {0x02}, {{0x08}, {0x11, output, true}});
        outputSource = metadata.Find(output, "GetSourcePlayable", false, {0x11, handle}, {});
        nodeValid = metadata.Find(handle, "IsValid", false, {0x02}, {});
        nodeType = metadata.Find(handle, "GetPlayableType", false, {0x12}, {});
        inputCount = metadata.Find(handle, "GetInputCount", false, {0x08}, {});
        inputAt = metadata.Find(handle, "GetInputHandle", false, {0x11, handle}, {{0x08}});

        std::memcpy(graph.bytes.data(),graphValue,sizeof(Handle));
        graphValid=metadata.Find(graphClass,"IsValid",false,{0x02},{});
        reverse=metadata.Find(handle,"GetOutputHandle",false,{0x11,handle},{{0x08}});
        connect=metadata.Find(graphClass,"ConnectInternal",false,{0x02},{{0x11,handle},{0x08},{0x11,handle},{0x08}});
        disconnect=metadata.Find(graphClass,"DisconnectInternal",false,{0x01},{{0x11,handle},{0x08}});
        getWeight=metadata.Find(handle,"GetInputWeightFromIndex",false,{0x0c},{{0x08}});
        setWeight=metadata.Find(handle,"SetInputWeightFromIndex",false,{0x01},{{0x08},{0x0c}});
        if (!graphValid || !outputAt || !outputSource || !nodeValid || !nodeType || !inputCount || !inputAt ||
            !reverse || !connect || !disconnect || !getWeight || !setWeight) return Fail("edge_methods");
        std::vector<Handle> nodes;
        auto enqueue=[&](Handle h){
            if (std::find(nodes.begin(),nodes.end(),h)==nodes.end()) nodes.push_back(h);
        };
        for(unsigned i=0;i<actorOutputCount;++i){
            Handle root;
            if(!ReadOutput(graphValue,i,root)) return Fail("actor_output");
            outputs.push_back(root);
            if(root.Empty()) continue;
            bool clip{};
            if(!Clip(root,clip) || clip) return Fail("unverified_or_direct_clip_output");
            enqueue(root);
        }
        std::vector<Edge> plan;
        for(size_t i=0;i<nodes.size();++i){
            if(nodes.size()>512) return Fail("graph_size");
            auto parent=nodes[i];
            int count{};
            if(!Read(inputCount,parent.bytes.data(),count) || count<0 || count>64) return Fail("input_count");
            for(int port=0;port<count;++port){
                Edge e{parent,{},port};
                if(!Source(e,e.source)) return Fail("source");
                if(e.source.Empty()) continue;
                bool clip{};
                if(!Clip(e.source,clip)) return Fail("source_type");
                if(!clip){enqueue(e.source);continue;}
                // Keep wrappers and mixed jobs connected. Walk down to clips
                // with no connected inputs, including unused Unity ports.
                int children{};
                if(!Read(inputCount,e.source.bytes.data(),children) || children<0 || children>64) return Fail("clip_inputs");
                bool connected=false;
                for(int j=0;j<children;++j){
                    Edge child{e.source,{},j};
                    if(!Source(child,child.source)) return Fail("clip_child");
                    if(!child.source.Empty()){connected=true;break;}
                }
                if(connected){enqueue(e.source);continue;}
                Handle dest;
                if(!Reverse(e,dest) || !(dest==parent) || !Weight(e,e.weight)) return Fail("port_or_weight");
                for(const auto& prior:plan) if(prior.source==e.source) return Fail("ambiguous_port");
                plan.push_back(e);
            }
        }
        if(plan.empty()) return Fail("no_clip_edges");
        edges=std::move(plan);
        return true;
    }
    bool Detach(double now) {
        nextCheck=now+0.25;
        for(auto& e:edges){
            Handle current;
            if(!Source(e,current) || !(current==e.source)) return false;
            void* args[]{e.parent.bytes.data(),&e.port}; void* ex=nullptr;
            e.detached=true;
            g_faceRuntime.invoke(disconnect,graph.bytes.data(),args,&ex);
            if(ex || !Source(e,current) || !current.Empty()) return Fail("detach_failed");
        }
        if(g_hostContext.logInfo) g_hostContext.logInfo("[GakuMotion][ActorInputIsolation] detached=%zu",edges.size());
        return !edges.empty();
    }
    bool Check(void* value,double now){
        if(now<nextCheck) return true;
        nextCheck=now+0.25;
        for(size_t i=0;i<outputs.size();++i){
            Handle h;
            if(!ReadOutput(value,static_cast<int>(i),h) || !(h==outputs[i])) return false;
        }
        for(auto& e:edges){
            Handle h;
            if(!e.detached || !Valid(e.source) || !Source(e,h) || !h.Empty()) return false;
        }
        return true;
    }
    bool Restore(){
        if(edges.empty()){*this={};return true;}
        unsigned char valid{};
        if(!Read(graphValid,graph.bytes.data(),valid)) return false;
        if(!valid){*this={};return true;}
        bool ok=true;
        for(auto it=edges.rbegin();it!=edges.rend();++it){
            auto& e=*it;
            if(!e.detached) continue;
            Handle h;
            if(!Source(e,h)){ok=false;continue;}
            if(h.Empty()){
                Handle dest;
                if(!Reverse(e,dest) || !dest.Empty()){ok=false;continue;}
                int zero=0;unsigned char connected{};
                void* args[]{e.source.bytes.data(),&zero,e.parent.bytes.data(),&e.port};
                if(!Read(connect,graph.bytes.data(),connected,args) || !connected){ok=false;continue;}
                e.reconnected=true;
                if(!Source(e,h) || !(h==e.source)){ok=false;continue;}
            }
            // Another owner may have replaced the edge. Never overwrite it.
            if(e.reconnected && h==e.source){
                void* args[]{&e.port,&e.weight};void* ex=nullptr;float weight{};
                g_faceRuntime.invoke(setWeight,e.parent.bytes.data(),args,&ex);
                if(ex || !Weight(e,weight) || weight!=e.weight){ok=false;continue;}
            }
            e.detached=false;
        }
        if(ok) *this={};
        return ok;
    }
    size_t ClipCount() const {return edges.size();}
};
