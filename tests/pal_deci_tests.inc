    {
        const State saved=m;
        Session debugger;
        debugger.argv=1;
        constexpr unsigned done=0x100008;
        auto deciCall=[&](unsigned pc,unsigned a,unsigned b,unsigned c,int expected){
            m.pc=pc;m.lo[31]=done;m.lo[29]=0x100000;
            m.lo[2]=123;m.lo[4]=a;m.lo[5]=b;m.lo[6]=c;
            for(unsigned i=0;i<32 && m.pc!=done;++i)require(debugger.advance(m));
            require(m.pc==done && m.lo[2]==sx(uint32_t(expected)));
        };
        deciCall(0x509310,0x210,0x78fc50,0x4ff2e8,5);
        require(debugger.deci[5].protocol==0x210 && debugger.deci[5].parameter==0x78fc50 &&
                debugger.deci[5].callback==0x4ff2e8 && debugger.deciMailbox==0x20795bc8);
        deciCall(0x509310,0x210,0,0,-3);
        deciCall(0x509310,0x201,0,0,-3);
        deciCall(0x509380,5,'H',0,-10);
        deciCall(0x509380,17,'H',0,-2);
        deciCall(0x5093b0,5,0,0,123);
        deciCall(0x5093d8,5,0,0,-1);
        deciCall(0x509408,5,0,0,-1);
        deciCall(0x509430,5,0x2001,4,-5);
        deciCall(0x509430,5,0x2000,4,-7);
        deciCall(0x509468,5,0x2001,4,-5);
        require(debugger.deciLastError==-5);
        deciCall(0x5094a0,5,'I',0,-10);
        deciCall(0x5094d0,5,0,0,1);
        deciCall(0x5094d0,5,0,0,-8);
        deciCall(0x5094f8,2,0,0,-9);
        deciCall(0x5094f8,5,0,0,1);
        deciCall(0x509520,5,0,0,-1);
        deciCall(0x509358,5,0,0,1);
        deciCall(0x509358,5,0,0,-2);
        static_cast<State&>(m)=saved;
    }
