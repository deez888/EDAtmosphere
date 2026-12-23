using System;
using System.Collections.Generic;
using System.Diagnostics;
using System.Globalization;
using System.IO;
using System.Linq;
using System.Reflection;
using System.Security.Cryptography;
using System.Text;
using System.Text.RegularExpressions;
using Microsoft.Win32;
using System.Web.Script.Serialization;

[assembly: AssemblyTitle("EDPlanetaryFX Setup")]
[assembly: AssemblyProduct("EDPlanetaryFX")]

public static class Package {
    public static bool Russian = CultureInfo.CurrentUICulture.TwoLetterISOLanguageName == "ru";
    public static string T(string ru, string en) { return Russian ? ru : en; }
    public const string Game = "EliteDangerous64.exe";
    public const string Plugin = "EDPlanetaryFX.dll";
    public const string Config = "edworld.ini";
    public static readonly string Version = Utf8Version();
    static string Utf8Version() { return Encoding.ASCII.GetString(Resource("Version")).Trim(); }
    public static readonly UTF8Encoding Utf8 = new UTF8Encoding(false, true);

    public static byte[] Resource(string name) {
        using (var stream = typeof(Package).Assembly.GetManifestResourceStream(name))
        using (var buffer = new MemoryStream()) {
            stream.CopyTo(buffer);
            return buffer.ToArray();
        }
    }
    public static string Hash(byte[] bytes) {
        using (var sha = SHA256.Create())
            return BitConverter.ToString(sha.ComputeHash(bytes)).Replace("-", "").ToLowerInvariant();
    }
    public static readonly byte[] Dll = Resource(Plugin), Ini = Resource(Config);
    public static readonly string Current = Hash(Dll);
    // Exact binaries in the Windows releases. Never classify by "edworld" metadata alone.
    public static bool Known(string hash) {
        return hash == Current || KnownReleases.Contains(hash);
    }

    static readonly HashSet<string> KnownReleases = new HashSet<string>(
        Encoding.ASCII.GetString(Resource("KnownReleases")).Split((char[])null, StringSplitOptions.RemoveEmptyEntries),
        StringComparer.OrdinalIgnoreCase);

    public static bool Odyssey(string folder) {
        return File.Exists(Path.Combine(folder, Game));
    }

    static void EpicLocations(HashSet<string> candidates, string programData) {
        string manifests = Path.Combine(programData, @"Epic\EpicGamesLauncher\Data\Manifests");
        if (!Directory.Exists(manifests)) return;
        try {
            var json = new JavaScriptSerializer {MaxJsonLength=2*1024*1024};
            foreach (string file in Directory.GetFiles(manifests,"*.item")) {
                try {
                    if (new FileInfo(file).Length > json.MaxJsonLength) continue;
                    var item = json.Deserialize<Dictionary<string,object>>(File.ReadAllText(file));
                    object name, location;
                    if (item != null && item.TryGetValue("DisplayName",out name) &&
                        Convert.ToString(name).IndexOf("Elite Dangerous",StringComparison.OrdinalIgnoreCase)>=0 &&
                        item.TryGetValue("InstallLocation",out location) && location is string &&
                        Path.IsPathRooted((string)location)) candidates.Add((string)location);
                } catch (IOException) {} catch (UnauthorizedAccessException) {}
                  catch (ArgumentException) {} catch (InvalidOperationException) {}
            }
        } catch (IOException) {} catch (UnauthorizedAccessException) {}
    }

    static void FrontierLocations(HashSet<string> candidates) {
        foreach (RegistryView view in new[]{RegistryView.Registry64,RegistryView.Registry32})
            foreach (RegistryHive hive in new[]{RegistryHive.LocalMachine,RegistryHive.CurrentUser})
                using (var registry = RegistryKey.OpenBaseKey(hive,view))
                using (var keys = registry.OpenSubKey(@"Software\Microsoft\Windows\CurrentVersion\Uninstall")) {
                    if (keys==null) continue;
                    foreach (string key in keys.GetSubKeyNames())
                        using (var product=keys.OpenSubKey(key)) {
                            if (product==null) continue;
                            string name=product.GetValue("DisplayName") as string;
                            string path=product.GetValue("InstallLocation") as string;
                            if (!String.IsNullOrEmpty(name) && name.IndexOf("Elite Dangerous",StringComparison.OrdinalIgnoreCase)>=0 &&
                                !String.IsNullOrEmpty(path) && Path.IsPathRooted(path)) candidates.Add(path);
                        }
                }
    }

