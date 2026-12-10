namespace NodokaWhql;

// 2 本（x64/ARM64）の違いは、すべてこの表で表す。ほかのコードに CPU の分岐を書かない。
// ソースは両方とも d2\ にある（d2.arm64 は d2\ を参照するだけ）。bat・vcxproj・DVL は CPU ごとのプロジェクトのフォルダに置く。
internal sealed record BuildTarget(
    string Arch,         // "x64" | "arm64"
    string ProjectDir,   // リポジトリ直下からの、vcxproj と bat があるフォルダ
    string BuildBat,     // ProjectDir 直下の bat
    string DbFolder,     // E:\codeql-home 直下
    string SarifName,    // E:\codeql-home 直下の SARIF
    string HlkArchDir)   // HLK 版フォルダ内の CPU ごとのフォルダ
{
    public const string SourceDir = "d2";   // CodeQL の source-root（リポジトリ直下からの相対）
    public string Label => Arch;

    public static readonly BuildTarget[] All =
    {
        new("x64",   "d2",       "build_codeql_x64.bat",   "databases-nodokad2-x64",   "nodokad2-x64.sarif",   "x64"),
        new("arm64", "d2.arm64", "build_codeql_arm64.bat", "databases-nodokad2-arm64", "nodokad2-arm64.sarif", "ARM64"),
    };
}
