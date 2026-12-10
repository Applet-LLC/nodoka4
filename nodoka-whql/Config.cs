using System.Text.Json;

namespace NodokaWhql;

// 設定。パスは nodoka-whql.json で変えられる（無ければ既定値）。RepoDir が空なら、nodoka.sln のあるフォルダを探す。
internal sealed class Config
{
    public string CodeQlHome { get; set; } = @"E:\codeql-home";
    public string CodeQlCmd { get; set; } = @"E:\codeql-home\codeql-2.20.1\codeql.cmd";
    public string CodeQlVersion { get; set; } = "2.20.1";
    public string QuerySuite { get; set; } = "microsoft/windows-drivers@1.8.0:windows-driver-suites/mustrun.qls";
    public string BuildEnvCmd { get; set; } = @"K:\BuildEnv\SetupBuildEnv.cmd";
    public string DvlExe { get; set; } = @"C:\Program Files (x86)\Windows Kits\10\Tools\dvl\dvl.exe";
    public string RepoDir { get; set; } = "";
    public string DriverName { get; set; } = "nodokad2";

    // ソース（CodeQL の source-root）。x64/ARM64 共通。
    public string SourceDir => Path.Combine(RepoDir, BuildTarget.SourceDir);
    // vcxproj と bat があるフォルダ。DVL.XML と SARIF の受け渡しもここ。
    public string ProjectDir(BuildTarget t) => Path.Combine(RepoDir, t.ProjectDir);

    public static Config Load()
    {
        var cfg = new Config();
        var path = Path.Combine(AppContext.BaseDirectory, "nodoka-whql.json");
        if (File.Exists(path))
            cfg = JsonSerializer.Deserialize<Config>(File.ReadAllText(path)) ?? cfg;
        if (string.IsNullOrWhiteSpace(cfg.RepoDir))
            cfg.RepoDir = FindRepoDir() ?? "";
        return cfg;
    }

    // 実行ファイルの場所から上に辿り、nodoka.sln のあるフォルダを返す。
    private static string? FindRepoDir()
    {
        for (var d = new DirectoryInfo(AppContext.BaseDirectory); d != null; d = d.Parent)
            if (File.Exists(Path.Combine(d.FullName, "nodoka.sln")))
                return d.FullName;
        return null;
    }
}
