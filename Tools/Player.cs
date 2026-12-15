using System;
using System.Diagnostics;
using System.IO;
using System.IO.Compression;
using System.Reflection;
using System.Windows.Forms;

[assembly: AssemblyTitle("Still Awake")]
[assembly: AssemblyProduct("Still Awake")]

internal static class Player
{
    // Preserve Unreal's raw -Key="path with spaces" syntax after the executable name.
    static string GetArguments()
    {
        string line = Environment.CommandLine.TrimStart();
        int end = line[0] == '"' ? line.IndexOf('"', 1) + 1 : line.IndexOfAny(new[] { ' ', '\t' });
        return end > 0 ? line.Substring(end) : "";
    }

    static int Main(string[] args)
    {
        try
        {
            return RunGame();
        }
        catch (Exception error)
        {
            string message = "Still Awake could not start.\n" + error.Message;
            Console.Error.WriteLine(message);
            if (!Array.Exists(args, a => a.Equals("-unattended", StringComparison.OrdinalIgnoreCase)))
                MessageBox.Show(message, "Still Awake", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return 1;
        }
    }

    static int RunGame()
    {
        string folder = Path.Combine(Path.GetTempPath(), "StillAwake-" + Guid.NewGuid().ToString("N"));
        Directory.CreateDirectory(folder);
        try
        {
            using (var data = Assembly.GetExecutingAssembly().GetManifestResourceStream("Player.zip"))
            using (var archive = new ZipArchive(data, ZipArchiveMode.Read))
                archive.ExtractToDirectory(folder);

            var start = new ProcessStartInfo(Path.Combine(folder, "StillAwake.exe"), "-SaveToUserDir" + GetArguments())
            {
                WorkingDirectory = folder,
                UseShellExecute = false
            };
            using (var game = Process.Start(start))
            {
                game.WaitForExit();
                return game.ExitCode;
            }
        }
        finally
        {
            Directory.Delete(folder, true);
        }
    }
}
