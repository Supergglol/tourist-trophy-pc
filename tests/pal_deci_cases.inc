        case 0x4fe394: {
            // 80000288 handles 124 BEFORE looking up the ordinary syscall
            // table. 800147f4 negates negative interrupt-mode commands.
            require(r[3]==124);
            unsigned op=uint32_t(r[4]);
            if(op>>31)op=0u-op;
            auto arg=[&](unsigned i){return uint32_t(s.read(uint32_t(r[5])+4*i,4));};
            auto active=[&](unsigned id){return id && id<17 && deci[id].protocol;};
            auto result=[&](int value){r[2]=sx(uint32_t(value));};
            switch(op){
            case 1: { // 8000f0f0. Duplicate check precedes allocation.
                deciMailbox=arg(3);
                const auto protocol=uint16_t(arg(0));
                unsigned slot=0;
                bool duplicate=false;
                for(unsigned i=1;i<17;++i){
                    if(active(i) && deci[i].protocol==protocol)duplicate=true;
                    if(i>=2 && !active(i) && !slot)slot=i;
                }
                if(duplicate)result(-3);
                else if(!slot)result(-4);
                else {
                    deci[slot]={protocol,arg(1),arg(2)};
                    // 8000f760 sends announcements only to connected peers.
                    result(slot);
                }
                break;
            }
            case 2: {
                const auto id=arg(0);
                if(!active(id))result(-2);
                else {deci[id].protocol=0;result(1);}
                break;
            }
            case 3: case 7: { // 80013fb8, no host/IOP debugger attached.
                const auto id=arg(0),peer=arg(1)&255;
                if(!active(id))result(-2);
                else if(peer==0x48 || peer==0x49)result(-10);
                else throw std::runtime_error("DECI2 peer queue unsupported");
                break;
            }
            case 4:
                // Poll with no incoming DECI2 packets. 8000f358 loads the
                // saved v0 without overwriting its slot on this path.
                break;
            case 5: // 8000ff08, receive outside a packet callback.
                if(arg(1)&15)result(-5);
                else result(active(arg(0))?-7:-2);
                break;
            case 6: // 800142b8, preserve the driver's last error.
                if(!active(arg(0)))deciLastError=-2;
                else if(arg(1)&15)deciLastError=-5;
                else throw std::runtime_error("DECI2 packet send unsupported");
                result(deciLastError);
                break;
            case 8: {
                const auto id=arg(0);
                if(!active(id))result(-2);
                else if(deci[0].protocol)result(-8);
                else {deci[0]=deci[id];result(1);}
                break;
            }
            case 9: {
                const auto id=arg(0);
                require(id<17);
                if(deci[0].protocol!=deci[id].protocol)result(-9);
                else {deci[0].protocol=0;result(1);}
                break;
            }
            case 16:
                // 80010800 returns immediately without H. After the poll,
                // 8000f3dc stores -1 into the saved result.
                (void)arg(0);
                result(-1);
                break;
            default: // Includes SDK extensions 32/33 absent on EUR 2.20.
                result(-1);
                break;
            }
            break;
        }
