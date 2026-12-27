using System;
using System.IO;
using System.Diagnostics;
using System.IO.Compression;
using System.Reflection;
using System.Windows.Forms;
using System.Security.Cryptography;

class PalSetup {
    [STAThread]
    static int Main(string[] args) {
        bool plan = args.Length > 0 && args[0] == "--plan";
        try {
            Console.WriteLine("Tourist Trophy PAL | Prueba experimental Windows x64");
            Console.WriteLine("Compila en este PC con tu ISO SCES-533.72. No incluye el juego.");
            string iso;
            if (args.Length > (plan ? 1 : 0)) iso = Path.GetFullPath(args[plan ? 1 : 0]);
            else {
                using (var picker = new OpenFileDialog { Filter = "ISO PAL|*.iso", Title = "Selecciona tu ISO original" }) {
                    if (picker.ShowDialog() != DialogResult.OK) return 1;
                    iso = picker.FileName;
                }
            }
            if (new FileInfo(iso).Length != 3173777408L) throw new Exception("Tamano de ISO incorrecto.");
            Console.WriteLine("Verificando ISO...");
            using (var hash = SHA256.Create())
            using (var file = File.OpenRead(iso))
                if (BitConverter.ToString(hash.ComputeHash(file)).Replace("-", "") != "3EEF5D72FFB9A6F949A6B98949F50DDBA2F4CBAB89BD8798860D81DD64E9EFD1")
                    throw new Exception("ISO distinta de PAL SCES-533.72 v1.00.");
            string root = Path.Combine(plan ? Environment.CurrentDirectory : Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData), "TT-PAL", Guid.NewGuid().ToString("N").Substring(0,12));
            string src = Path.Combine(root, "source"), dest = Path.Combine(root, "game");
            Directory.CreateDirectory(root);
            Console.WriteLine(root);
            using (var stream = Assembly.GetExecutingAssembly().GetManifestResourceStream("source.zip"))
            using (var archive = new ZipArchive(stream, ZipArchiveMode.Read))
                archive.ExtractToDirectory(src);
            var ps = Path.Combine(Environment.SystemDirectory, @"WindowsPowerShell\v1.0\powershell.exe");
            var run = new ProcessStartInfo(ps, "-NoProfile -File \"" + Path.Combine(src, @"tools\Install-PalPrerequisites.ps1") + "\" -Iso \"" + iso + "\" -Destination \"" + dest + "\"" + (plan ? " -PlanOnly" : "")) { UseShellExecute=false, WorkingDirectory=src };
            using (var p = Process.Start(run)) {
                p.WaitForExit();
                if (p.ExitCode != 0) throw new Exception("Error de preparacion " + p.ExitCode + ". Revisa los mensajes anteriores.");
            }
            if (plan) return 0;
            string exe = Path.Combine(dest, @"src-local\Tourist Trophy.exe");
            if (!File.Exists(exe)) throw new Exception("Falta el ejecutable local.");
            Console.WriteLine("Juego local: " + exe);
            Process.Start("explorer.exe", "/select,\"" + exe + "\"");
            if (MessageBox.Show("¿Iniciar el juego ahora?", "Tourist Trophy PAL", MessageBoxButtons.YesNo) == DialogResult.Yes)
                Process.Start(exe, "\"" + iso + "\"");
            return 0;
        } catch (Exception ex) {
            Console.Error.WriteLine(ex.Message);
            if (!plan) MessageBox.Show(ex.Message, "Tourist Trophy PAL", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 2;
        }
    }
}
