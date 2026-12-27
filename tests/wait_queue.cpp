#include "../src/runtime/wait_queue.hpp"
#include <stdexcept>
static void check(bool result){
    if(!result)throw std::runtime_error("inconsistent thread wait");
}
int main(){
    WaitQueue q;
    q.wake(4);q.sleep(4);check(q.ready(4));
    q.sleep(4);check(!q.ready(4));
    q.wake(4);check(q.ready(4) && q.cancel(4)==0);
    q.wait(4,7);q.wait(1,7);q.wait(3,8);
    q.wake(4);q.wake(4);
    check(!q.ready(4) && q.cancel(4)==2 && !q.ready(4));
    check(q.grant(7)==4 && q.ready(4) && !q.ready(1));
    check(q.grant(7)==1 && q.grant(7)==0 && !q.ready(3));
    check(q.grant(8)==3 && q.ready(3));
}
