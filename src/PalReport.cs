using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Text;

// Keep file offsets, not open handles. The game owns its logs until it exits.
internal sealed class PalReport {
    readonly string root, mode;
    readonly DateTime started=DateTime.Now;
    readonly Dictionary<string,long> offsets=new Dictionary<string,long>();
    readonly DateTime previous;
    string PathFor(string name){return Path.Combine(root,name);}
    public PalReport(string directory,string preset){
        root=directory;
        mode=preset;
        foreach(string name in new[]{"pal-present.log","pal-timing.log","pal-scanout.log"}){
            var file=new FileInfo(PathFor(name));
            offsets[name]=file.Exists?file.Length:0;
        }
        previous=File.GetLastWriteTimeUtc(PathFor("ultimo-fallo.log"));
    }
    IEnumerable<string> Lines(string name){
        string path=PathFor(name);
        if(!File.Exists(path))yield break;
        using(var file=new FileStream(path,FileMode.Open,FileAccess.Read,FileShare.ReadWrite)){
            if(file.Length>=offsets[name])file.Position=offsets[name];
            using(var reader=new StreamReader(file)){
                string line;
                while((line=reader.ReadLine())!=null)yield return line;
            }
        }
    }
    public void Save(int exitCode){
        var text=new StringBuilder();
        text.AppendFormat("Tourist Trophy PAL 72b  /   {0}   /   {1:yyyy-MM-dd HH:mm:ss}\r\n",mode,started);
        text.AppendFormat("Fin {0:HH:mm:ss}   /   salida 0x{1:X8}\r\n",DateTime.Now,exitCode);
        string fault=PathFor("ultimo-fallo.log");
        bool crashed=File.Exists(fault) && File.GetLastWriteTimeUtc(fault)!=previous;
        if(crashed)text.AppendLine(File.ReadAllText(fault));
        else text.AppendLine("Sin informe de excepción nuevo en esta sesión.");
        var rates=new List<double>();
        var recent=new Queue<string>();
        int below=0;
        foreach(string line in Lines("pal-present.log")){
            var parts=line.Split(' ');
            double rate;
            if(parts.Length<4 || parts[2]!="presentations/s" ||
               !double.TryParse(parts[3],NumberStyles.Float,CultureInfo.InvariantCulture,out rate)
               || !(rate>=0 && rate<double.PositiveInfinity))continue;
            rates.Add(rate);
            if(rate<30)++below;
            recent.Enqueue(line);
            if(recent.Count>15)recent.Dequeue();
        }
        if(rates.Count>0){
            rates.Sort();
            var median=(rates[rates.Count/2]+rates[(rates.Count-1)/2])/2;
            text.AppendFormat("FPS presentados por intervalo de unos 2 s. Mediana {0:F2}, mínimo {1:F2}.\r\n",median,rates[0]);
            text.AppendFormat("Intervalos por debajo de 30 FPS (incluye cargas y menús)   {0} de {1}\r\n",below,rates.Count);
        }else text.AppendLine("Sin muestras completas de presentación.");
        foreach(string name in new[]{"pal-timing.log","pal-scanout.log"}){
            string last=null;
            foreach(var line in Lines(name))if(line.Length>0)last=line;
            if(last!=null)text.AppendLine(name+"   "+last);
        }
        foreach(string line in recent)text.AppendLine(line);
        Directory.CreateDirectory(root);
        File.WriteAllText(PathFor("ultima-partida.txt"),text.ToString(),Encoding.UTF8);
        if(crashed || exitCode!=0)File.WriteAllText(PathFor("ultima-incidencia.txt"),text.ToString(),Encoding.UTF8);
    }
}
