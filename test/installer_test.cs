using System;
using System.Collections.Generic;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Windows.Forms;

static class InstallerTest {
    static void Check(bool success, string name) {
        if (!success) throw new Exception(name);
        Console.WriteLine("OK "+name);
    }
    static string Game(string root, string name) {
        string path=Path.Combine(root,name);
        Directory.CreateDirectory(path);
        File.WriteAllBytes(Path.Combine(path,Package.Game),new byte[]{0});
        return path;
    }
    static bool Rejected(Action operation) {
        try { operation(); }
        catch (InvalidOperationException) { return true; }
        return false;
    }
    [STAThread]
    static void Main(string[] args) {
        string root=args[0], data=Path.Combine(root,"data"), profile=Path.Combine(root,"profile");
        var old=File.ReadAllBytes(args[1]);
        var loader=File.ReadAllBytes(args[2]);
        var game=Game(root,"clean");
        var dll=Path.Combine(game,"d3d11.dll");
        var ini=Path.Combine(game,"edworld.ini");
        Func<Installation> current=()=>new Installation(game,profile,data);
        var first=current().Apply("install");
        Check(Directory.Exists(first) && File.ReadAllBytes(dll).SequenceEqual(Package.Dll) &&
              File.ReadAllText(ini).Contains("quality_preset = 1"),"clean standalone install uses Medium");
        Check(current().Ready && current().Apply("install")=="","reinstall is idempotent");
        var custom=Package.Utf8.GetBytes("quality_preset = 4\r\natmosphere_enabled = 0\r\n; keep");
        File.WriteAllBytes(ini,custom);
        current().Apply("remove",true);
        Check(!File.Exists(dll) && File.ReadAllBytes(ini).SequenceEqual(custom),"uninstall can keep INI byte for byte");
        current().Apply("install");
        var removed=current().Apply("remove",false);
        Check(!File.Exists(ini) && File.ReadAllBytes(Path.Combine(removed,"edworld.ini")).SequenceEqual(custom),
              "uninstall can archive INI");
        File.WriteAllBytes(dll, old);
        File.WriteAllBytes(ini, custom);
        var upgrade=current().Apply("install");
        Check(File.ReadAllBytes(dll).SequenceEqual(Package.Dll) && File.ReadAllBytes(ini).SequenceEqual(custom) &&
              File.ReadAllBytes(Path.Combine(upgrade,"d3d11.dll")).SequenceEqual(old),"known DLL update and INI preservation");
        current().Apply("restore");
        Check(File.ReadAllBytes(dll).SequenceEqual(old),"explicit rollback restores previous DLL");
        current().Apply("install");
        current().Apply("remove",true);
        Check(File.ReadAllBytes(dll).SequenceEqual(old) && File.ReadAllBytes(ini).SequenceEqual(custom),
              "uninstall restores the original standalone DLL");
        var alien=new byte[]{42,30,20,10};
        File.WriteAllBytes(dll,alien);
        Check(Rejected(()=>current().Apply("install")) && File.ReadAllBytes(dll).SequenceEqual(alien),"unknown proxy untouched");
        var invalid=Path.Combine(root,"empty");
        Directory.CreateDirectory(invalid);
        Check(Rejected(()=>new Installation(invalid,profile,data)),"requires EliteDangerous64.exe");

        game=Game(root,"loader");
        dll=Path.Combine(game,"d3d11.dll");
        File.WriteAllBytes(dll,loader);
        var list=Path.Combine(profile,"edloader","edloader.txt");
        Directory.CreateDirectory(Path.GetDirectoryName(list));
        var entries=Package.Utf8.GetBytes("\uFEFF; keep header\r\nAnotherPlugin.dll");
        File.WriteAllBytes(list,entries);
        Check(current().Loader,"edloader version resource detection");

        // A competing reader permits reads but denies file replacement after the DLL/INI writes.
        var attempted=current();
        bool rolledBack=false;
        using (var locked=new FileStream(list,FileMode.Open,FileAccess.Read,FileShare.Read)) {
            try { attempted.Apply("install"); }
            catch (IOException) { rolledBack=true; }
        }
        Check(rolledBack && !File.Exists(current().Dll) && !File.Exists(current().Ini) &&
              File.ReadAllBytes(list).SequenceEqual(entries), "edloader failure rolls back committed writes");

        current().Apply("install");
        Check(current().Ready && File.ReadAllBytes(dll).SequenceEqual(loader) &&
              File.ReadAllText(list).Contains("AnotherPlugin.dll\r\nEDPlanetaryFX.dll\r\n"),
              "edloader install retains loader and plugin order");
        Check(current().Apply("install")=="","edloader reinstall is idempotent");
        current().Apply("remove",false);
        Check(File.ReadAllBytes(list).SequenceEqual(entries) && File.ReadAllBytes(dll).SequenceEqual(loader) &&
              !File.Exists(current().Dll),"edloader uninstall restores original list bytes");
        current().Apply("install");
        File.AppendAllText(list,"LaterPlugin.dll\r\n");
        current().Apply("remove",true);
        Check(File.ReadAllText(list).Contains("LaterPlugin.dll") && !File.ReadAllText(list).Contains("EDPlanetaryFX.dll"),
              "edloader uninstall retains later list edits");
        File.AppendAllText(list,"edworld.dll\r\n");
        Check(Rejected(()=>current().Apply("install")),"duplicate edworld plugin conflicts safely");

        var manifestDir=Path.Combine(root,@"Epic\EpicGamesLauncher\Data\Manifests");
        Directory.CreateDirectory(manifestDir);
        var epic=Game(root,"epic");
        File.WriteAllText(Path.Combine(manifestDir,"valid.item"),
            "{\"DisplayName\":\"Elite Dangerous\",\"InstallLocation\":\""+epic.Replace("\\","\\\\")+"\"}");
        File.WriteAllText(Path.Combine(manifestDir,"broken.item"),"{garbled");
        var candidates=new HashSet<string>();
        typeof(Package).GetMethod("EpicLocations",BindingFlags.NonPublic|BindingFlags.Static)
            .Invoke(null,new object[]{candidates,root});
        Check(candidates.Contains(epic),"Epic manifest resolves a custom location alongside malformed manifests");

        Package.Russian=true;
        using (var ru=new SetupWindow())
            Check(ru.Controls.OfType<Button>().Any(b=>b.Text=="Закрыть"),"Russian window builds");
        Package.Russian=false;
        using (var en=new SetupWindow())
            Check(en.Controls.OfType<Button>().Any(b=>b.Text=="Close"),"English window builds");
    }
}
