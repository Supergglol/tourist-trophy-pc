// Isolated CORE execution, with the normal main thread and private RAM.
int checkPalHeap(Machine& m,Session& session){
    struct Route {unsigned ctor,link,reg,table;};
    constexpr Route routes[]={
        {0x258d48,0x1068ac,16,0x5b8c18},{0x1a7090,0x107048,16,0x5b13b0},
        {0x2589d0,0x109578,17,0x5b8160},{0x26f1e0,0x10caf0,18,0x5bb980},
        {0x270748,0x10f83c,18,0x5bbf68},{0x2738b0,0x10bd6c,16,0x5bcd90},
        {0x26ead8,0x10d894,16,0x5bb478},{0x273da8,0x110130,16,0x5bd370},
        {0x271a78,0x110af8,17,0x5bc600},{0x262ab0,0x111558,16,0x5ba6a8}};
    const auto index=std::stoul(std::getenv("TT_CHECK_HEAP"));
    require(index<std::size(routes) && session.argv && !std::getenv("TT_CARD"));
    const auto route=routes[index];
    const auto owner=session.current;
    const State before=m;
    {
        // Isolated constructor input, independent of the active heap.
        constexpr unsigned object=0x1d00000;
        m.lo[29]=0x1ff0000;
        m.lo[28]=0x627370;
        m.lo[4]=m.lo[route.reg]=object;
        m.lo[31]=route.link;
        m.pc=route.ctor;
        require(m.read(route.link-8,4)==(0x0c000000|(route.ctor>>2)));
        m.store(object+0x64,4,0);
        try {
            // Asset decompression can take millions of basic blocks.
            // Session::advance retains the normal transition watchdog.
            for(unsigned n=0;n<50000000 && (session.current!=owner || m.pc!=route.link);++n)
                if(!session.advance(m))break;
        }catch(const std::exception& e){std::cerr<<e.what()<<"\n";}
        bool ok=session.current==owner && m.pc==route.link && m.read(object+0x64,4)==route.table &&
                m.lo[route.reg]==object && m.lo[29]==0x1ff0000;
        std::cerr<<"PAL heap "<<std::hex<<route.ctor<<" PC "<<m.pc<<" table "
                 <<m.read(object+0x64,4)<<(ok?" OK":" FAIL")<<std::dec<<"\n";
        static_cast<State&>(m)=before;
        return ok?0:1;
    }

}

