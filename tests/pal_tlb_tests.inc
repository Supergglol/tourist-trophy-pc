    {
        // Run the translated PAL call sites, including argument checks,
        // delay slots, syscall wrappers and return instructions.
        const State saved=m;
        // CP0 belongs to Machine, outside State. The preceding BREAK
        // test intentionally leaves EXL set and must not enter this suite.
        const auto outerStatus=m.status,outerCause=m.cause,outerEpc=m.epc,outerBad=m.badVAddr;
        m.status=0x10001;m.cause=0;m.epc=0;m.badVAddr=0;
        static_cast<State&>(m)=State{};
        Session tlbSession;
        tlbSession.argv=1;
        constexpr unsigned done=0x100008;
        auto runTo=[&](unsigned entry,unsigned end){
            m.pc=entry;m.lo[31]=done;m.lo[29]=0x100000;
            for(unsigned i=0;i<96 && m.pc!=end;++i)
                require(tlbSession.advance(m));
            require(m.pc==end);
        };
        // Check the direct kernel wrappers independently from the SDK.
        for(unsigned entry:{0x4fdc10u,0x4fdc20u,0x1020a50u,0x1020a60u}){
            const bool refill=entry==0x4fdc10 || entry==0x1020a50;
            const unsigned first=refill?1:4,last=refill?3:13;
            auto* vectors=refill?tlbSession.palRefillVector:tlbSession.palCommonVector;
            for(unsigned code:{first,last}){
                m.lo[4]=code;m.lo[5]=0x4fe398;m.lo[2]=0xdead;
                runTo(entry,done);
                require(m.lo[2]==0x4fe398 && vectors[code]==m.lo[2] &&
                        m.lo[4]==4*code && m.lo[8]==1);
                require(m.read(0x15900+4*code,4)==0x4fe398 &&
                        m.lo[1]==sx(0x80010000u+4*code) && m.epc==entry+8 &&
                        m.read(0x19438,4)==entry+8 && m.lo[31]==done);
            }
            for(unsigned code:{first-1,last+1,0xffffffffu}){
                m.lo[4]=code;m.lo[5]=0x509fc0;m.lo[2]=0xdead;
                runTo(entry,done);
                require(!m.lo[2] && !m.lo[8] && m.lo[4]==code &&
                        vectors[first]==0x4fe398 && vectors[last]==0x4fe398);
                require(m.read(0x15900+4*first,4)==0x4fe398 &&
                        m.read(0x15900+4*last,4)==0x4fe398 && m.epc==entry+8);
            }
            for(unsigned code:{first,last}){
                m.lo[4]=code;m.lo[5]=0;
                runTo(entry,done);
                require(!m.lo[2] && !vectors[code] && !m.read(0x15900+4*code,4));
            }
        }
        // PAL has 32 MiB. The branch at 0x509d84 must select the EE
        // table builder, not the alternate non-32-MiB syscall 130.
        runTo(0x509d70,0x509db0);
        require(m.lo[2]==0x2000000);
        constexpr unsigned sdkTlb[]={0x80075038,0x800750c8,0x80075108,
                                     0x80075158,0x800751a8};
        for(unsigned i=0;i<5;++i){
            m.lo[4]=85+i;m.lo[5]=sx(sdkTlb[i]);
            runTo(0x4fe2e0,done);
        }
        m.status=0x10011;m.cause=0x80000400;
        m.lo[1]=0x1234;m.hi[1]=0x5678;m.hi[29]=0x9abc;m.hi[31]=0xdef0;
        m.lo[4]=1;
        runTo(0x509d60,done);
        require(m.lo[2]==UINT64_MAX && m.status==0x10011 && m.epc==0x509d68 &&
                m.cause==0x420 && m.lo[26]==0x10013 && m.lo[29]==0x100000 &&
                m.lo[31]==done && m.read(0x19430,4)==done &&
                m.read(0x19434,4)==0x100000 && m.read(0x19438,4)==m.epc);
        require(m.read(0x10c0,8)==0x100000 && m.read(0x10c8,8)==0x9abc &&
                m.read(0x10d0,8)==done && m.read(0x10d8,8)==0xdef0 &&
                m.read(0x10e0,8)==0x1234 && m.read(0x10e8,8)==0x5678);
        for(unsigned slot=0;slot<48;++slot){
            m.lo[4]=slot;
            for(unsigned i=0;i<4;++i)m.lo[5+i]=(slot<<12)+i+1;
            runTo(slot<13?0x509cd0:0x509ce0,done);
            require(m.lo[2]==slot);
            constexpr unsigned cp[]={5,10,2,3};
            require(m.palCp0[0]==slot);
            for(unsigned i=0;i<4;++i)
                require(m.tlb[slot][i]==(slot<<12)+i+1 && m.palCp0[cp[i]]==m.tlb[slot][i]);
        }
        for(unsigned entry:{0x509cd0u,0x102c4f8u}){
            m.lo[3]=0xdead;m.lo[4]=48;
            runTo(entry,done);
            require(m.lo[2]==UINT64_MAX && m.palCp0[0]==47);
            require(m.epc==entry+8 && m.read(0x19438,4)==entry+8 &&
                    m.lo[29]==0x100000 && m.lo[31]==done);
        }
        m.lo[3]=0xdead;m.lo[4]=47;m.lo[5]=0;m.lo[6]=0x50000007;m.lo[7]=0x81;m.lo[8]=0xc1;
        runTo(0x102c4f8,done);
        require(m.lo[2]==47 && m.epc==0x102c500 && m.palCp0[0]==47 &&
                m.tlb[47][1]==0x50000007 && m.tlb[47][2]==0x81 && m.tlb[47][3]==0xc1);
        // Use the original write, probe and read wrappers in succession.
        m.lo[4]=17;m.lo[5]=0;m.lo[6]=0x13200007;m.lo[7]=0x81;m.lo[8]=0xc1;
        runTo(0x509cd0,done);
        m.lo[4]=0x13200009;m.lo[5]=0x2700;m.lo[6]=0x2704;m.lo[7]=0x2708;
        runTo(0x509d40,done);
        require(m.lo[2]==17 && m.read(0x2704,4)==0x81);
        m.lo[4]=17;
        for(unsigned j=0;j<4;++j)m.lo[5+j]=0x2600+4*j;
        runTo(0x509d20,done);
        for(unsigned j=0;j<4;++j)require(m.read(0x2600+4*j,4)==m.tlb[17][j]);
        m.lo[4]=1;
        runTo(0x509d60,done);
        require(m.lo[2]==UINT64_MAX);
        m.lo[4]=0;m.lo[5]=0x31234007;m.lo[6]=0x81;m.lo[7]=0xc1;
        m.palTlbRandomSample=31;
        runTo(0x509cb0,done);
        require(m.lo[2]==31 && !m.palTlbRandomSample && m.tlb[31][1]==0x31234007);
        {
            const auto status=m.status,cause=m.cause,epc=m.epc;
            auto interruptCall=[&](unsigned entry){
                m.status=0x10001;m.cause=0x80000400;
                runTo(entry,done);
                require(m.status==0x10001 && m.cause==0x420 && m.epc==entry+8 &&
                        m.lo[26]==entry+8 && m.lo[29]==0x100000 && m.lo[31]==done &&
                        m.read(0xffff0,4)==done && m.read(0xffff4,4)==entry+8);
            };
            for(unsigned entry:{0x102c4d8u,0x102c4e8u}){
                const unsigned slot=entry==0x102c4d8?33:34;
                m.lo[4]=0;m.lo[5]=0x61234007+(slot<<16);m.lo[6]=0x81;m.lo[7]=0xc1;
                m.palTlbRandomSample=slot;
                if(slot==33)runTo(entry,done);else interruptCall(entry);
                // 80075038 checks the top nibble before issuing TLBWR.
                // Segment 6 is rejected without consuming Random.
                require(m.lo[2]==UINT64_MAX && m.palTlbRandomSample==slot && m.epc==entry+8);
                m.lo[5]=0x31234007+(slot<<16);
                if(slot==33)runTo(entry,done);else interruptCall(entry);
                require(m.lo[2]==slot && !m.palTlbRandomSample && m.epc==entry+8 &&
                        m.tlb[slot][1]==0x31234007+(slot<<16));
            }
            m.lo[4]=20;m.lo[5]=0;m.lo[6]=0x71234007;m.lo[7]=0x81;m.lo[8]=0xc1;
            interruptCall(0x102c538);
            require(m.lo[2]==20 && m.tlb[20][1]==0x71234007);
            for(unsigned entry:{0x102c548u,0x102c558u,0x102c568u,0x102c578u}){
                const bool probe=entry>=0x102c568;
                m.lo[4]=probe?0x71234009:20;
                for(unsigned j=0;j<4;++j){
                    m.lo[5+j]=0x2940+4*j;
                    m.store(0x2940+4*j,4,0xfeedface);
                }
                if(entry&0x10)interruptCall(entry);else runTo(entry,done);
                require(m.epc==entry+8);
                if(probe)require(m.lo[2]==20 && m.read(0x2940,4)==0 &&
                                 m.read(0x2944,4)==0x81 && m.read(0x2948,4)==0xc1 &&
                                 m.read(0x294c,4)==0xfeedface);
                else for(unsigned j=0;j<4;++j)require(m.read(0x2940+4*j,4)==m.tlb[20][j]);
            }
            m.lo[4]=1;
            runTo(0x102c588,done);
            require(m.lo[2]==UINT64_MAX && m.epc==0x102c590);
            {
                auto savedWired=m.wired;
                uint32_t cp0[11];
                memcpy(cp0,m.palCp0,sizeof cp0);
                unsigned saved[48][4];
                memcpy(saved,m.tlb,sizeof saved);
                memset(m.tlb,0,sizeof saved);
                m.wired=31;
                for(unsigned base:{0x100000u,0x200000u,0u,0u}){
                    m.lo[4]=base;
                    runTo(0x102c588,done);
                    require(m.epc==0x102c590 && m.lo[2]==(base?31u:0u));
                    require(m.wired==(base?32u:31u) && !m.tlb[31][0]);
                    // CORE 5a7cd8: LUI e001 + ((index - 1) << 13).
                    require(m.tlb[31][1]==(base?0x70004000u:0xe0010000u+(30u<<13)));
                    require(m.tlb[31][2]==(base?(base>>6)|31u:0u));
                    require(m.tlb[31][3]==(base?(base>>6)|95u:0u));
                }
                memcpy(m.tlb,saved,sizeof saved);
                memcpy(m.palCp0,cp0,sizeof cp0);
                m.wired=savedWired;
            }
            m.lo[4]=0;m.lo[5]=0x41234007;m.lo[6]=0x81;m.lo[7]=0xc1;
            m.palTlbRandomSample=32;
            interruptCall(0x509cc0);
            require(m.lo[2]==32 && !m.palTlbRandomSample && m.tlb[32][1]==0x41234007);
            m.lo[4]=18;m.lo[5]=0;m.lo[6]=0x21234007;m.lo[7]=0x81;m.lo[8]=0xc1;
            interruptCall(0x509d10);
            require(m.lo[2]==18 && m.tlb[18][1]==0x21234007);
            m.lo[4]=18;
            for(unsigned j=0;j<4;++j)m.lo[5+j]=0x2800+4*j;
            interruptCall(0x509d30);
            for(unsigned j=0;j<4;++j)require(m.read(0x2800+4*j,4)==m.tlb[18][j]);
            m.lo[4]=0x21234009;m.lo[5]=0x2900;m.lo[6]=0x2904;m.lo[7]=0x2908;
            interruptCall(0x509d50);
            require(m.lo[2]==18 && m.read(0x2904,4)==0x81);
            // 80075174 returns -1 without TLBR or the three output stores.
            // A 16 KiB page pair covers VPN offsets 0 through 0x7fff.
            for(unsigned global=0;global<4;++global){
                const unsigned even=0x1002u|(global&1),odd=0x1102u|(global>>1);
                m.lo[4]=19;m.lo[5]=0x6000;m.lo[6]=0x61200007;
                m.lo[7]=even;m.lo[8]=odd;
                interruptCall(0x509d10);
                require(m.lo[2]==19);
                for(unsigned entry:{0x509d40u,0x509d50u}){
                    for(unsigned query:{0x61206007u,0x61206009u,0x61208007u}){
                        const bool hit=query==0x61206007u || (query==0x61206009u && global==3);
                        m.lo[4]=query;
                        for(unsigned j=0;j<3;++j){
                            m.lo[5+j]=0x2910+4*j;
                            m.store(0x2910+4*j,4,0xdead0000u+j);
                        }
                        if(entry==0x509d50)interruptCall(entry);
                        else runTo(entry,done);
                        require(m.lo[2]==(hit?19u:UINT64_MAX));
                        require(m.palCp0[10]==(hit?0x61200007u:query));
                        const unsigned out[]={0x6000,even,odd};
                        for(unsigned j=0;j<3;++j)
                            require(m.read(0x2910+4*j,4)==(hit?out[j]:0xdead0000u+j));
                    }
                }
            }
            m.status=status;m.cause=cause;m.epc=epc;
        }
        for(unsigned slot:{12u,48u}){
            m.lo[4]=slot;
            runTo(0x509ce0,done);
            require(uint32_t(m.lo[2])==0xffffffffu);
        }
        for(unsigned slot:{0u,12u,13u,47u,48u,0xffffffffu}){
            const bool valid=slot>=13 && slot<=47;
            m.lo[4]=slot;m.lo[5]=0;m.lo[6]=0x51200007;m.lo[7]=0x81;m.lo[8]=0xc1;
            const auto priorIndex=m.palCp0[0];
            m.epc=0x1234;
            m.store(0xffff0,8,UINT64_MAX);
            runTo(0x102c508,done);
            require(m.lo[29]==0x100000 && m.lo[31]==done && m.read(0xffff0,8)==done);
            if(valid){
                require(m.lo[2]==slot && m.palCp0[0]==slot && m.tlb[slot][1]==0x51200007 &&
                        m.epc==0x102c500 && m.read(0x19430,4)==0x102c52c &&
                        m.read(0x19434,4)==0xffff0);
            }else require(m.lo[2]==UINT64_MAX && m.palCp0[0]==priorIndex && m.epc==0x1234);
        }
        m.lo[4]=0x130000;
        runTo(0x509a98,done);
        require(m.read(0x5a7de0,4)==0x130000 && m.lo[2]==0x130000);
        for(unsigned i=1;i<=3;++i)require(tlbSession.palRefillVector[i]==0x509fc0);
        {
            // Isolated refill entry, not a simulated TLB miss. Register a
            // real JR ra/NOP as a minimal callback and exercise both ERETs.
            const State beforeRefill=m;
            const auto status=m.status,cause=m.cause,epc=m.epc,bad=m.badVAddr;
            m.lo[4]=84;m.lo[5]=0x50a100;
            runTo(0x4fe2e0,done);
            m.lo[4]=0x4fe398;
            runTo(0x509a98,done);
            m.status=0x10013;m.cause=8;m.epc=done;m.badVAddr=0x12345000;
            m.pc=tlbSession.palRefillVector[2];
            for(unsigned i=1;i<32;++i){
                m.lo[i]=0x1122334400000000ull+i;
                m.hi[i]=0xaabbccdd00000000ull+i;
            }
            for(unsigned i=0;i<4;++i)m.special[i]=0xabcdef0000000000ull+i;
            m.sa=13;
            const State before=m;
            require(tlbSession.advance(m) && m.pc==0x50a0c0 && m.status==0x10010);
            require(m.read(0x796fe8,4)==done && m.lo[4]==0x10013 && m.lo[5]==8 &&
                    m.lo[6]==done && m.lo[7]==m.badVAddr && m.lo[8]==0x796dc0);
            require(tlbSession.advance(m) && m.pc==0x4fe398 && m.lo[31]==0x50a0d4);
            require(tlbSession.advance(m) && m.pc==0x50a0d4);
            require(tlbSession.advance(m) && m.pc==0x50a0d8);
            require(tlbSession.advance(m) && m.pc==0x50a100);
            require(m.lo[29]==0x796db0 && m.lo[31]==sx(0x80000360) &&
                    m.status==0x10012 && m.epc==0x50a0dc && m.cause==32 &&
                    m.read(0x796db0,4)==0x50a0d4 && m.read(0x796db4,4)==0x50a0dc);
            m.sa=0;
            for(auto& value:m.special)value=0;
            require(tlbSession.advance(m) && m.pc==done && m.epc==done && m.status==0x10011);
            for(unsigned i=1;i<32;++i)if(i!=26 && i!=27)
                require(m.lo[i]==before.lo[i] && m.hi[i]==before.hi[i]);
            require(m.sa==before.sa && !std::memcmp(m.special,before.special,sizeof m.special));
            static_cast<State&>(m)=beforeRefill;
            m.status=status;m.cause=cause;m.epc=epc;m.badVAddr=bad;
        }
        for(unsigned code=1;code<=13;++code){
            const unsigned slot=0x5a7de8+4*code;
            m.store(slot,4,0x140000);
            m.lo[4]=code;m.lo[5]=0x4fe398;
            runTo(0x509af8,done);
            require(m.lo[2]==0x140000 && m.read(slot,4)==0x4fe398);
            require((code<=3?tlbSession.palRefillVector[code]:
                              tlbSession.palCommonVector[code])==0x50a200);
            require(m.read(0x15900+4*code,4)==0x50a200);
        }
        // The unresolved import actually raises BREAK. Run the guest vector,
        // ERET, JALR and JR ra. The return site is another BREAK, not ERET.
        const auto oldStatus=m.status,oldCause=m.cause,oldEpc=m.epc;
        m.status=0x10001;m.cause=0x400;
        m.pc=0x4de090;
        m.store(m.pc,4,0x4d);
        m.lo[25]=0x12345678;
        require(tlbSession.advance(m) && m.pc==0x50a200 && m.lo[26]==m.pc);
        require(m.status==0x10003 && m.cause==0x424 && m.epc==0x4de090);
        require(tlbSession.advance(m) && m.pc==0x50a2fc && m.status==0x10000);
        require(tlbSession.advance(m) && m.pc==0x4fe398 && m.lo[31]==0x50a318);
        require(m.lo[4]==0x10003 && m.lo[5]==0x424 && m.lo[6]==0x4de090 &&
                m.lo[9]==0x796dc0 && m.lo[29]==0x796dc0 &&
                m.read(0x796dc0+25*16,8)==0x12345678);
        require(tlbSession.advance(m) && m.pc==0x50a318);
        require(tlbSession.advance(m) && m.pc==0x50a200 && m.epc==0x50a318 &&
                m.status==0x10002 && m.cause==0x424);
        m.status=oldStatus;m.cause=oldCause;m.epc=oldEpc;
        m.routeBreak=false;
        static_cast<State&>(m)=saved;
        m.status=outerStatus;m.cause=outerCause;m.epc=outerEpc;m.badVAddr=outerBad;
    }
