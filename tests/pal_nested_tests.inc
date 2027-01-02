// Isolated type witnesses, not a reconstruction of a specific menu file.
// The collection shapes are test inputs. Array methods and value objects
// are from the guest. Keep the fixture in a disposable copy of RAM.
static void checkPalNested(Machine& m,Session& session){
    constexpr unsigned sp=0x1d80000,done=0x100008,arena=0x1c80000;
    constexpr unsigned out=arena+0x1000,desc=arena+0x2000;
    auto rd=[&](unsigned p){return unsigned(m.read(p,4));};
    auto start=[&](unsigned pc,unsigned arg=0){
        static_cast<State&>(m)=State{};
        m.lo[4]=arg;
        m.lo[28]=0x627370;
        m.lo[29]=sp;
        m.lo[31]=done;
        m.pc=pc;
    };
    auto until=[&](unsigned pc,unsigned link){
        for(unsigned n=0;n<8192 && (m.pc!=pc || m.lo[31]!=link);++n)
            if(!session.advance(m))break;
        if(m.pc!=pc || m.lo[31]!=link)
            std::cerr<<std::hex<<"Nested stop "<<m.pc<<"/"<<m.lo[31]
                     <<" expected "<<pc<<"/"<<link<<std::dec<<"\n";
        require(m.pc==pc && m.lo[31]==link);
    };
    const unsigned strings=0x1ff7078,numbers=0x1ff70fc;
    require(rd(strings+4)==0x5da308 && rd(numbers+4)==0x5da308);
    const unsigned str=rd(rd(strings+20)),num=rd(rd(numbers+20)),num2=rd(rd(numbers+20)+4);
    require(rd(str+4)==0x5dc778 && rd(num+4)==0x5db238 && rd(num2+4)==0x5db238);
    require(rd(num+16) && rd(str+16) && rd(rd(str+16)-16));
    auto array=[&](unsigned obj,std::initializer_list<unsigned> elements){
        start(0x436a70,obj);
        until(done,done);
        require(rd(obj+4)==0x5da308 && !rd(obj+20) && !rd(obj+24));
        // Supply bounded storage without using the live heap.
        const unsigned begin=obj+64,end=begin+unsigned(elements.size())*4;
        m.store(obj+20,4,begin);
        m.store(obj+24,4,end);
        m.store(obj+28,4,end);
        unsigned i=0;
        for(unsigned v:elements){
            const unsigned slot=begin+i*4,ref=rd(v);
            m.store(slot,4,0);
            m.store(sp+256,4,v);
            start(0x436ef8,obj);
            m.lo[5]=i++;
            m.lo[6]=sp+256;
            until(done,done);
            require(rd(slot)==v && rd(v)==ref+1);
        }
    };
    constexpr unsigned pair=arena,triple=arena+128,row=arena+256,outer=arena+384,list=arena+512;
    array(pair,{str,num});
    array(triple,{str,num,num2});
    array(row,{num,triple});
    array(outer,{row});
    array(list,{pair});
    auto get=[&](unsigned pc,unsigned obj,unsigned index,unsigned value){
        until(0x436e98,pc+8);
        require(m.lo[4]==obj && m.lo[5]==index);
        until(pc+8,pc+8);
        require(m.lo[2]==rd(obj+20)+index*4 && rd(unsigned(m.lo[2]))==value);
    };
    auto scalar=[&](unsigned pc,unsigned item){
        until(0x440810,pc+8);
        require(m.lo[4]==item);
        until(pc+8,pc+8);
        require(m.lo[2]==sx(rd(item+16)));
    };
    auto stringValue=[&](unsigned pc,unsigned dest){
        until(0x451d18,pc+8);
        require(m.lo[4]==dest && m.lo[5]==str);
        until(pc+8,pc+8);
        require(rd(dest)==rd(str+16));
    };
    m.store(desc+4,4,out);
    start(0x3f6c34);
    m.lo[22]=desc;
    m.store(sp+0x50,4,list);
    m.store(sp+0x154,4,1);
    get(0x3f6ca0,list,0,pair);
    get(0x3f6cdc,pair,0,str);
    require(rd(sp+0x70)==pair && m.lo[16]==out+8 && m.lo[18]==1);
    stringValue(0x3f6cfc,sp+0x80);
    // Independent continuation after the preceding string assignment.
    m.pc=0x3f6d9c;
    get(0x3f6db4,pair,1,num);
    scalar(0x3f6dd0,num);
    start(0x3f712c);
    m.lo[23]=desc;
    m.store(sp+0x50,4,outer);
    m.store(sp+0x160,4,1);
    get(0x3f7164,outer,0,row);
    get(0x3f7194,row,0,num);
    scalar(0x3f71b0,num);
    get(0x3f7218,row,1,triple);
    require(rd(out)==1 && rd(sp+0x70)==row);
    get(0x3f7244,triple,0,str);
    stringValue(0x3f7264,sp+0x90);
    require(rd(sp+0x80)==triple);
    m.pc=0x3f7338;
    m.lo[16]=out+0x100;
    m.lo[3]=rd(sp+0x90);
    get(0x3f7354,triple,1,num);
    scalar(0x3f7370,num);
    until(0x56d5b8,0x3f73b4);
    require(rd(out+40)==rd(num+16) && m.lo[4]==triple);
    get(0x3f73d8,triple,2,num2);
    scalar(0x3f73f4,num2);
    start(0x3f7e18);
    m.lo[17]=sp+0xf0;
    m.lo[19]=desc;
    m.lo[2]=rd(num+16);
    m.store(sp+0xf0,4,pair);
    get(0x3f7e78,pair,1,num);
    scalar(0x3f7e94,num);
    std::cerr<<"PAL nested arrays OK\n";
    // Both original wrappers pass the same case-folding predicate. Cover
    // both predicate directions and both early exits without host ctype.
    constexpr unsigned lhs=out+128,rhs=out+160;
    m.store(desc+4,4,lhs);
    m.store(desc+8,4,2);
    for(unsigned entry:{0x32bf58u,0x32bf98u}){
        for(unsigned c:{65u,66u,67u}){
            m.store(lhs,2,c);
            m.store(rhs,2,66);
            start(entry,entry==0x32bf58?desc:rhs);
            m.lo[5]=entry==0x32bf58?rhs:1;
            m.lo[6]=entry==0x32bf58?1:desc;
            const auto left=entry==0x32bf58?c:66u,right=entry==0x32bf58?66u:c;
            until(0x53e818,0x53e63c);
            require(m.lo[4]==left && m.lo[5]==right);
            if(left>=right){
                until(0x53e818,0x53e660);
                require(m.lo[4]==right && m.lo[5]==left);
            }
            until(done,done);
            require(m.lo[2]==(left<right) && m.lo[29]==sp);
        }
    }
    std::cerr<<"PAL predicate wrappers OK\n";
    constexpr unsigned base=0x59a750;
    for(unsigned filter:{0u,0x599cd8u}){
        start(0x488bb8,1);
        m.lo[5]=filter;
        until(0x577600,0x4889f4);
        require(m.lo[5]==base && m.lo[6]==12 && m.lo[7]==1 && m.lo[8]==filter);
        until(0x476978,0x57763c);
        // Check the traversal after the lock acquisition. Each selected
        // method is tested only up to the call boundary.
        m.pc=0x57763c;
        unsigned hits=0;
        for(unsigned i=0;i<12;++i){
            const unsigned item=base+112*i;
            require(rd(item+100)==0x5ded68);
            if(filter && rd(item+48)!=filter)continue;
            const auto link=filter?0x577678u:0x5776c0u;
            until(0x487ac0,link);
            require(m.lo[4]==item && m.lo[5]==1 && m.lo[16]==item+(filter?0:112));
            ++hits;
            m.pc=link;
        }
        until(0x4769b8,0x5776d0);
        require(filter?(hits==2 || hits==3):hits==12);
    }
    std::cerr<<"PAL filtered traversal OK\n";
    // Both receiver families have live instances with empty +60, and
    // constant methods at slots 0x26c and 0x27c. Verify their return paths.
    for(unsigned obj:{0x9074a0u,0x94d690u,0x907370u,0x94d560u}){
        const auto table=rd(obj+4);
        const bool yes=table==0x5c7658;
        require((yes || table==0x5a8b90) && rd(obj)==2 && !rd(obj+0x60));
        for(unsigned site:{0x39e350u,0x39e418u,0x39e598u,0x39faf0u}){
            const bool lookup=site==0x39faf0;
            const unsigned method=lookup?(yes?0x377190:0x3950f8):(yes?0x348080:0x3950f0);
            require(rd(table+(lookup?0x26c:0x27c))==method);
            start(lookup?0x39fa90:site-24,obj);
            m.lo[16]=obj;
            m.lo[17]=1;
            until(method,site+8);
            require(m.lo[4]==obj);
            until(site+8,site+8);
            require(m.lo[2]==unsigned(yes));
        }
    }
    // Follow two guest getters through the original tail call. The -1
    // branch of 50ffc0 is tested separately from the lookup at 50ff44.
    for(unsigned getter:{0x512260u,0x5155f8u}){
        const unsigned ptr=getter==0x512260?0x7971a0u:0x7972e0u;
        start(0x511288,0x512018);
        m.lo[5]=getter;
        m.lo[6]=~0ull;
        m.lo[8]=0x543478;
        until(getter,0x5112cc);
        until(0x5112cc,0x5112cc);
        require(m.lo[2]==ptr);
        until(0x50fee0,done);
        require(m.lo[6]==ptr && m.lo[5]==~0ull);
        until(rd(rd(0x797190+4)+0x1c),0x50ff4c);
        require(m.lo[18]==ptr && m.lo[16]==~0ull);
        m.pc=0x50ffc0;
        until(getter==0x512260?0x510308:0x510a20,0x50fff0);
        require(m.lo[4]==ptr && m.lo[5]==~0ull);
    }
    std::cerr<<"PAL getter and object suffixes OK\n";
    // Two stack predicates. Exercise their original table stores separately
    // from the locked walk. Only the single-node list is a fixture.
    for(bool first:{true,false}){
        const unsigned pred=sp+(first?16:32), table=first?0x5c7300:0x5c72e0;
        const unsigned owner=arena+0x4000,head=owner+0x200,node=head+16;
        m.store(pred,4,0);
        start(first?0x36f404:0x37175c);
        // LUI in the preceding delay slot.
        m.lo[first?16:2]=0x5c0000;
        m.lo[18]=pred;
        until(first?0x43d280:0x3bb5b8,first?0x36f41c:0x371770);
        require(rd(pred)==table && !rd(table+16));
        m.store(owner+20,4,head);
        m.store(head,4,node);
        m.store(head+4,4,node);
        m.store(node,4,head);
        m.store(node+4,4,head);
        m.store(node+8,4,0x9074a0);
        start(0x373f10,owner+0x300);
        m.store(owner+0x310,4,owner);
        m.lo[5]=pred;
        until(0x476db0,0x38e0c8);
        require(m.lo[17]==pred && m.lo[16]==owner);
        m.pc=0x38e0c8;
        until(0x54f840,0x38e104);
        require(m.lo[4]==owner+16 && rd(m.lo[5])==owner && rd(m.lo[5]+4)==pred);
        until(first?0x54abb8:0x54ad28,0x54f8b4);
        require(m.lo[4]==pred && m.lo[5]==node+8 && rd(node+8)==0x9074a0);
    }
    std::cerr<<"PAL list predicates OK\n";
    // Enumerate the live serialization registry, including both null factories.
    // Pass the factory result to the version check and the original release.
    unsigned entry=rd(0x581080);
    for(unsigned i=0;i<6;++i){
        constexpr unsigned factories[]={0x27b310,0x27b1a0,0x27aed8,0x27ac90,0x2cfaa8,0x2d59f8};
        constexpr unsigned objects[]={0x629108,0x629100,0x6290f8,0x6290f0,0,0};
        const unsigned factory=factories[i],obj=objects[i],ops=rd(entry+8);
        require(entry && rd(ops)==factory);
        start(0x2cfe38,rd(entry+4));
        until(factory,0x2cfe60);
        until(done,done);
        require(m.lo[2]==obj && m.lo[29]==sp);
        if(obj){
            // Conditional dispatch after the separate buffer validation.
            constexpr unsigned readers[]={0x27afd0,0x27b250,0x27afd0,0x27ad88};
            start(0x2cfd2c);
            m.lo[18]=obj;
            m.lo[5]=out;
            m.lo[6]=rd(desc);
            until(readers[i],0x2cfd44);
            require(m.lo[4]==obj && m.lo[5]==out && m.lo[6]==rd(desc));
            start(0x19c604);
            m.lo[17]=obj;
            m.lo[18]=desc;
            m.lo[16]=out;
            until(0x2cfc80,0x19c624);
            require(m.lo[4]==obj && m.lo[5]==out && m.lo[6]==rd(desc));
            start(0x2cfe78,obj);
            until(factory-16,0x2cfea0);
            until(0x2cfea0,0x2cfea0);
            require(m.lo[2]==entry);
            until(factory+16,0x2cfeb0);
            require(m.lo[4]==obj && rd(ops+4)==factory+16);
            until(done,done);
            require(m.lo[29]==sp);
        }
        entry=rd(entry);
    }
    require(!entry);
    // Resume at the allocator return. The constructor and type selection
    // are guest code. Bit 2 is an explicit input to the second caller.
    for(unsigned pc:{0x196938u,0x196968u,0x196998u,0x1969c8u,0x196a10u}){
        constexpr unsigned object=arena+0x5000;
        const unsigned table=pc==0x196938?0x5b0420:pc==0x196968?0x5b02c0:
                             pc==0x196998?0x5b0160:pc==0x1969c8?0x5b0e48:0x5b0cf0;
        start(pc);
        m.lo[2]=object;
        m.store(sp+24,8,done);
        until(done,done);
        require(m.lo[2]==object && rd(object+0x4c)==table && !rd(object+0x48));
        if(pc<0x1969c8){
            const bool ghost=pc==0x196968;
            start(0x19c5b8);
            m.lo[17]=object;
            until(ghost?0x19dbe0:0x19db58,0x19c5d0);
            require(m.lo[4]==object);
            until(0x2cfe38,0x19c5e0);
            require(m.lo[4]==rd(ghost?0x57fd38:0x57fd18));
            until(0x19c5e0,0x19c5e0);
            require(m.lo[2]==(ghost?0x6290f8:0x6290f0));
        }
        m.store(object+0x48,2,4);
        start(0x1987b8,object);
        until(pc<0x1969c8?0x19c1e0:0x19dca8,0x1987fc);
        require(m.lo[4]==object);
    }
    std::cerr<<"PAL serialization registry OK\n";
    // Both indexed accessors enumerate the same embedded receivers.
    constexpr unsigned root=0x8f3530,buf=arena+0x8000;
    constexpr unsigned offsets[]={0,112,272,432,192,352,512,592,672,752,
                                  864,1024,944,1104,1184,1264,1344,1424,1504,1584};
    unsigned size=0;
    start(0x31d2f0,root);
    for(unsigned off:offsets){
        const auto table=rd(root+off+32);
        require(table==0x5c3708 || table==0x5c3758);
        until(table==0x5c3708?0x311570:0x311150,0x31d33c);
        require(m.lo[4]==root+off);
        until(0x31d33c,0x31d33c);
        require(m.lo[2]==(table==0x5c3708?64u:40u));
        size+=unsigned(m.lo[2]);
    }
    until(done,done);
    require(size==848 && m.lo[2]==size);
    m.store(buf-4,4,0xabcd);
    m.store(buf+size,4,0xdcba);
    start(0x31d368,root);
    m.lo[5]=buf;
    until(done,done);
    require(m.lo[2]==buf+size && rd(buf-4)==0xabcd && rd(buf+size)==0xdcba);
    start(0x31d3e0,root);
    m.lo[5]=buf;
    unsigned cursor=buf;
    for(unsigned off:offsets){
        const bool wide=rd(root+off+32)==0x5c3708;
        until(wide?0x3115f8:0x3111e0,0x31d430);
        require(m.lo[4]==root+off && m.lo[5]==cursor);
        cursor+=wide?64:40;
        until(0x31d430,0x31d430);
        require(m.lo[2]==cursor);
    }
    until(done,done);
    require(m.lo[2]==cursor && cursor==buf+size && rd(buf-4)==0xabcd && rd(buf+size)==0xdcba);
    constexpr unsigned copy=buf+0x1000;
    for(unsigned i=0;i<size;i+=4)m.store(copy+i,4,~rd(buf+i));
    start(0x31d368,root);
    m.lo[5]=copy;
    until(done,done);
    require(m.lo[2]==copy+size);
    for(unsigned i=0;i<size;i+=4)require(rd(buf+i)==rd(copy+i));
    std::cerr<<"PAL embedded stream OK\n";
    // Both setup paths in 3126b8 derive the same four subobjects from s7.
    // Supply scalar inputs independently of the preceding FP calculations.
    start(0x3132c0);
    m.lo[21]=root+0x590;
    m.store(sp+0x1d4,4,root+0x5e0);
    m.store(sp+0x1e0,4,root+0x400);
    m.store(sp+0x1e4,4,root+0x450);
    for(unsigned off:{0x590u,0x5e0u,0x400u,0x450u}){
        until(0x310e30,0x310f58);
        require(m.lo[5]==root+off && m.lo[4]==sp-0x40);
        until(0x310f58,0x310f58);
    }
    until(0x313324,0x313324);
    require(m.lo[29]==sp);
    // Detach and reattach the actual listener. Test both null branches
    // and replacement with itself on the disposable RAM copy.
    const unsigned host=rd(rd(0x57fd34)+0x84),slot=host+0xe4c4,listener=rd(slot);
    require(rd(listener+8)==0x5bd908);
    for(unsigned next:{0u,listener,listener}){
        const auto old=rd(slot);
        start(0x25d0e8,host);
        m.lo[5]=next;
        if(old){
            until(0x276b58,0x25d12c);
            require(m.lo[4]==old && rd(slot)==old);
        }
        if(next){
            until(0x276c00,0x25d158);
            require(m.lo[4]==next && rd(slot)==next);
        }
        until(done,done);
        require(rd(slot)==next && m.lo[29]==sp);
    }
    std::cerr<<"PAL listener and vectors OK\n";
    // 251680 selects index seven. An isolated unit vector exercises the
    // non-degenerate branch with the captured zero position.
    start(0x31c118,root);
    m.lo[5]=7;
    m.lo[31]=0x2516bc;
    for(unsigned i=0;i<16;i+=4)m.store(sp+0x60+i,4,i?0:0x3f800000);
    until(0x2516bc,0x2516bc);
    require(m.lo[2]==root+592 && !rd(root+592) && !rd(root+596) && !rd(root+600));
    until(0x310e30,0x24f18c);
    require(m.lo[5]==root+592 && m.lo[4]==sp-0xb0);
    until(0x24f18c,0x24f18c);
    require(m.lo[29]==sp-0xd0);
    std::cerr<<"PAL indexed vector OK\n";
    // Load the actual global from RAM. The two startup paths use different
    // registers for the same high half of the address.
    const unsigned global=rd(0x5818d4);
    require(rd(global)==0x5c2b98 && rd(global+0x2b80)==0x5c2e28);
    for(unsigned site:{0x10e0e8u,0x10e248u,0x111634u,0x108954u}){
        start(site-20);
        m.lo[site==0x108954?19:site==0x111634?20:30]=site==0x108954?0x5818d4:0x580000;
        until(0x303690,site+8);
        require(m.lo[4]==global);
        until(site+8,site+8);
        require(m.lo[2]==global+0x2b80);
        if(site==0x108954){
            until(0x3042a0,0x108978);
            require(m.lo[4]==global+0x2b80);
            until(0x108978,0x108978);
            require(m.lo[2]==global+0x2b80+0x1dd40);
        }
    }
    std::cerr<<"PAL global accessors OK\n";
    // Both direct callers supply fixed global receivers. Stop before
    // reinitializing the underlying storage, then restore the list head.
    for(unsigned pool:{0x57f7a8u,0x57fdd8u}){
        const unsigned base=rd(pool),data=rd(pool+4),length=rd(pool+8),head=rd(pool+12);
        require(rd(pool+24)==0x5bb210);
        if(pool==0x57fdd8)require(length==0x96000 && data==0x384100);
        else require(data==length+256);
        start(0x2cb650,pool);
        m.lo[5]=base;
        m.lo[6]=data;
        m.lo[7]=length;
        until(0x530c28,0x2cb6ac);
        require(m.lo[4]==pool && m.lo[20]==base && rd(pool)==base &&
                rd(pool+4)==data && rd(pool+8)==length && !rd(pool+12));
        m.store(pool+12,4,head);
    }
    std::cerr<<"PAL storage receivers OK\n";
    const unsigned owner35=rd(0x57fd34),list35=rd(owner35+0x60);
    require(rd(list35)>0);
    const unsigned record=rd(rd(rd(list35+8))+24),receiver35=rd(record+4);
    const unsigned tab35=rd(receiver35+0x241cc);
    require(tab35==0x5b61a0 || tab35==0x5bfd80);
    const bool alternate=tab35==0x5bfd80;
    start(0x10f96c);
    m.lo[19]=owner35;
    until(0x2c7900,0x10f988);
    require(m.lo[4]==record);
    until(alternate?0x2a10e0:0x205770,0x2c78a8);
    require(m.lo[4]==receiver35);
    until(0x2c78a8,0x2c78a8);
    require(m.lo[2]==unsigned(alternate));
    until(0x2c7934,0x2c7934);
    require(m.lo[2]<=1 && m.lo[16]==record);
    std::cerr<<"PAL record access OK\n";
    // Release sites are observed at entry only. Test the second branch
    // independently to avoid freeing objects owned by the snapshot.
    for(unsigned i:{0u,1u}){
        const unsigned ptr=rd(0x5814a8+4*i);
        require(ptr && rd(ptr+104)==0x5c24b8);
        start(0x2f3bf0,i);
        until(0x2f5100,0x2f3c40);
        require(m.lo[4]==ptr && m.lo[5]==3);
        if(!i){
            const auto other=rd(0x5814c0);
            require(other && rd(other+8)==0x5c24d0);
            m.pc=0x2f3c44;
            until(0x2f5a40,0x2f3c68);
            require(m.lo[4]==other && m.lo[5]==3);
        }
    }
    // 2bb1a4 constructs the receiver on the stack before 2bfbd0.
    constexpr unsigned tmp=arena+0xa000;
    start(0x2be518,tmp);
    until(done,done);
    require(rd(tmp+4)==0x5c1130);
    start(0x2bfb44);
    m.lo[18]=tmp;
    m.lo[20]=sp+0x300;
    until(0x2c1118,0x2bfb6c);
    require(m.lo[4]==tmp);
    until(0x2bfb6c,0x2bfb6c);
    // Two output modes of 480920. Stop before any host write.
    for(unsigned newline:{0u,1u}){
        start(0x48eb78,tmp);
        m.lo[5]=1;
        m.lo[6]=newline;
        until(done,done);
        require(rd(tmp+28)==0x5dee28 && !rd(tmp+0xac));
        start(0x48ecf0,tmp);
        if(newline){
            until(0x48ec38,0x48ed3c);
            require(m.lo[4]==tmp && m.lo[5]==0x60e280 && m.lo[6]==1);
            until(0x4fe528,0x48ed54);
            require(m.lo[4]==1 && m.lo[5]==tmp+32 && m.lo[6]==1 && m.read(tmp+32,1)==10);
        }else until(done,done);
    }
    std::cerr<<"PAL output and release OK\n";
    // The original wrapper builds its callback pair on the stack. Supply
    // one unprocessed record with a terminated name in private RAM.
    constexpr unsigned records=tmp+0x200,rec=tmp+0x300,name=tmp+0x400;
    m.store(records+0x60,4,rec);
    m.store(records+0x64,4,1);
    m.store(rec+0x1a,1,0);
    m.store(rec+0x2c,4,name);
    m.store(rec+0x30,4,2);
    m.store(name,4,65);
    start(0x1ec0c0,records);
    until(0x1ec068,0x33892c);
    require(!m.lo[4] && m.lo[5]==name);
    until(0x33892c,0x33892c);
    require(m.lo[2]!=0);
    until(done,done);
    require(m.lo[29]==sp && m.read(rec+0x1a,1)==128 && rd(rec+0x30)==2);
    // Register the original handlers and let the game recover the pair
    // via 32d430. Stop at handler entry, before any resource lookup.
    for(unsigned site:{0x1ceafcu,0x276194u,0x277fbcu}){
        const unsigned cb=site==0x1ceafc?0x1ce390:site==0x276194?0x276118:0x277e90;
        start(site-4);
        m.lo[16]=records;
        m.lo[17]=rec;
        until(site+20,site+20);
        require(rd(records+48)==cb && rd(records+52)==rec);
        start(0x339ca8);
        m.store(sp+0x154,4,records);
        m.lo[21]=name;
        until(cb,0x338964);
        require(m.lo[4]==sp+0xc0 && m.lo[5]==rec);
    }
    // One nonempty record followed by a zero terminator, offsets relative
    // to the beginning of each section as consumed by 47e0e8.
    start(0x47dfa8,tmp);
    until(done,done);
    require(rd(tmp+16)==0x5dec00);
    for(unsigned k=0;k<64;k+=4)m.store(records+k,4,0);
    m.store(records+4,4,8);
    m.store(records+8,4,8);
    m.store(records+16,4,8);
    m.store(records+20,4,1);
    m.store(records+24,4,8);
    m.store(records+28,4,1);
    start(0x47e0e8,tmp);
    m.lo[5]=records;
    m.lo[6]=64;
    until(0x47e0e0,0x47e188);
    require(m.lo[4]==tmp && m.lo[5]==records+24 && m.lo[6]==8 && m.lo[7]==1);
    until(done,done);
    require(rd(tmp+8)==records+8 && rd(tmp+12)==records+16 && m.lo[29]==sp);
    std::cerr<<"PAL callback pairs OK\n";
    // Negative witnesses only. None of these checks resolves a JALR.
    for(bool second:{false,true}){
        start(second?0x2cc67c:0x2cb868);
        m.lo[5]=~0ull;
        m.store(sp+(second?0x110:0x80),4,records);
        until(0x2cbef8,second?0x2cc69c:0x2cb880);
        require(m.lo[4]==records && !m.lo[5]);
        m.store(records+8,4,records);
        m.store(records+12,4,1);
        m.store(records+20,4,0);
        m.store(records+24,4,0);
        until(0x2cbf54,0x2cbf54);
        require(!m.lo[18]);
        until(second?0x2cc69c:0x2cb880,second?0x2cc69c:0x2cb880);
        require(m.lo[29]==sp);
    }
    constexpr unsigned manager=0x59b150;
    for(unsigned i=0;i<7;++i)require(!rd(manager+84+i*12));
    start(0x48911c);
    m.lo[16]=manager;
    until(0x4769b8,0x489154);
    require(m.lo[16]==manager+168 && m.lo[17]==manager+168);
    // 337a88 is the allocation delay slot. A valid node links the
    // temporary head to the new node before the comparison at 337aec.
    start(0x337a8c);
    m.lo[2]=rec;
    m.lo[16]=sp+0x60;
    m.lo[21]=tmp;
    m.lo[23]=tmp+16;
    m.store(sp+0x10,4,records);
    m.store(records+4,4,records);
    m.store(sp+0x64,4,sp+0x60);
    m.store(sp+0x68,4,sp+0x60);
    until(0x337b20,done);
    require(rd(sp+0x64)==sp+0x60 && rd(sp+0x68)==rec+8);
    std::cerr<<"PAL pending guards OK\n";
    // A one-record program with both original VM opcodes. Only the
    // bytecode and record index are provided by this test.
    constexpr unsigned header=0x9ec300,program=arena+0xc000,code=program+0x100;
    const unsigned env=rd(header+124),receiver=rd(env+20);
    require(rd(env)==header && rd(receiver)==0x5bb1d8);
    for(unsigned k=0;k<128;k+=4)m.store(program+k,4,rd(header+k));
    m.store(program+22,2,1);
    m.store(program+56,4,program+0x200);
    m.store(program+0x21c,4,0);
    m.store(program+92,4,code);
    m.store(code,1,0xc0);
    m.store(code+1,1,0);
    m.store(code+2,2,0);
    m.store(code+4,1,0);
    m.store(code+5,1,0xc1);
    m.store(code+6,2,3);
    m.store(code+8,2,0);
    start(0x2e5060,program);
    m.lo[6]=env;
    until(0x266120,0x2e4f0c);
    require(m.lo[4]==receiver && !m.lo[5] && m.lo[6]==rd(env+4));
    const unsigned offset=rd(m.lo[6]);
    const auto expected=int8_t(m.read(rd(receiver+4)+offset+0xc0,1));
    const auto stack=m.lo[18];
    until(0x266090,0x2e4f94);
    require(m.lo[4]==receiver && m.lo[5]==3 && m.lo[6]==rd(env+4));
    require(rd(stack)==unsigned(expected) && m.lo[18]==stack+4);
    until(0x2e47a0,0x2e4f94);
    require(!rd(stack+4));
    std::cerr<<"PAL expression dispatch OK\n";
}
