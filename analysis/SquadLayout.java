import ghidra.app.script.GhidraScript;
public class SquadLayout extends GhidraScript {
    public void run() throws Exception {
        var addr = toAddr(0x34272);
        disassemble(addr);
        while(addr.getOffset()<0x342c7){
            var inst=getInstructionAt(addr);
            if(inst==null)throw new Exception("Missing "+addr);
            println("SQUAD "+addr+" "+inst);
            addr=addr.add(inst.getLength());
        }
    }
}
