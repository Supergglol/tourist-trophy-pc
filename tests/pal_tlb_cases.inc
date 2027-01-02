        // SCES SDK range check. The CORE copy at 509ce0 differs only in
        // the relocated JAL. Preserve SD ra even on the rejected branch.
        case 0x102c508:
            r[29]=sx(uint32_t(r[29])-16u);
            r[2]=sx(uint32_t(r[4])-13u)<35u;
            s.store(uint32_t(r[29]),8,r[31]);
            s.pc=r[2]?0x102c524:0x102c51c;
            return true;
        case 0x102c51c:
            r[2]=UINT64_MAX; // BEQ zero,zero with ADDIU v0,zero,-1
            s.pc=0x102c52c;
            return true;
        case 0x102c524:
            r[31]=0x102c52c;
            s.pc=0x102c4f8;
            return true;
        case 0x102c52c:
            r[31]=s.read(uint32_t(r[29]),8);
            s.pc=uint32_t(r[31]);
            r[29]=sx(uint32_t(r[29])+16u);
            return true;
        // SCES and CORE have byte-identical 16-byte TLB syscall wrappers.
        // Preserve the actual SCES PC for EPC and stack writes.
        case 0x102c4d8: case 0x102c4e8:
        case 0x102c538: case 0x102c548: case 0x102c558:
        case 0x102c568: case 0x102c578: case 0x102c588: {
            const unsigned id=s.pc<0x102c538?85u:86u+(s.pc-0x102c528)/32;
            const bool negative=s.pc==0x102c4e8 || s.pc==0x102c538 ||
                                s.pc==0x102c558 || s.pc==0x102c578;
            r[3]=negative?sx(0u-id):id;
            s.pc+=4;
            return true;
        }
        case 0x102c4e0: case 0x102c4f0:
        case 0x102c540: case 0x102c550: case 0x102c560:
        case 0x102c570: case 0x102c580: case 0x102c590:
            s.pc=uint32_t(r[31]);return true; // JR ra, NOP
        case 0x102c4ec: case 0x102c53c: case 0x102c55c: case 0x102c57c:
        case 0x509cc4: case 0x509d14: case 0x509d34: case 0x509d54:
        case 0x50a0d8: { // -84, callback return from the TLB refill vector.
            // PAL install pair at 5a7e40. The translated target reloads the
            // saved frame and EPC and finishes with ERET at 50a1f0.
            const auto pc=s.pc>=0x102c4dc?s.pc-(0x102c4d8u-0x509cb0u):s.pc;
            const unsigned id=pc==0x50a0d8?84u:pc==0x509cc4?85u:86u+(pc-0x509d14)/0x20;
            constexpr unsigned expected[]={0x50a100,0x80075038,0x800750c8,0x80075108,0x80075158};
            require(r[3]==sx(0u-id));
            const auto target=s.read((table&0x1fffffffu)+4*id,4);
            require(target==expected[id-84]);
            // Negative syscall veneer 8000032c..8000035c uses the caller's
            // stack. The installed ERET bypasses its normal epilogue.
            require(!(s.status&0x400006u));
            s.status|=2;
            s.cause=(s.cause&~0x8000007cu)|(8u<<2);
            s.epc=s.pc+4;
            const auto sp=uint32_t(r[29])-16u;
            r[29]=sx(sp);
            s.store(sp,4,r[31]);
            s.store(sp+4,4,s.epc);
            r[3]=id*4;
            r[26]=sx(uint32_t(target));
            r[31]=sx(0x80000360);
            s.pc=uint32_t(target);
            return true;
        }
        case 0x80000360: { // EUR 2.20 negative syscall epilogue through ERET.
            require((s.status&6)==2);
            const auto sp=uint32_t(r[29]);
            s.epc=uint32_t(s.read(sp+4,4));
            r[26]=sx(s.epc);
            r[31]=sx(uint32_t(s.read(sp,4)));
            r[29]=sx(sp+16);
            s.status&=~2u;
            s.pc=s.epc;
            return true;
        }
        case 0x800009c0: // SetVTLBRefillHandler
        case 0x80000a00: { // SetVCommonHandler
            const bool refill=s.pc==0x800009c0;
            // EUR 800009c0 / 80000a00: ADDIU then SLTIU on the code.
            // The wrappers return the new pointer. Only the SDK caller
            // above them returns the previous user callback.
            const auto code=uint32_t(r[4]);
            r[8]=(code-(refill?1u:4u))<(refill?3u:10u);
            r[2]=r[8]?r[5]:0;
            if(r[8]){
                r[4]=code*4;
                r[1]=sx(0x80010000u+code*4);
                // JR ra delay slot stores through the KSEG0 alias.
                s.store(0x15900u+code*4,4,r[5]);
                if(refill)palRefillVector[code]=uint32_t(r[5]);
                else palCommonVector[code]=uint32_t(r[5]);
            }
            s.pc=uint32_t(r[31]);
            return true;
        }
        // SCES copies of the direct SetVTLBRefillHandler and
        // SetVCommonHandler wrappers. Keep SCES EPC through ERET.
        case 0x1020a50: case 0x1020a60:
            r[3]=s.pc==0x1020a50?13u:14u;
            s.pc+=4;
            return true;
        case 0x1020a58: case 0x1020a68:
            s.pc=uint32_t(r[31]);return true; // JR ra, NOP
        case 0x1020a54: case 0x1020a64:
        case 0x4fdc14: case 0x4fdc24:
        case 0x102c4dc: case 0x102c54c: case 0x102c56c: case 0x102c58c:
        case 0x509cb4: case 0x509cd4: case 0x102c4fc: case 0x509d24:
        case 0x509d44: case 0x509d64: {
            // PAL SDK table at 80075300. Use the actual installed routine.
            // TLBWI, TLBR and TLBP also leave observable CP0 state.
            constexpr unsigned entries[]={0x80075038,0x800750c8,0x80075108,
                                          0x80075158,0x800751a8};
            const auto pc=s.pc>=0x102c4dc?s.pc-(0x102c4d8u-0x509cb0u):s.pc;
            const auto id=(pc==0x4fdc14 || pc==0x1020a54)?13u:
                          (pc==0x4fdc24 || pc==0x1020a64)?14u:
                          pc==0x509cb4?85u:pc==0x509cd4?86u:87u+(pc-0x509d24)/0x20;
            require(r[3]==id);
            // EUR 80015500 entries 13/14 are resident BIOS routines.
            const auto target=id==13?0x800009c0u:id==14?0x80000a00u:
                              uint32_t(s.read((table&0x1fffffffu)+4*id,4));
            if(id>=85)require(target==entries[id-85]);
            // EUR 8000029c..80000300. Positive calls switch to the kernel
            // stack and save the complete SP, RA and AT before masking Status.
            if(s.status&0x400006u)
                fprintf(stderr,"PAL syscall %u status %08x pc %08x ra %08x epc %08x\n",id,s.status,s.pc,uint32_t(r[31]),s.epc);
            require(!(s.status&0x400006u));
            s.status|=2;
            s.cause=(s.cause&~0x8000007cu)|(8u<<2);
            s.epc=s.pc+4;
            for(unsigned i:{29u,31u,1u}){
                const unsigned addr=i==29?0x10c0:i==31?0x10d0:0x10e0;
                s.store(addr,8,r[i]);
                s.store(addr+8,8,s.hi[i]);
            }
            s.status&=~0x1bu;
            r[1]=sx(s.status);
            s.store(0x19430,4,r[31]);
            s.store(0x19434,4,r[29]);
            s.store(0x19438,4,s.epc);
            r[29]=sx(0x80019430u);
            r[3]=id*4;
            r[26]=sx(uint32_t(target));
            r[31]=sx(0x80000304u);
            s.pc=uint32_t(target);
            return true;
        }
        case 0x80000304: { // EUR 80000304..80000328 through ERET.
            require(uint32_t(r[29])==0x80019430u);
            s.epc=uint32_t(s.read(0x19438,4));
            r[31]=sx(uint32_t(s.read(0x19430,4)));
            r[29]=sx(uint32_t(s.read(0x19434,4)));
            s.status|=0x13u;
            r[26]=sx(s.status);
            s.status&=~2u;
            s.pc=s.epc;
            return true;
        }
