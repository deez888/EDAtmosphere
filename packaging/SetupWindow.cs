using System;
using System.Drawing;
using System.IO;
using System.Diagnostics;
using System.Security.Principal;
using System.Windows.Forms;

public sealed class SetupWindow : Form {
    readonly Color ink=Color.FromArgb(18,20,24), frost=Color.FromArgb(180,185,194),
                   accent=Color.FromArgb(255,176,77), panel=Color.FromArgb(41,44,51);
    readonly ComboBox folder=new ComboBox();
    readonly Label summary=new Label();
    readonly Button main, restore, remove;
    Installation current;
    static string T(string ru,string en) {return Package.T(ru,en);}
    void Place(Control c,int x,int y,int w,int h) {
        c.SetBounds(x,y,w,h);
        Controls.Add(c);
    }
    void Caption(string value,int y,int size,Color color) {
        var label=new Label {Text=value,Font=new Font("Segoe UI",size,FontStyle.Bold),
                             ForeColor=color,UseMnemonic=false};
        Place(label,28,y,575,size*2+10);
    }
    Button ActionButton(string value,int x,int y,int w,Action action) {
        var b=new Button {Text=value,FlatStyle=FlatStyle.Flat,BackColor=panel,Cursor=Cursors.Hand};
        b.FlatAppearance.BorderSize=0;
        b.Click+=(sender,e)=>action();
        Place(b,x,y,w,42);
        return b;
    }
    public SetupWindow() {
        Text="EDPlanetaryFX · "+Package.Version;
        Icon=Icon.ExtractAssociatedIcon(Application.ExecutablePath);
        Font=new Font("Segoe UI",10);
        AutoScaleDimensions=new SizeF(96,96);
        AutoScaleMode=AutoScaleMode.Dpi;
        ClientSize=new Size(636,420);
        BackColor=ink;
        ForeColor=Color.White;
        FormBorderStyle=FormBorderStyle.FixedSingle;
        StartPosition=FormStartPosition.CenterScreen;
        MaximizeBox=false;
        Caption("ELITE DANGEROUS  /  ODYSSEY",22,10,accent);
        Caption("EDPlanetaryFX",48,24,ForeColor);
        Caption(T("Папка игры","Game folder"),120,10,frost);
        folder.BackColor=panel;
        folder.ForeColor=ForeColor;
        folder.FlatStyle=FlatStyle.Flat;
        folder.DropDownWidth=760;
        Place(folder,30,156,450,30);
        ActionButton(T("Обзор…","Browse…"),492,148,114,Browse);
        summary.UseMnemonic=false;
        summary.ForeColor=frost;
        Place(summary,28,207,578,84);
        main=ActionButton("",30,300,234,()=>Run("install"));
        main.Font=new Font(Font,FontStyle.Bold);
        main.BackColor=accent;
        main.ForeColor=ink;
        restore=ActionButton(T("Вернуть версию","Restore version"),276,300,171,()=>Run("restore"));
        remove=ActionButton(T("Удалить","Uninstall"),459,300,147,()=>Run("remove"));
        var credits=ActionButton(T("Лицензии","Licenses"),30,360,122,Credits);
        credits.BackColor=ink;
        credits.ForeColor=frost;
        var lang=ActionButton(T("English","Русский"),502,360,104,()=>{
            Package.Russian=!Package.Russian;
            DialogResult=DialogResult.Retry;
        });
        var close=ActionButton(T("Закрыть","Close"),388,360,104,Close);
        close.BackColor=ink;
        close.ForeColor=frost;
        lang.BackColor=ink;
        lang.ForeColor=frost;
        folder.TextChanged+=(sender,e)=>RefreshMode();
        try {folder.Items.AddRange(Package.Detect());}
        catch (Exception) { /* Manual choice remains available. */ }
        if (folder.Items.Count==1) folder.SelectedIndex=0;
        RefreshMode();
    }
    void Credits() {
        using (var f=new Form {Text="EDPlanetaryFX  /  Licenses",Size=new Size(740,540),StartPosition=FormStartPosition.CenterParent}) {
            f.Controls.Add(new TextBox {Dock=DockStyle.Fill,Multiline=true,ReadOnly=true,ScrollBars=ScrollBars.Vertical,
                Text=Package.Utf8.GetString(Package.Resource("Credits")).Replace("\r\n","\n").Replace("\n","\r\n")});
            f.ShowDialog(this);
        }
    }
    void Browse() {
        using (var file=new OpenFileDialog {Filter="Elite Dangerous Odyssey|EliteDangerous64.exe",Title=T("Выберите EliteDangerous64.exe","Choose EliteDangerous64.exe"),RestoreDirectory=true}) {
            if (file.ShowDialog(this)==DialogResult.OK) folder.Text=Path.GetDirectoryName(file.FileName);
        }
    }
    void RefreshMode() {
        current=null;
        main.Enabled=restore.Enabled=remove.Enabled=false;
        main.Text=T("Установить","Install");
        summary.ForeColor=frost;
        if (String.IsNullOrWhiteSpace(folder.Text)) {
            summary.Text=T("Выберите папку из списка или нажмите «Обзор» и укажите EliteDangerous64.exe в папке Odyssey.",
                           "Choose a folder from the list or browse to EliteDangerous64.exe in your Odyssey folder.");
            return;
        }
        try {
            string path=folder.Text.Trim().Trim('"');
            if (Path.GetFileName(path).Equals(Package.Game,StringComparison.OrdinalIgnoreCase)) path=Path.GetDirectoryName(path);
            current=new Installation(path,Environment.GetFolderPath(Environment.SpecialFolder.UserProfile),
                Environment.GetFolderPath(Environment.SpecialFolder.LocalApplicationData));
            main.Text=current.Ready ? T("Переустановить","Reinstall") : current.Present ? T("Обновить","Update") : T("Установить","Install");
            summary.Text=current.Mode+"   /   "+(current.Loader ?
                T("Загрузчик останется на месте. Мод подключится в вашем профиле.","Your loader stays in place. Setup uses your edloader profile.") :
                T("Мод загружается через d3d11.dll рядом с игрой.","The game loads the mod through d3d11.dll in this folder."))+
                "\n\n"+(current.Ready ? T("Файлы проверены. Можно запускать Odyssey.","Files verified. You can start Odyssey.") :
                                         T("Закройте игру. Существующие настройки сохранятся.","Close the game. Existing settings will be kept."));
            restore.Enabled=current.RestoreFile!=null;
            remove.Enabled=current.Present;
            main.Enabled=true;
        } catch (Exception ex) {summary.ForeColor=accent;summary.Text=ex.Message;}
    }
    bool OfferElevation(UnauthorizedAccessException error) {
        if (current.Loader || new WindowsPrincipal(WindowsIdentity.GetCurrent()).IsInRole(WindowsBuiltInRole.Administrator))
            return false;
        if (MessageBox.Show(this,T("Для записи в папку игры нужны права администратора. Перезапустить установщик?",
                                   "The game folder requires administrator access. Restart Setup as administrator?"),
                            Text,MessageBoxButtons.YesNo,MessageBoxIcon.Question)!=DialogResult.Yes) return true;
        try {
            var args="--folder \""+current.GameDir+"\" "+(Package.Russian ? "ru" : "en")+" "+WindowsIdentity.GetCurrent().User.Value;
            Process.Start(new ProcessStartInfo(Application.ExecutablePath,args) {UseShellExecute=true,Verb="runas"});
            Close();
        } catch (System.ComponentModel.Win32Exception ex) {
            MessageBox.Show(this,ex.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Warning);
        }
        return true;
    }
    void Run(string action) {
        if (current==null) return;
        bool keep=true;
        if (action=="remove") {
            var choice=MessageBox.Show(this,T("Сохранить настройки при удалении? Выберите «Нет», чтобы оставить их только в резервной копии.",
                                                  "Keep settings after uninstalling? Choose No to retain them only in the backup."),
                                       Text,MessageBoxButtons.YesNoCancel,MessageBoxIcon.Question);
            if (choice==DialogResult.Cancel) return;
            keep=choice==DialogResult.Yes;
        } else {
            string message=action=="restore" ? T("Вернуть последнюю сохранённую DLL?","Restore the last backed-up DLL?") :
                current.Ready ? T("Проверить и переустановить EDPlanetaryFX?","Verify and reinstall EDPlanetaryFX?") :
                current.Present ? T("Обновить EDPlanetaryFX?","Update EDPlanetaryFX?") : T("Установить EDPlanetaryFX?","Install EDPlanetaryFX?");
            if (MessageBox.Show(this,message+"\\n\\n"+current.Dll,Text,MessageBoxButtons.OKCancel,MessageBoxIcon.Question)!=DialogResult.OK) return;
        }
        try {
            string backup=current.Apply(action,keep);
            string result=action=="remove" ? T("Удаление завершено. Предыдущая версия восстановлена, если она была сохранена.",
                "Uninstall complete. An original version was restored if one had been backed up.") :
                T("Файлы проверены. Можно запускать Odyssey.","Files verified. You can start Odyssey.");
            if (backup.Length>0) result+="\n\n"+T("Резервная копия","Backup")+"\n"+backup;
            MessageBox.Show(this,result,Text,MessageBoxButtons.OK,MessageBoxIcon.Information);
        } catch (UnauthorizedAccessException ex) {
            if (!OfferElevation(ex)) MessageBox.Show(this,ex.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Warning);
        } catch (Exception ex) {
            MessageBox.Show(this,ex.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Warning);
        }
        RefreshMode();
    }
    [STAThread]
    static void Main(string[] args) {
        Application.EnableVisualStyles();
        Application.SetCompatibleTextRenderingDefault(false);
        string selected=null;
        if (args.Length==4 && args[0]=="--folder") {
            Package.Russian=args[2]=="ru";
            if (WindowsIdentity.GetCurrent().User.Value!=args[3]) {
                MessageBox.Show(T("Подтвердите повышение прав под той же учётной записью Windows.",
                                  "Elevate using the same Windows account."),"EDPlanetaryFX");
                return;
            }
            selected=args[1];
        }
        while (true) {
            using (var window=new SetupWindow()) {
                if (selected!=null) window.folder.Text=selected;
                if (window.ShowDialog()!=DialogResult.Retry) return;
                selected=window.folder.Text;
            }
        }
    }
}