    public static string[] Detect() {
        var roots = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        var candidates = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        string pf = Environment.GetFolderPath(Environment.SpecialFolder.ProgramFilesX86);
        string local = Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData);
        string steam = Registry.GetValue(@"HKEY_CURRENT_USER\Software\Valve\Steam","SteamPath",null) as string;
        roots.Add(Path.Combine(pf,"Steam"));
        if (!String.IsNullOrEmpty(steam)) roots.Add(steam);
        foreach (string dir in roots.ToArray()) {
            string vdf = Path.Combine(dir,@"steamapps\libraryfolders.vdf");
            if (!File.Exists(vdf)) continue;
            try {
                foreach (string line in File.ReadLines(vdf)) {
                    var m = Regex.Match(line, "^\\s*\"path\"\\s*\"([^\"]+)\"",RegexOptions.IgnoreCase);
                    if (m.Success) roots.Add(m.Groups[1].Value.Replace(@"\\",@"\"));
                }
            } catch (IOException) {} catch (UnauthorizedAccessException) {}
        }
        foreach (string dir in roots)
            if (Regex.IsMatch(dir,@"^[A-Za-z]:[\\/]"))
                candidates.Add(Path.Combine(dir,@"steamapps\common\Elite Dangerous"));
        candidates.Add(Path.Combine(local,@"Frontier_Developments\Products"));
        candidates.Add(Path.Combine(pf,@"Frontier\EDLaunch"));
        candidates.Add(Path.Combine(pf,@"Frontier Developments\EDLaunch"));
        candidates.Add(Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),@"Epic Games\EliteDangerous"));
        candidates.Add(AppDomain.CurrentDomain.BaseDirectory);
        EpicLocations(candidates, Environment.GetFolderPath(Environment.SpecialFolder.CommonApplicationData));
        try { FrontierLocations(candidates); } catch (UnauthorizedAccessException) {}
        catch (System.Security.SecurityException) {}
        var found = new HashSet<string>(StringComparer.OrdinalIgnoreCase);
        foreach (var dir in candidates)
            foreach (var tail in new[]{"",@"Products\elite-dangerous-odyssey-64","elite-dangerous-odyssey-64"}) {
                try {
                    string path = Path.GetFullPath(Path.Combine(dir,tail)).TrimEnd('\\');
                    if (Odyssey(path)) found.Add(path);
                } catch (IOException) {} catch (UnauthorizedAccessException) {} catch (ArgumentException) {}
            }
        return found.ToArray();
    }
}