#include "pal_registry_tests.inc"
#include "pal_handle_tests.inc"
#include "pal_callback_tests.inc"
#include "pal_backlink_tests.inc"
#include "pal_nested_tests.inc"
#include "pal_family60_tests.inc"
#include "pal_free_tests.inc"
#include "pal_obj35_tests.inc"
#include "pal_tree35_tests.inc"
#include "pal_ex10_tests.inc"
#include "pal_h10_tests.inc"
#include "pal_link8_tests.inc"
#include "pal_reg8_tests.inc"
#include "pal_root_script_tests.inc"
#include "pal_action_context_tests.inc"
#include "pal_disc_strb_tests.inc"
#include "pal_child_script_tests.inc"
#include "pal_component_tests.inc"
#include "pal_message_tests.inc"
#include "pal_pool_tests.inc"
static int checkPalCaller(){
    checkPalDiscStrb();
    checkPalRootScripts();
    checkPalActionContext();
    // Test the allocation-site constructor without calling the live allocator.
    for(auto name:{"skin-ram.bin","novice5-local.bin","novice6-local.bin"}){
        Machine m;
        Session session;
        session.argv=1;
        std::ifstream in(name,std::ios::binary);
        in.seekg(-std::streamoff(m.ram.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
        constexpr unsigned object=0x1d00000;
        require(m.read(0x26e7bc,4)==(0x0c000000|(0x274248>>2)));
        m.lo[4]=m.lo[18]=object;
        m.lo[29]=0x1ff0000;
        m.lo[28]=0x627370;
        m.lo[31]=0x26e7c4;
        m.store(object+0x974,4,0);
        m.pc=0x274248;
        for(unsigned n=0;n<8192 && m.pc!=0x26e7c4;++n)require(session.advance(m));
        require(m.pc==0x26e7c4 && m.lo[18]==object && m.lo[29]==0x1ff0000);
        require(m.read(object+0x974,4)==0x5bd880 && m.read(0x5bd88c,4)==0x2742e8);
        std::cerr<<name<<" factory ctor 274248 table 5bd880 OK\n";
        checkPalBacklinks(m,session);
        checkPalRegistry(m,session);
        if(std::string_view(name)=="skin-ram.bin")checkPalHandles(m,session);
        checkPalCallbacks(m,session);
        checkPalPairedOwner(m,session);
        checkPalNested(m,session);
        checkPalFamily60(m,session);
        checkPalFree(m,session);
        checkPalObj35(m,session);
        checkPalComponents(m,session);
        checkPalMessages(m,session);
        checkPalPools(m,session);
        checkPalReg8(m,session);
        checkPalEx10(m,session);
        checkPalH10(m,session);
        // Event construction retains a weak reference in this disposable RAM.
        checkPalTree35(m,session);
        checkPalLink8(m,session);
        // The earlier suites allocate in this same guest heap. Reload
        // before following the captured script objects and their links.
        in.clear();
        in.seekg(-std::streamoff(m.ram.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
        Session childSession;
        childSession.argv=1;
        checkPalChildScript(m,childSession);
    }
    struct Route {unsigned entry,call,slot;};
    constexpr Route routes[]={{0x1064c8,0x106294,0xa4},{0x1063e0,0x1060f8,0x94},
                              {0x106410,0x106170,0x94}};
    for(auto name:{"skin-ram.bin","novice5-local.bin","novice6-local.bin"})
    for(auto route:routes){
        Machine m;
        Session session;
        session.argv=1;
        std::ifstream in(name,std::ios::binary);
        in.seekg(-std::streamoff(m.ram.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
        constexpr unsigned done=0xabcdef;
        m.lo[29]=0x1ff0000;
        m.lo[31]=done;
        m.pc=route.entry;
        m.lo[4]=0; // Zero-argument value selects the fallthrough of 106148.
        const auto object=m.read(0x57cbd8,4);
        const auto count=m.read(object+0xa4,4);
        const auto table=m.read(object+0x64,4);
        const auto target=m.read(table+route.slot,4);
        require(count<=1 && target==(route.slot==0x94?0x101c60:0x101d40));
        bool result=false;
        for(unsigned n=0;n<128;++n){
            if(m.pc==done || m.lo[31]==route.call+8){
                result=true;
                break;
            }
            auto pc=m.pc;
            if(!session.advance(m)){
                std::cerr<<"Missing caller block "<<std::hex<<pc<<"\n";
                return 1;
            }
        }
        std::cerr<<name<<" count "<<count<<" entry "<<std::hex<<route.entry<<" PC "<<m.pc<<" link "<<m.lo[31]<<std::dec<<"\n";
        require(result && m.read(object+0xa4,4)==(route.entry==0x1063e0?count:0));
        if(count || route.slot==0x94)require(m.pc==target && m.lo[4]==object && m.lo[31]==route.call+8);
        else require(m.pc==done && m.lo[29]==0x1ff0000);
        if(route.entry==0x106410)require(m.lo[5]==m.read(0x57cd6c,4));
    }
    struct Construction {unsigned ctor,link,reg,table,last;};
    constexpr Construction constructors[]={{0x2581a0,0x10951c,22,0x5b8b70,0x109984},
        {0x26f0c0,0x10a094,23,0x5bbec0,0x10a7cc},{0x26f0c0,0x10ca6c,30,0x5bbec0,0x10d278}};
    for(auto name:{"skin-ram.bin","novice5-local.bin","novice6-local.bin"})
    for(auto route:constructors){
        Machine m;
        Session session;
        session.argv=1;
        std::ifstream in(name,std::ios::binary);
        in.seekg(-std::streamoff(m.ram.size()),std::ios::end);
        require(bool(in.read(reinterpret_cast<char*>(m.ram.data()),m.ram.size())));
        constexpr unsigned object=0x1ff0010;
        m.lo[29]=object-16;
        m.lo[28]=0x627370;
        m.lo[4]=m.lo[route.reg]=object;
        m.lo[31]=route.link;
        m.pc=route.ctor;
        bool returned=false;
        unsigned hits=0;
        for(unsigned n=0;n<8192;++n){
            if(m.pc==route.link){
                require(m.read(object+0x134,4)==route.table && m.lo[route.reg]==object);
                returned=true;
            }
            if(returned && (m.lo[31]==route.last+8 ||
                            (!hits && route.reg!=30 && m.lo[31]==route.last-0x28+8))){
                const bool final=m.lo[31]==route.last+8;
                require(m.lo[4]==object && m.read(object+0x134,4)==route.table &&
                        m.pc==m.read(route.table+(final?0x24:0x54),4));
                ++hits;
                if(final)break;
            }
            if(!session.advance(m))break;
        }
        std::cerr<<name<<" ctor "<<std::hex<<route.ctor<<" PC "<<m.pc<<" link "<<m.lo[31]
                 <<" hits "<<std::dec<<hits<<"\n";
        require(returned && hits==(route.reg==30?1:2) && m.lo[31]==route.last+8);
    }
    return 0;
}
