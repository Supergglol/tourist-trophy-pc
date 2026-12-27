// Export metadata without decompiling every function.
//@category TouristTrophy
import java.io.*;
import java.nio.file.*;
import java.util.*;
import com.google.gson.Gson;
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.program.model.listing.*;
import ghidra.program.model.address.*;
import ghidra.program.model.symbol.*;

public class ExportPAL extends GhidraScript {
    private final Gson gson=new Gson();
    private BufferedWriter out;
    private void emit(Object data) throws IOException {
        out.write(gson.toJson(data)); out.newLine();
    }
    public void run() throws Exception {
        String[] args=getScriptArgs();
        if(!currentProgram.getLanguageID().toString().startsWith("r5900:")) throw new IOException("Wrong language");
        try(BufferedWriter writer=Files.newBufferedWriter(Path.of(args[0]))){
            out=writer;
            emit(Map.of("digest",args[1],"generation",args[2]));
            if(args.length>3){
                Address a=toAddr(Long.parseLong(args[3],16));
                Function f=getFunctionContaining(a);
                if(f==null && currentProgram.getMemory().contains(a)){
                    disassemble(a);
                    if(getInstructionAt(a)!=null) f=createFunction(a,null);
                }
                if(f==null) throw new IOException("No function at "+a);
                DecompInterface dc=new DecompInterface();
                try {
                    if(!dc.openProgram(currentProgram)) throw new IOException(dc.getLastMessage());
                    var result=dc.decompileFunction(f,45,monitor);
                    if(!result.decompileCompleted()) throw new IOException(result.getErrorMessage());
                    emit(Map.of("fn",f.getEntryPoint().getOffset(),"name",f.getName(),
                        "last",f.getBody().getMaxAddress().getOffset(),"body",result.getDecompiledFunction().getC()));
                }finally{dc.dispose();}
            }else{
                for(Function f:currentProgram.getFunctionManager().getFunctions(true)){
                    monitor.checkCancelled();
                    emit(Map.of("fn",f.getEntryPoint().getOffset(),"name",f.getName(),
                        "last",f.getBody().getMaxAddress().getOffset()));
                }
                var rm=currentProgram.getReferenceManager();
                var sources=rm.getReferenceSourceIterator(currentProgram.getMemory(),true);
                while(sources.hasNext()){
                    monitor.checkCancelled();
                    Address a=sources.next();
                    for(Reference r:rm.getReferencesFrom(a)){
                        if(!r.isMemoryReference()) continue;
                        emit(Map.of("src",a.getOffset(),"dst",r.getToAddress().getOffset(),"kind",r.getReferenceType().toString()));
                    }
                }
                var symbols=currentProgram.getSymbolTable().getAllSymbols(false);
                while(symbols.hasNext()){
                    Symbol s=symbols.next();
                    if(s.getAddress().isMemoryAddress())
                        emit(Map.of("addr",s.getAddress().getOffset(),"kind",s.getSymbolType().toString(),"name",s.getName()));
                }
                for(Data d:currentProgram.getListing().getDefinedData(true)){
                    if(d.hasStringValue() || d.isStructure() || d.isArray())
                        emit(Map.of("addr",d.getAddress().getOffset(),"kind",d.getDataType().getName(),
                            "name",d.hasStringValue()?d.getDefaultValueRepresentation():d.getLabel()==null?"":d.getLabel()));
                }
            }
        }
        println("PAL_EXPORT_OK");
    }
}