// Install, remove and restore share a fixed destination set. No paths from a
// backup or a plugin list are used as write destinations.
public sealed class Installation {
    public readonly bool Loader;
    public readonly string Dll, Ini, List, Backups, Log;
    public readonly string GameDir;
    readonly string origin;
    readonly byte[] originBytes;
    readonly string profile, data;
    readonly string previous;
    readonly byte[] binary, config, listBytes;
    readonly string entries;
    readonly MatchCollection matches;
    static readonly Regex Entry = new Regex(@"(?im)^[ \t]*EDPlanetaryFX\.dll[ \t]*(?:\r?\n|\z)");
    static string T(string ru,string en) { return Package.T(ru,en); }
    static void Require(bool ok,string reason) { if (!ok) throw new InvalidOperationException(reason); }
    static void Plain(string file) {
        for (string p=file; p!=null; p=Path.GetDirectoryName(p)) {
            if ((File.Exists(p) || Directory.Exists(p)) && (File.GetAttributes(p)&FileAttributes.ReparsePoint)!=0)
                throw new IOException(T("Ссылка в пути. Выберите настоящую папку.","Linked path. Select the physical folder.")+"\n"+p);
        }
    }
    static byte[] Read(string path) {
        Plain(path);
        Require(!Directory.Exists(path),T("Вместо файла найдена папка","Expected a file, found a folder")+"\n"+path);
        if (!File.Exists(path)) return null;
        Require(new FileInfo(path).Length < 64*1024*1024,T("Неожиданный размер файла","Unexpected file size")+"\n"+path);
        return File.ReadAllBytes(path);
    }
    static string Decode(byte[] bytes) {
        return bytes==null ? "" : Package.Utf8.GetString(bytes).TrimStart('\uFEFF');
    }
    public Installation(string game,string user,string appData) {
        Require(!String.IsNullOrWhiteSpace(game) && Path.IsPathRooted(game),T("Выберите папку Odyssey.","Select the Odyssey folder."));
        GameDir=Path.GetFullPath(game).TrimEnd('\\');
        profile=user;
        data=appData;
        Plain(Path.Combine(GameDir,Package.Game));
        Require(Package.Odyssey(GameDir),T("Выберите EliteDangerous64.exe из папки Odyssey.","Choose EliteDangerous64.exe in the Odyssey folder."));
        string proxy=Path.Combine(GameDir,"d3d11.dll");
        Plain(proxy);
        Loader=File.Exists(proxy) && String.Equals(FileVersionInfo.GetVersionInfo(proxy).ProductName,"edloader",StringComparison.OrdinalIgnoreCase);
        string root=Path.Combine(profile,"edloader");
        Dll=Loader ? Path.Combine(root,"plugins",Package.Plugin) : proxy;
        Ini=Loader ? Path.Combine(root,"config",Package.Config) : Path.Combine(GameDir,Package.Config);
        List=Loader ? Path.Combine(root,"edloader.txt") : null;
        Log=Path.Combine(Loader ? Path.Combine(root,"logs") : GameDir,"edworld.log");
        Backups=Path.Combine(data,"EDPlanetaryFX","Backups",Package.Hash(Package.Utf8.GetBytes(Dll.ToUpperInvariant())).Substring(0,20));
        Plain(Backups);
        origin=Path.Combine(Backups,"origin.txt");
        originBytes=Read(origin);
        binary=Read(Dll);
        previous=binary==null ? "" : Package.Hash(binary);
        Require(binary==null || Package.Known(previous),T("Обнаружена другая DLL. Установка остановлена. Файл сохранён.","Unrecognized DLL. Setup stopped and left the file intact.")+"\n"+Dll);
        config=Read(Ini);
        listBytes=Loader ? Read(List) : null;
        entries=Decode(listBytes);
        matches=Entry.Matches(entries);
        if (Loader) {
            var rest=Regex.Replace(Entry.Replace(entries,""),@"(?m)[;#].*$","");
            Require(matches.Count<=1 && !Regex.IsMatch(rest,@"(?i)(edworld(?:_eht)?|EDPlanetaryFX)\.dll"),
                T("Конфликт edworld или дубликат EDPlanetaryFX. Проверьте список.","Conflicting edworld or duplicate EDPlanetaryFX entry. Check the list.")+"\n"+List);
        }
    }
    public bool Present {get {return binary!=null;}}
    bool HasChain {get {return Loader && Regex.IsMatch(Decode(config),@"(?im)^[ \t]*next[ \t]*=[ \t]*[^;#\s]");}}
    public bool Ready {get {return previous==Package.Current && config!=null && (!Loader || (matches.Count==1 && !HasChain));}}
    public string Mode {get {return Loader ? "edloader" : T("Без загрузчика","Standalone");}}
    public string RestoreFile {
        get {
            if (!Directory.Exists(Backups)) return null;
            foreach (var dir in Directory.GetDirectories(Backups).OrderByDescending(x=>x)) {
                string saved=Path.Combine(dir,Path.GetFileName(Dll));
                if (!File.Exists(saved)) continue;
                var hash=Package.Hash(Read(saved));
                if (Package.Known(hash) && hash!=previous) return saved;
            }
            return null;
        }
    }
    static bool Same(byte[] a,byte[] b) {return a==b || (a!=null && b!=null && a.SequenceEqual(b));}
    static void Write(string path,byte[] before,byte[] after) {
        Require(Same(Read(path),before),T("Файл изменился. Откройте установщик заново.","File changed. Reopen Setup.")+"\n"+path);
        if (after==null) {File.Delete(path); return;}
        Directory.CreateDirectory(Path.GetDirectoryName(path));
        string temp=path+"."+Guid.NewGuid().ToString("N")+".tmp";
        try {
            File.WriteAllBytes(temp,after);
            if (before==null) File.Move(temp,path);
            else File.Replace(temp,path,null);
        } finally { if (File.Exists(temp)) File.Delete(temp); }
    }

