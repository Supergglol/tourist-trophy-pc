using System;
using System.IO;
using System.Drawing;
using System.Diagnostics;
using System.Runtime.InteropServices;
using System.Windows.Forms;
using System.Text;

sealed class Launcher : Form {
    Process gameProcess;
    PalReport report;
    static readonly string Root=AppDomain.CurrentDomain.BaseDirectory;
    static readonly string Ini=Path.Combine(Root,"Graphics.ini");
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]
    static extern int GetPrivateProfileString(string section,string key,string def,StringBuilder value,int length,string path);
    [DllImport("kernel32.dll",CharSet=CharSet.Unicode)]
    static extern bool WritePrivateProfileString(string section,string key,string value,string path);
    static string Read(string k,string def){
        var b=new StringBuilder(128);
        GetPrivateProfileString("Graphics",k,def,b,b.Capacity,Ini);
        return b.ToString();
    }
    static void Write(string k,string v){
        if(!WritePrivateProfileString("Graphics",k,v,Ini)) throw new IOException("No se pudo guardar Graphics.ini");
    }
    ComboBox mode,api,geometry,grid;
    CheckBox wide;
    CheckBox selector,compat;
    static Color red=Color.FromArgb(211,34,48);
    T Place<T>(T c,string title,int x,int y,int w,int h) where T:Control {
        c.Text=title;
        c.SetBounds(x,y,w,h);
        Controls.Add(c);
        return c;
    }
    ComboBox Choice(string title,string key,int y,params string[] items){
        Place(new Label(),title,36,y+3,235,26);
        var c=Place(new ComboBox(),"",280,y,196,28);
        c.DropDownStyle=ComboBoxStyle.DropDownList;
        c.Items.AddRange(items);
        c.SelectedIndex=Math.Max(0,c.FindStringExact(Read(key,items[0])));
        return c;
    }
    Launcher(){
        Text="Tourist Trophy   /   PAL   72b";
        StartPosition=FormStartPosition.CenterScreen;
        FormBorderStyle=FormBorderStyle.FixedSingle;
        MaximizeBox=false;
        BackColor=Color.FromArgb(22,25,31);
        ForeColor=Color.White;
        Font=new Font("Segoe UI",10);
        ClientSize=new Size(512,505);
        Place(new Label(),"TOURIST TROPHY",30,18,460,47).Font=new Font("Arial",26,FontStyle.Bold|FontStyle.Italic);
        Place(new Label(),"P A L    /    0 7 2 b    •      CONFIGURACIÓN GRÁFICA",36,66,464,24).ForeColor=Color.Silver;
        Place(new Panel(),"",0,100,512,4).BackColor=red;
        mode=Choice("Calidad","Mode",125,"Ultra","Ultra rendimiento","HD","Legacy");
        api=Choice("DirectX  /  cálculo Ultra","Renderer",164,"12","11");
        geometry=Choice("Geometría","Geometry",203,"Auto","GPU","CPU");
        grid=Choice("Composición","GpuGrid",242,"Auto","GPU","CPU");
        selector=Place(new CheckBox(),"Selector de motos en alta resolución",36,281,440,28);
        selector.Checked=Read("UltraSelector","1")!="0";
        compat=Place(new CheckBox(),"Ejecutable compatible (SSE4.1)",36,313,440,28);
        compat.Checked=Read("Compatible","0")=="1";
        wide=Place(new CheckBox(),"Salida 16:9  /  1080p  (activa 16:9 en el juego)",36,346,460,28);
        wide.Checked=Read("Wide","0")=="1";
        var status=Place(new Label(),"",36,468,298,26);
        status.ForeColor=Color.Silver;
        var logs=Place(new Button(),"Abrir registros",339,459,137,34);
        logs.FlatStyle=FlatStyle.Flat;
        logs.Click+=delegate {
            try{
                var dir=Directory.CreateDirectory(Path.Combine(Root,"PAL-Logs"));
                Process.Start(new ProcessStartInfo(dir.FullName){UseShellExecute=true});
            }catch(Exception e){MessageBox.Show(e.Message);}
        };
        EventHandler update=delegate {
            api.Enabled=geometry.Enabled=grid.Enabled=selector.Enabled=mode.Text=="Ultra";
            status.Text=mode.Text=="Ultra rendimiento"?"PAL nativo   /   640 × 512   /   50 Hz":
                mode.Text=="Ultra"?"Ultra   /   9 muestras por píxel":mode.Text+"   /   PAL";
        };
        mode.SelectedIndexChanged+=update;
        update(null,null);
        var save=Place(new Button(),"Guardar",36,402,137,48);
        var play=Place(new Button(),"GUARDAR Y JUGAR   ›",185,402,291,48);
        play.Font=new Font(Font,FontStyle.Bold);
        play.BackColor=red;
        play.FlatStyle=save.FlatStyle=FlatStyle.Flat;
        play.FlatAppearance.BorderSize=0;
        AcceptButton=play;
        EventHandler submit=delegate(object sender,EventArgs args){
            try{
                SaveSettings();
                status.Text="Ajustes guardados";
                if(sender==play){
                    var start=new ProcessStartInfo(Game()){WorkingDirectory=Root,UseShellExecute=false};
                    const string disc="Tourist Trophy TRRS.iso";
                    string local=Path.GetFullPath(Path.Combine(Root,@"..\..\..",disc));
                    if(!File.Exists(Path.Combine(Root,disc)) && File.Exists(local)
                        && String.IsNullOrEmpty(Environment.GetEnvironmentVariable("TT_DISC")))
                        start.EnvironmentVariables["TT_DISC"]=local;
                    try{report=new PalReport(Path.Combine(Root,"PAL-Logs"),mode.Text);}
                    catch(Exception){report=null;}
                    gameProcess=Process.Start(start);
                    Close();
                }
            }catch(Exception e){MessageBox.Show(this,e.Message,Text);}
        };
        save.Click+=submit;
        play.Click+=submit;
    }
    void SaveSettings(){
        Write("Wide",wide.Checked?"1":"0");
        Write("Mode",mode.Text);Write("Renderer",api.Text);
        Write("Geometry",geometry.Text);Write("GpuGrid",grid.Text);
        Write("UltraSelector",selector.Checked?"1":"0");
        Write("Compatible",compat.Checked?"1":"0");
    }
    string Game(){return Path.Combine(Root,compat.Checked?"Tourist Trophy Compatible.exe":"Tourist Trophy.exe");}
    [STAThread] static int Main(string[] args){
        Application.EnableVisualStyles();
        using(var form=new Launcher()){
            if(args.Length==1 && args[0]=="--check"){
                using(var b=new Bitmap(form.Width,form.Height)){
                    form.DrawToBitmap(b,form.ClientRectangle);
                }
                return File.Exists(form.Game()) && form.api.Enabled==(form.mode.Text=="Ultra") ? 0 : 1;
            }
            Application.Run(form);
            // The window is already closed. No polling or file reads during play.
            if(form.gameProcess!=null)using(var game=form.gameProcess){
                try{
                    game.WaitForExit();
                    if(form.report!=null)form.report.Save(game.ExitCode);
                }catch(Exception e){Debug.WriteLine(e);}
            }
        }
        return 0;
    }
}
