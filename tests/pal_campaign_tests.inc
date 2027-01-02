// Offline TTN1 test only. Drive the linked PAL routines on a private copy
// of EE RAM. No player card, writes to the snapshot, debug gate or local stepping.
static int checkPalCampaign(Machine& m,Session& session){
    require(!padSequence && !std::getenv("TT_CARD") && !std::getenv("TT_DEBUG_EXAM")
            && !std::getenv("TT_LOCAL_STEPS") && !std::getenv("TT_LESSON_SNAPSHOT"));
    const State snapshot=m;
    constexpr unsigned arena=0x1be0000,sp=arena+0xf800;
    auto rd=[&](unsigned addr){return uint32_t(m.read(addr,4));};
    auto put=[&](unsigned addr,unsigned val){m.store(addr,4,val);};
    const char* phase="init";
    unsigned sample=0,calls=0;
    auto check=[&](bool ok,unsigned line){
        if(!ok){
            std::cerr<<"Campaign mismatch "<<phase<<" case "<<sample<<" line "<<line
                     <<" pc "<<std::hex<<m.pc<<" v0 "<<m.lo[2]<<std::dec<<"\n";
            throw std::runtime_error("PAL campaign regression");
        }
    };
#define PAL_VERIFY(expr) check(bool(expr),__LINE__)
    auto invoke=[&](unsigned pc,unsigned a0,unsigned a1=0,unsigned a2=0,unsigned a3=0,unsigned stop=0,unsigned t0=0){
        static_cast<State&>(m)=snapshot;
        m.pc=pc;m.lo[4]=a0;m.lo[5]=a1;m.lo[6]=a2;m.lo[7]=a3;m.lo[8]=t0;m.lo[29]=sp;m.lo[31]=0;
        try{
            for(unsigned n=0;m.pc && m.pc!=stop && n<2000000;++n){
                if(!session.advance(m))break;
            }
        }catch(...){
            std::cerr<<phase<<" #"<<sample<<" entry "<<std::hex<<pc<<" at "<<m.pc
                     <<" ra "<<m.lo[31]<<" args "<<m.lo[4]<<" "<<m.lo[5]<<" "<<m.lo[6]
                     <<" sp "<<m.lo[29]<<" caller "<<rd(unsigned(m.lo[29]))<<std::dec<<"\n";
            throw;
        }
        if(m.pc!=stop)std::cerr<<"Entry "<<std::hex<<pc<<" stopped at "<<m.pc<<std::dec<<"\n";
        PAL_VERIFY(m.pc==stop && (stop || m.lo[29]==sp));
        ++calls;
        return unsigned(m.lo[2]);
    };
    // The game profile accessor at vtable +48 and the offsets used by
    // mRaceRecord and mPresent are the ones in the PAL script bindings.
    const auto game=rd(0x5818d4);
    PAL_VERIFY(game<0x1f00000 && rd(rd(game)+0x4c)==0x303690);
    const unsigned profile=invoke(0x303690,game);
    PAL_VERIFY(profile==game+0x2b80 && profile<0x1f00000);
    const unsigned records=profile+0x84a0,present=profile+0x1dbd8;
    PAL_VERIFY(rd(records+0xc04)==10 && rd(present)==0x5c2ac0);
    const auto start=std::chrono::steady_clock::now();
    phase="event lookup";
    constexpr unsigned ids=0x964f80;
    const auto sorted=rd(rd(0x58140c));
    PAL_VERIFY(rd(ids)==0x44495447 && rd(ids+4)==406 && rd(ids+12)==35);
    PAL_VERIFY(rd(sorted)==0x42445447 && rd(sorted+8)==406);
    std::map<std::string,unsigned> events;
    std::map<std::string,unsigned> challengeNames;
    std::array<bool,406> seen{};
    unsigned challenges=0;
    for(sample=0;sample<seen.size();++sample){
        unsigned off=rd(ids+16+sample*8),id=rd(ids+20+sample*8);
        PAL_VERIFY(off<0x10000);
        unsigned name=ids+16+8*unsigned(seen.size())+off+2;
        const char* label=reinterpret_cast<const char*>(m.ram.data()+name);
        PAL_VERIFY(std::memchr(label,0,96) && *label);
        unsigned slot=invoke(0x2f4530,id);
        PAL_VERIFY(slot<seen.size() && !seen[slot] && rd(sorted+16+8*slot)==id);
        seen[slot]=true;
        auto unit=records+4+4*slot;
        PAL_VERIFY(invoke(0x2fa860,records,name)==unit);
        PAL_VERIFY(invoke(0x2fa728,records,name)==unit);
        PAL_VERIFY(events.emplace(label,unit).second);
        if(std::string_view(label).starts_with("ttc01_")){
            challengeNames.emplace(label,name);
            ++challenges;
        }
    }
    std::cout<<"Events "<<events.size()<<" challenge labels "<<challenges<<"\n";
    phase="present";
    // MPresent stores 29 words after its vtable. setByTime adds 0x364
    // before addressing the same bitset. Exercise both ends of each word.
    const auto next=rd(present+0x78);
    std::array<unsigned,29> flags{};
    for(unsigned i=0;i<flags.size();++i)put(present+4+4*i,0);
    for(sample=0;sample<928;++sample){
        unsigned index=(sample*97)%928;
        unsigned key=index<868?index:index-868;
        unsigned get=index<868?0x302848:0x302880,set=index<868?0x302860:0x302898;
        PAL_VERIFY(!invoke(get,present,key));
        invoke(set,present,key);
        PAL_VERIFY(invoke(get,present,key)==1);
        invoke(set,present,key);
        flags[index/32]|=1u<<(index%32);
        for(unsigned j=0;j<flags.size();++j)PAL_VERIFY(rd(present+4+4*j)==flags[j]);
        PAL_VERIFY(rd(present)==0x5c2ac0 && rd(present+0x78)==next);
    }
    std::cout<<"Present bits 928 duplicate writes 928\n";
    // The high nibbles hold the best and most recent results. The
    // independent expected value is checked against the whole unit.
    phase="race record";
    constexpr unsigned scratch=arena+0x2800;
    unsigned transitions=0;
    for(unsigned kind=1;kind<=3;++kind)for(unsigned old=0;old<16;++old)
    for(unsigned result=0;result<16;++result){
        sample=++transitions;
        unsigned before=0x125af000|(old<<4)|kind;
        put(scratch,before);
        unsigned changed=invoke(0x2fa450,scratch,kind,result);
        unsigned expected=(before&0xfffff00f)|(result<<8)|(std::min(old,result)<<4);
        PAL_VERIFY(changed==unsigned(result<old) && rd(scratch)==expected);
        PAL_VERIFY(!invoke(0x2fa450,scratch,kind%3+1,0) && rd(scratch)==expected);
        invoke(0x2fa408,scratch);
        PAL_VERIFY(rd(scratch)==(expected|0xf000));
    }
    for(sample=0;sample<=256;++sample){
        put(scratch,0x1200ff00);
        const unsigned score=std::min(sample,255u);
        PAL_VERIFY(invoke(0x2fa418,scratch,sample)==(score>0));
        PAL_VERIFY(!invoke(0x2fa418,scratch,sample/2));
        PAL_VERIFY(rd(scratch)==(0x1200ff00|(score<<16)));
    }
    std::cout<<"Result transitions "<<transitions<<" scores 257\n";
    phase="license progression";
    for(sample=1;sample<=4;++sample){
        unsigned name=arena+0x2000;
        std::snprintf(reinterpret_cast<char*>(m.ram.data()+name),8,"lt%u",sample);
        std::array<unsigned,10> units{};
        for(unsigned j=0;j<10;++j){
            char label[32];std::snprintf(label,sizeof label,"uklt%u%04u",sample,j+1);
            units[j]=events.at(label);
            put(units[j],0xfff0);
        }
        for(unsigned j=0;j<10;++j){
            PAL_VERIFY(invoke(0x2face0,records,name)==(j==9));
            PAL_VERIFY(!invoke(0x2facb8,records,name));
            PAL_VERIFY(invoke(0x2fa450,units[j],1,11)==1);
        }
        PAL_VERIFY(invoke(0x2facb8,records,name) && invoke(0x2fad10,records,name,11));
        PAL_VERIFY(!invoke(0x2fac90,records,name));
        for(auto unit:units)PAL_VERIFY(invoke(0x2fa450,unit,1,10));
        PAL_VERIFY(invoke(0x2fac90,records,name) && !invoke(0x2fac68,records,name));
        for(auto unit:units){
            PAL_VERIFY(invoke(0x2fa450,unit,1,9));
            PAL_VERIFY(!invoke(0x2fa450,unit,1,11));
        }
        PAL_VERIFY(invoke(0x2fac68,records,name));
    }
    std::cout<<"License progressions 4 records 40\n";
    phase="championship";
    constexpr unsigned series=arena, race=arena+0x1000, order=arena+0x1100;
    constexpr unsigned points[]={10,6,4,3,2,1};
    auto scoreAddr=[](unsigned rider){return series+0x318+0x1a0*rider;};
    std::array<unsigned,6> riders{0,1,2,3,4,5};
    put(race+0x60,arena+0x1200);
    put(arena+0x1200,6);put(arena+0x1208,order);
    for(unsigned j=0;j<6;++j){
        unsigned entry=arena+0x3000+j*0x800;
        put(order+4*j,entry);put(entry+0x14,j);put(entry+0x18,entry+0x100);
        PAL_VERIFY(invoke(0x2f3330,series,j)==points[j]);
    }
    unsigned permutations=0;
    do{
        sample=++permutations;
        for(unsigned j=0;j<6;++j){
            put(scoreAddr(j),0);
            m.store(rd(order+4*riders[j])+0x100+0x5d3,1,j);
        }
        invoke(0x263938,series,race);
        for(unsigned j=0;j<6;++j){
            PAL_VERIFY(rd(scoreAddr(riders[j]))==points[j]);
            if(!riders[j]){
                PAL_VERIFY(invoke(0x263c38,series)==j && invoke(0x263c70,series)==j);
                PAL_VERIFY(invoke(0x263bf8,series)==(j==0));
            }
        }
    }while(std::next_permutation(riders.begin(),riders.end()));
    std::cout<<"Championship permutations "<<permutations<<"\n";
    phase="ties";
    for(sample=0;sample<243;++sample){
        put(scoreAddr(0),10);
        unsigned bits=sample,strict=0,tied=0;
        for(unsigned j=1;j<6;++j){
            unsigned score=9+bits%3;bits/=3;
            put(scoreAddr(j),score);strict+=score>10;tied+=score>=10;
        }
        PAL_VERIFY(invoke(0x263c38,series)==tied && invoke(0x263c70,series)==strict);
        PAL_VERIFY(invoke(0x263bf8,series)==(tied==0));
    }
    std::cout<<"Championship ties 243\n";
    phase="rank counters";
    const unsigned previous=invoke(0x303a10,profile);
    for(unsigned rank=0;rank<7;++rank){
        const auto old=rd(profile+0x54+4*rank);
        invoke(0x3039d8,profile,rank);
        PAL_VERIFY(rd(profile+0x54+4*rank)==old+1);
        PAL_VERIFY(invoke(0x303a10,profile)==previous+rank+1);
    }
    // Out-of-range jumps to JR ra with the address still in v0. This
    // setter has no boolean result. Check both the counters and guard.
    const unsigned guard=rd(profile+0x70);
    invoke(0x3039d8,profile,7);
    PAL_VERIFY(rd(profile+0x70)==guard && invoke(0x303a10,profile)==previous+7);
    for(unsigned rank=0;rank<6;++rank)m.store(scratch+0x20+rank*2,2,65535-rank*7921);
    for(unsigned rank=0;rank<6;++rank)
        PAL_VERIFY(invoke(0x2f3340,scratch,rank)==100*(65535-rank*7921));
    PAL_VERIFY(!invoke(0x2f3340,scratch,6) && !invoke(0x2f3340,scratch,0xffffffff));
    phase="championship sequence";
    unsigned championships=0,stages=0;
    constexpr unsigned name=arena+0x2000,context=arena+0x7000;
    for(const auto& [label,unit]:events){
        if(!label.starts_with("tt_") || !label.ends_with("00") || label.size()<5)continue;
        const auto suffix=label.size()-4;
        if(label[suffix-1]!='_' || label[suffix]!='0' || label[suffix+1]<'1' || label[suffix+1]>'9')continue;
        sample=++championships;
        unsigned count=label[suffix+1]-'0';
        std::memset(m.ram.data()+series,0,0x1000);
        m.store(series+0xa0,8,~uint64_t(0));
        PAL_VERIFY(label.size()<32);
        std::memcpy(m.ram.data()+name,label.c_str(),label.size()+1);
        // TTN1 does not contain the worker queue for resource loading.
        // End this prefix at entry to the resource lookup, before its
        // first instruction. Subsequent stage tests are independent calls.
        invoke(0x263a40,series,name,0,0,0x2f3058);
        PAL_VERIFY(m.lo[31]==0x263b0c && m.lo[4]==series && m.lo[29]==sp-0x20);
        PAL_VERIFY(rd(series+0x178)==0 && rd(series+0x17c)==count-1);
        PAL_VERIFY(std::strcmp(reinterpret_cast<char*>(m.ram.data()+series+0x138),label.c_str())==0);
        put(unit,0xfff0);
        for(unsigned stage=0;stage<count;++stage){
            std::string expected=label;
            expected.back()=char('1'+stage);
            PAL_VERIFY(events.contains(expected));
            const char* current=reinterpret_cast<char*>(m.ram.data()+series+0x158);
            PAL_VERIFY(std::memchr(current,0,32) && expected==current);
            PAL_VERIFY(rd(series+0x178)==stage && rd(series+0x118)!=0xffffffff);
            const unsigned last=invoke(0x263cc8,series);
            PAL_VERIFY(last==(stage+1==count));
            invoke(0x113eb0,context);
            PAL_VERIFY(rd(context+0x4b0)==0xffffffff && !rd(context+0x4ac) && !rd(context+0x4bc));
            const unsigned active=rd(0x57cde4);
            put(0x57cde4,context);
            // Same six riders every event, rotate the winner each stage.
            unsigned before[6]{};
            for(unsigned j=0;j<6;++j){
                before[j]=rd(scoreAddr(j));
                m.store(rd(order+4*j)+0x100+0x5d3,1,(j+stage)%6);
            }
            invoke(0x263938,series,race);
            for(unsigned j=0;j<6;++j)PAL_VERIFY(rd(scoreAddr(j))==before[j]+points[(j+stage)%6]);
            const auto rank=invoke(0x263c38,series);
            unsigned award=invoke(0x2f3340,series,stage%6);
            PAL_VERIFY(award==unsigned(m.read(series+0x20+2*(stage%6),2))*100);
            invoke(0x513f30,context,last);
            invoke(0x513f58,context,award);
            invoke(0x513f80,context,rank);
            PAL_VERIFY(invoke(0x513f20,context)==last && invoke(0x513f48,context)==award &&
                       invoke(0x513f70,context)==rank);
            put(0x57cde4,active);
            unsigned child=events.at(expected);
            put(child,0xfff0);
            PAL_VERIFY(invoke(0x2fa450,child,2,stage%6));
            const auto prior=(rd(unit)>>4)&15;
            PAL_VERIFY(invoke(0x2fa450,unit,2,rank)==(rank<prior));
            // Non-final stages must take the actual PAL advance routine.
            if(!last)invoke(0x2639e0,series);
            ++stages;
        }
    }
    PAL_VERIFY(championships==11 && stages==43);
    std::cout<<"Series "<<championships<<" stages "<<stages<<"\n";
    phase="challenge results";
    unsigned tested=0;
    for(const auto& [label,key]:challengeNames){
        const unsigned unit=events.at(label);
        sample=tested;
        put(unit,0xfff0);
        // Original quick-challenge result branch. Exercise both outcomes
        // at +88 through the virtual profile lookup and record update.
        // The outcome is a fixture, not evidence of winning the event.
        for(unsigned outcome:{0xffffffffu,0u,1u,1u}){
            static_cast<State&>(m)=snapshot;
            m.pc=0x111614;m.lo[16]=context;m.lo[17]=race;m.lo[20]=0x580000;
            m.lo[21]=key;m.lo[29]=sp;
            put(race+0x88,outcome);
            bool updated=false;
            for(unsigned n=0;m.pc!=0x11165c && n<100000;++n){
                if(m.pc==0x2fa450){
                    PAL_VERIFY(!updated && m.lo[4]==unit && m.lo[5]==3 && !m.lo[6]);
                    updated=true;
                }
                if(!session.advance(m))break;
            }
            PAL_VERIFY(m.pc==0x11165c && m.lo[29]==sp && updated==(outcome==1));
            PAL_VERIFY(rd(unit)==(updated?0xf003:0xfff0));
        }
        PAL_VERIFY(!invoke(0x2fa450,unit,3,1) && rd(unit)==0xf103);
        ++tested;
    }
    PAL_VERIFY(tested==118);
    std::cout<<"Challenge branch "<<tested*4<<" paths\n";
    phase="garage";
    constexpr unsigned bikes=0x963e00;
    PAL_VERIFY(rd(bikes)==0x44495447 && rd(bikes+4)==135 && !rd(bikes+12));
    const unsigned garage=profile+0x260;
    const auto existing=invoke(0x2fe070,garage);
    const auto riding=rd(garage+0x8210);
    PAL_VERIFY(existing==1 && riding==0);
    unsigned matched=0;
    std::map<std::string,unsigned> models;
    for(sample=0;sample<135;++sample){
        const auto off=rd(bikes+16+sample*8);
        PAL_VERIFY(off<0x1000);
        const auto model=bikes+16+135*8+off+2;
        auto str=reinterpret_cast<char*>(m.ram.data()+model);
        PAL_VERIFY(std::memchr(str,0,96) && *str);
        matched+=events.contains(std::string("ttc01_")+str);
        unsigned id=rd(bikes+20+sample*8);
        PAL_VERIFY(models.emplace(str,id).second);
        PAL_VERIFY(invoke(0x2f3d30,model)==id);
        unsigned index=invoke(0x2fdee0,garage,model,0,rd(profile+0x1dd0c),0,0);
        PAL_VERIFY(index==existing+sample);
        PAL_VERIFY(rd(garage+8+32*index)==id && invoke(0x2fe070,garage)==index+1);
        PAL_VERIFY(rd(garage+0x8210)==riding);
        invoke(0x2fdfb0,garage,index);
        PAL_VERIFY(invoke(0x2fe070,garage)==index && invoke(0x2fd9e0,garage)==index);
        invoke(0x2fe018,garage,index,0);
        PAL_VERIFY(invoke(0x2fe070,garage)==index+1 && rd(garage+8+32*index)==id);
    }
    unsigned regional=0;
    for(const auto& [label,key]:challengeNames){
        const auto model=label.substr(6);
        if(models.contains(model))continue;
        auto suffix=model.rfind('_');
        PAL_VERIFY(suffix!=std::string::npos);
        if(model.ends_with("_rm_"+model.substr(suffix+1)))suffix-=3;
        auto eu=model.substr(0,suffix)+"_eu"+model.substr(suffix);
        // Both event names exist. Do not silently substitute the reward.
        PAL_VERIFY(models.contains(eu) && challengeNames.contains("ttc01_"+eu));
        ++regional;
    }
    PAL_VERIFY(matched==107 && regional==11);
    std::cout<<"Garage models 135 label matches "<<matched<<"\n";
    // Nonuniform flags expose word swaps that all-zero/all-one data hides.
    for(unsigned i=0;i<flags.size();++i)put(present+4+4*i,0);
    for(unsigned i=0;i<928;++i)if((i*37+19)%11<4)
        invoke(i<868?0x302860:0x302898,present,i<868?i:i-868);
    phase="serialization";
    constexpr unsigned packed=arena-0x60000, again=arena-0x30000;
    PAL_VERIFY(rd(rd(profile)+0x14)==0x304390 && rd(rd(profile)+0x2c)==0x304410 &&
               rd(rd(profile)+0x34)==0x3044c0);
    const unsigned size=invoke(0x304390,profile);
    PAL_VERIFY(size>0x1d000 && size<0x2fff0);
    std::vector<uint8_t> savedUnits(m.ram.data()+records+4,m.ram.data()+records+4+3072);
    std::vector<uint8_t> savedAwards(m.ram.data()+present+4,m.ram.data()+present+4+116);
    for(auto dst:{packed,again}){
        std::memset(m.ram.data()+dst,0,size);
        put(dst-4,0xaabbccdd);put(dst+size,0x12344321);
    }
    auto serialized=invoke(0x304410,profile,packed);
    PAL_VERIFY(serialized==packed+size);
    std::vector<uint8_t> original(m.ram.data()+packed,m.ram.data()+packed+size);
#ifndef TT_DESKTOP
    // Serialized payload only. Never mount an existing player directory.
    if(auto dir=_wgetenv(L"TT_TEST_CARD_DIR");dir && *dir && std::getenv("TT_CAMPAIGN_CARD")){
        PAL_VERIFY(std::filesystem::create_directory(dir));
        PAL_VERIFY(_putenv_s("TT_CARD","test")==0);
        auto data=m.ram.data()+packed;
        {
            PalCard card;
            PAL_VERIFY(card.mount() && card.open("TEST",0x40)==0);
            int fd=card.open("TEST/PROFILE",0x200);
            PAL_VERIFY(fd>=0 && card.transfer(fd,data,size,true)==int(size));
            PAL_VERIFY(card.close(fd)==0);
        }
        std::memset(data,0xcc,size);
        {
            PalCard card;
            PAL_VERIFY(card.mount());
            int fd=card.open("TEST/PROFILE",1);
            PAL_VERIFY(fd>=0 && card.transfer(fd,data,size,false)==int(size));
            uint8_t extra{};
            PAL_VERIFY(card.transfer(fd,&extra,1,false)==0 && card.close(fd)==0);
        }
        PAL_VERIFY(_putenv_s("TT_CARD","")==0);
        PAL_VERIFY(std::equal(original.begin(),original.end(),data));
        std::cout<<"Card payload "<<size<<" remount exact\n";
    }
#endif
    // The PAL reader appends one history item (53bc80 -> 53bdf8).
    // Deserialize into a newly constructed profile, as on first load.
    constexpr unsigned fresh=arena-0xa0000;
    std::memset(m.ram.data()+fresh,0,0x30000);
    invoke(0x304128,fresh);
    PAL_VERIFY(rd(fresh)==rd(profile) && rd(fresh+0x1dd20)==0);
    PAL_VERIFY(invoke(0x3044c0,fresh,packed)==packed+size);
    PAL_VERIFY(!std::memcmp(m.ram.data()+fresh+0x84a4,savedUnits.data(),savedUnits.size()));
    PAL_VERIFY(!std::memcmp(m.ram.data()+fresh+0x1dbdc,savedAwards.data(),savedAwards.size()));
    PAL_VERIFY(invoke(0x303a10,fresh)==previous+7);
    PAL_VERIFY(invoke(0x2fe070,fresh+0x260)==existing+135 && rd(fresh+0x260+0x8210)==riding);
    PAL_VERIFY(!std::memcmp(m.ram.data()+fresh+0x268,m.ram.data()+garage+8,32000));
    for(unsigned group=1;group<=4;++group){
        std::snprintf(reinterpret_cast<char*>(m.ram.data()+name),8,"lt%u",group);
        PAL_VERIFY(invoke(0x2face0,fresh+0x84a0,name) && invoke(0x2fac68,fresh+0x84a0,name));
    }
    for(unsigned i=0;i<928;++i)
        PAL_VERIFY(invoke(i<868?0x302848:0x302880,fresh+0x1dbd8,i<868?i:i-868)==((i*37+19)%11<4));
    PAL_VERIFY(invoke(0x304410,fresh,again)==again+size);
    for(auto dst:{packed,again})PAL_VERIFY(rd(dst-4)==0xaabbccdd && rd(dst+size)==0x12344321);
    unsigned differences=0;
    for(unsigned i=0;i<size;++i){
        if(original[i]==m.ram[again+i] && original[i]==m.ram[packed+i])continue;
        if(differences++<12)std::cerr<<"Diff "<<std::hex<<i<<" "<<unsigned(original[i])
            <<" "<<unsigned(m.ram[packed+i])<<" "<<unsigned(m.ram[again+i])<<std::dec<<"\n";
    }
    if(differences)std::cerr<<"Profile differences "<<differences<<" of "<<size<<"\n";
    PAL_VERIFY(!differences);
    std::cout<<"Profile bytes "<<size<<" roundtrip exact\n";
    std::cout<<"Campaign calls "<<calls<<" in "
             <<std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start).count()<<" ms\n";
#undef PAL_VERIFY
    return 0;
}
