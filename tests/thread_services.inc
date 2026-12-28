    // CORE syscall boundaries, with independent EE register contexts.
    {
        Session threads;
        threads.argv=1;
        threads.mainPriority=42;
        threads.workers.resize(2);
        for(auto& w:threads.workers){w.running=true;w.priority=42;}
        threads.context(3).pc=0x100100;
        threads.context(4).pc=0x100200;
        auto invoke=[&](unsigned pc,int number,unsigned argument){
            m.pc=pc;m.lo[3]=sx(number);m.lo[4]=argument;
            require(threads.advance(m));
        };
        invoke(0x4fde14,43,42);
        require(threads.current==3 && m.pc==0x100100 && threads.context(1).pc==0x4fde18);
        invoke(0x4fde14,43,0);
        require(threads.current==4 && m.pc==0x100200);
        invoke(0x4fde14,43,42);
        require(threads.current==1 && m.pc==0x4fde18);
        threads.blocked.wait(3,8);
        invoke(0x4fded4,55,3);
        require(threads.threadSuspended[3] && m.lo[2]==3 && m.pc==0x4fded8);
        require(threads.blocked.grant(8)==3 && !threads.runnable(3));
        invoke(0x4fdef4,57,3);
        require(threads.runnable(3) && m.pc==0x4fdef8 && m.lo[2]==3);
        threads.blocked.sleep(4);
        threads.idleIRQ=true;
        invoke(0x4fdee4,-56,4);
        require(threads.threadSuspended[4] && m.pc==0x4fdee8 && m.lo[2]==4);
        invoke(0x4fdf04,-58,4);
        require(!threads.threadSuspended[4] && !threads.runnable(4) && m.pc==0x4fdf08);
        threads.blocked.wake(4);
        require(threads.runnable(4) && threads.current==1);
        threads.idleIRQ=false;
        invoke(0x4fded4,55,3);
        threads.priority(3)=12;
        invoke(0x4fdef4,57,3);
        require(threads.current==3 && threads.context(1).pc==0x4fdef8);
    }
