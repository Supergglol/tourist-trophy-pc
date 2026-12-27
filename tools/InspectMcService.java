import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.program.model.listing.*;
import java.io.*;

public class InspectMcService extends GhidraScript {
    public void run() throws Exception {
        DecompInterface dc=new DecompInterface();
        dc.openProgram(currentProgram);
        try(PrintWriter out=new PrintWriter(getScriptArgs()[0])){
            for(Function f:currentProgram.getFunctionManager().getFunctions(true)){
                out.println("// "+f.getEntryPoint());
                var res=dc.decompileFunction(f,15,monitor);
                if(res.decompileCompleted())out.println(res.getDecompiledFunction().getC());
            }
            for(Instruction i:currentProgram.getListing().getInstructions(true))
                out.println(i.getAddress()+" "+i);
        }finally{dc.dispose();}
    }
}