    public string Apply(string action, bool keepConfig = true) {
        Require(action=="install" || action=="remove" || action=="restore","Invalid action");
        foreach (var proc in Process.GetProcessesByName("EliteDangerous64"))
            using (proc) {
                try {
                    Require(!String.Equals(proc.MainModule.FileName,Path.Combine(GameDir,Package.Game),StringComparison.OrdinalIgnoreCase),
                        T("Закройте игру и повторите.","Close Odyssey and try again."));
                } catch (System.ComponentModel.Win32Exception) {
                    throw new InvalidOperationException(T("Закройте запущенную Elite Dangerous.","Close the running Elite Dangerous."));
                }
            }
        var fresh=new Installation(GameDir,profile,data);
        Require(Loader==fresh.Loader && Same(binary,fresh.binary) && Same(listBytes,fresh.listBytes) && Same(config,fresh.config) && Same(originBytes,fresh.originBytes),
            T("Файлы изменились. Откройте установщик заново.","Files changed. Reopen Setup."));
        bool remove=action=="remove";
        if (!remove && Loader) {
            Require(!HasChain,
                 T("Очистите next в edworld.ini для edloader.","Clear next in edworld.ini for edloader."));
        }
        byte[] wanted=remove ? null : Package.Dll;
        byte[] originalList=null;
        string registeredHash=null;
        if (remove && originBytes!=null) {
            var state=Decode(originBytes).Split('\n');
            Require(state.Length==4 && Regex.IsMatch(state[0],@"^\d{8}-\d{6}-\d{7}-[0-9a-f]{32}$"),
                    T("Не удалось прочитать данные отката.","Could not read uninstall backup metadata."));
            string baseline=Path.Combine(Backups,state[0]);
            wanted=Read(Path.Combine(baseline,Path.GetFileName(Dll)));
            Require(wanted==null ? state[1]=="" : Package.Known(Package.Hash(wanted)) && Package.Hash(wanted)==state[1],
                    T("Исходная DLL в резервной копии не прошла проверку.","The original DLL backup failed verification."));
            if (Loader) originalList=Read(Path.Combine(baseline,Path.GetFileName(List)));
            Require(originalList==null ? state[3]=="" : Package.Hash(originalList)==state[3],
                    T("Копия списка edloader не прошла проверку.","The edloader list backup failed verification."));
            registeredHash=state[2];
        }
        if (action=="restore") {
            string saved=RestoreFile;
            Require(saved!=null,T("Нет предыдущей версии.","No earlier version."));
            wanted=Read(saved);
            Require(Package.Known(Package.Hash(wanted)),"Backup mismatch");
        }
        // Keep customized settings across upgrades and removals.
        var changes=new List<Tuple<string,byte[],byte[]>>();
        Action<string,byte[],byte[]> change=(path,old,value)=>{
            if (!Same(old,value)) changes.Add(Tuple.Create(path,old,value));
        };
        change(Dll,binary,wanted);
        if (!remove && config==null) change(Ini,null,Package.Ini);
        if (remove && !keepConfig && wanted==null) change(Ini,config,null);
        byte[] wantedList=listBytes;
        if (Loader && remove && listBytes!=null && Package.Hash(listBytes)==registeredHash) {
            wantedList=originalList;
            change(List,listBytes,wantedList);
        } else if (Loader && (remove ? matches.Count==1 && wanted==null : matches.Count==0)) {
            string next=remove ? Entry.Replace(entries,"") :
                entries+(entries.Length>0 && !entries.EndsWith("\n") ? "\r\n":"")+Package.Plugin+"\r\n";
            bool bom=listBytes!=null && listBytes.Take(3).SequenceEqual(Encoding.UTF8.GetPreamble());
            wantedList=Package.Utf8.GetBytes((bom ? "\uFEFF":"")+next);
            change(List,listBytes,wantedList);
        }
        if (changes.Count==0 && (!remove || originBytes==null)) return "";
        string backup=Path.Combine(Backups,DateTime.UtcNow.ToString("yyyyMMdd-HHmmss-fffffff")+ "-"+Guid.NewGuid().ToString("N"));
        if (remove) change(origin,originBytes,null);
        else if (action=="install" && originBytes==null) {
            string marker=Path.GetFileName(backup)+"\n"+previous+"\n"+(wantedList==null ? "" : Package.Hash(wantedList))+"\n"+(listBytes==null ? "" : Package.Hash(listBytes));
            change(origin,null,Package.Utf8.GetBytes(marker));
        }
        Plain(backup);
        Directory.CreateDirectory(backup);
        foreach (var path in new[]{Dll,Ini,List,origin}) {
            if (path==null) continue;
            var bytes=Read(path);
            if (bytes!=null) File.WriteAllBytes(Path.Combine(backup,Path.GetFileName(path)),bytes);
        }
        int done=0;
        try {
            foreach (var c in changes) {
                Write(c.Item1,c.Item2,c.Item3);
                ++done;
                Require(Same(Read(c.Item1),c.Item3),"Verification failed: "+c.Item1);
            }
            var check=new Installation(GameDir,profile,data);
            Require(Same(wanted,check.binary) && (remove || check.config!=null) &&
                    (!Loader || Same(wantedList,check.listBytes)),"Verification failed");
        } catch {
            bool restored=true;
            while (done>0) {
                var c=changes[--done];
                try {Write(c.Item1,c.Item3,c.Item2);} catch {restored=false;}
            }
            if (!restored) throw new IOException(T("Неполный откат. Резервная копия","Rollback incomplete. Backup")+"\n"+backup);
            throw;
        }
        return backup;
    }
}
