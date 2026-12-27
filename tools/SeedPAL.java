// Seed only verified CORE entry points. The packed file has no ELF headers.
//@category TouristTrophy
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;

public class SeedPAL extends GhidraScript {
    public void run() throws Exception {
        for(String arg:getScriptArgs()){
            Address a=toAddr(Long.parseLong(arg,16));
            if(!currentProgram.getMemory().contains(a)) throw new IllegalArgumentException(arg);
            if(getFunctionContaining(a)==null){
                disassemble(a);
                if(getInstructionAt(a)!=null) createFunction(a,null);
            }
        }
    }
}
