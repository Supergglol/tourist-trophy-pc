#include "../src/runtime/machine.hpp"
#include "catalog_ops.inc"
#include "pal_mmi_diff.hpp"
namespace trap_test {
#include "catalog_break.inc"
}
namespace eret_test {
#include "catalog_eret.inc"
}
namespace div_test {
#include "catalog_div.inc"
}

int main(){
    Machine m;
    require(eeAdd(0x7f400000,0x7f400000)==0x7fc00000);
    require(eeAdd(0x7f800000,0xff000000)==0x7f000000);
    require(eeAdd(0xff800000,0x7f000000)==0xff000000);
    require(eeAdd(0x7f800001,0xff800000)==0x74000000);
    require(eeAdd(0x7fffffff,0xffffffff)==0);
    require(eeAdd(0x7fffffff,0x7fffffff)==0x7fffffff);
    struct DivCase { int32_t a,b,q,r; };
    for(auto c : {DivCase{0,0,-1,0},DivCase{7,0,-1,7},DivCase{-7,0,1,-7},
                  DivCase{INT32_MIN,0,1,INT32_MIN},DivCase{INT32_MIN,-1,INT32_MIN,0},
                  DivCase{-17,5,-3,-2},DivCase{17,-5,-3,2},DivCase{-17,-5,3,-2}}){
        m.lo[4]=uint32_t(c.a);m.lo[5]=uint32_t(c.b);m.lo[31]=0x100008;
        div_test::run_0(m);
        require(m.pc==0x100008 && m.special[0]==uint64_t(c.r) &&
                m.special[1]==uint64_t(c.q) && m.lo[2]==uint64_t(c.q));
    }
    static_cast<State&>(m)=State{};
    m.lo[1]=0x80123450;
    m.cause=36; m.badVAddr=0x1234; m.badPAddr=0x5678; m.lo[6]=11;
    m.status=0x10003;
    eret_test::run_0(m);
    require(m.pc==0x80123450 && m.status==0x10001 && m.lo[2]==0xffffffff80123450ull);
    require(m.lo[3]==36 && m.lo[4]==0x1234 && m.lo[5]==0x5678);
    require(m.lo[7]==11 && m.special[0]==11 && m.special[2]==11);
    m.status=7; m.errorPC=0x123456;
    eret_test::run_0(m);
    require(m.pc==m.errorPC && m.status==3);
    m.special[0]=m.special[2]=0;
    try {
        trap_test::run_0(m);
        return 1;
    } catch(const std::runtime_error& e) {
        require(m.pc==4 && m.lo[2]==7 && std::string(e.what())=="EE BREAK code=1 pc=0x4");
        require(m.status==3 && m.epc==0x80123450 && m.cause==36);
    }
    m.status=0x10001; m.cause=0x80000400;
    m.breakFault(0x104,true);
    require(m.status==0x10003 && m.epc==0x100 && m.cause==0x80000424);
    m.status&=~2u;
    m.breakFault(0x200,false);
    require(m.epc==0x200 && m.cause==0x424);
    m.lo[2]=0x100;
    m.lo[5]=0xfeedabcd01234567ull;
    m.lo[6]=0x80000000;
    m.store(0x100,4,0xdeadbeef);
    m.lo[3]=0x12345600;
    m.hi[3]=0xffff0000ffffffffull;
    m.lo[4]=0x12345678ffffffffull;
    m.hi[4]=0x0000000180000000ull;
    m.lo[7]=0xdeadbeef00001234ull;
    m.hi[7]=0xabcdef00ffff9876ull;
    m.lo[9]=0xffffffff000000ffull;
    m.hi[9]=0x8000000000ff0000ull;
    m.lo[10]=0x00345600;
    m.hi[10]=0xffff0000ffffff00ull;
    run_0(m);
    require(m.special[1]==0xffffffff80000100ull && m.special[0]==0x7fffffff && !m.lo[0]);
    require(m.lo[12]==0xffffffff81234567ull && m.lo[13]==0x1234567 && m.lo[14]==m.special[1]);
    require(m.special[3]==0x1234567 && m.special[2]==0x7fffff80);
    require(m.lo[15]==0x0000ffffffff0100ull && m.hi[15]==0x0000ff8000004567ull);
    require(m.lo[7]==0x1234123412341234ull && m.hi[7]==0x9876987698769876ull);
    require(m.lo[4]==0x34567800ffffff00ull && m.hi[4]==0x10000000000ull);
    require(m.hi[3]==0xff && m.lo[11]==0xffffffff00ffffffull && m.hi[11]==0xffffffffffffff00ull);
    require(m.lo[8]==0x0000ffff0000001full && m.hi[8]==0x0000800000007c00ull);
    require(m.pc==0x12000000 && m.lo[3]==0xffffffffdeadbeefull); // JR uses pre-delay target
    pal_mmi_diff::check(m);
}
