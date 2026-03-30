using System.Diagnostics;
using System.Text;

namespace KugouDecryptor.UI;

public partial class Form1 : Form
{
    private static readonly string[] SupportedExtensions = [".kgm", ".kgma", ".kgg"];
    private readonly HashSet<string> selectedFiles = new(StringComparer.OrdinalIgnoreCase);
    private bool isRunning;

    public Form1()
    {
        InitializeComponent();
        InitializeUiState();
        WireUpEvents();
    }

    private void InitializeUiState()
    {
        outputFolderTextBox.Text = Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),
            "KugouDecryptOutput");

        kggDbPathTextBox.Text = GetDefaultKggDatabasePath();
        UpdateUiState(running: false);
    }

    private void WireUpEvents()
    {
        addFilesButton.Click += (_, _) => AddFilesFromDialog();
        removeSelectedButton.Click += (_, _) => RemoveSelectedFiles();
        clearListButton.Click += (_, _) => ClearFiles();
        browseOutputFolderButton.Click += (_, _) => BrowseOutputFolder();
        browseKggDbButton.Click += (_, _) => BrowseKggDatabase();
        autoDetectDbButton.Click += (_, _) => AutoDetectKggDatabase();
        startDecryptButton.Click += async (_, _) => await StartDecryptAsync();
        openOutputFolderButton.Click += (_, _) => OpenOutputFolder();

        DragEnter += HandleDragEnter;
        DragDrop += HandleDragDrop;
        encryptedFilesListBox.DragEnter += HandleDragEnter;
        encryptedFilesListBox.DragDrop += HandleDragDrop;
    }

    private static string GetDefaultKggDatabasePath()
    {
        return Path.Combine(
            Environment.GetFolderPath(Environment.SpecialFolder.ApplicationData),
            "KuGou8",
            "KGMusicV3.db");
    }

    private static bool IsSupportedFile(string path)
    {
        if (!File.Exists(path))
        {
            return false;
        }

        string ext = Path.GetExtension(path);
        return SupportedExtensions.Contains(ext, StringComparer.OrdinalIgnoreCase);
    }

    private static bool IsKggFile(string path)
    {
        return string.Equals(Path.GetExtension(path), ".kgg", StringComparison.OrdinalIgnoreCase);
    }

    private void AddFilesFromDialog()
    {
        using OpenFileDialog dialog = new()
        {
            Multiselect = true,
            CheckFileExists = true,
            Title = "选择酷狗加密文件",
            Filter = "Kugou Encrypted Files (*.kgm;*.kgma;*.kgg)|*.kgm;*.kgma;*.kgg|All files (*.*)|*.*"
        };

        if (dialog.ShowDialog(this) != DialogResult.OK)
        {
            return;
        }

        AddFiles(dialog.FileNames);
    }

    private void AddFiles(IEnumerable<string> paths)
    {
        int added = 0;
        foreach (string rawPath in paths)
        {
            string fullPath = Path.GetFullPath(rawPath);
            if (!IsSupportedFile(fullPath))
            {
                continue;
            }
            if (selectedFiles.Add(fullPath))
            {
                encryptedFilesListBox.Items.Add(fullPath);
                added++;
            }
        }

        if (added > 0)
        {
            Log($"已添加 {added} 个文件。当前总数: {selectedFiles.Count}");
        }
        else
        {
            Log("未添加新文件（可能是重复项或格式不支持）。");
        }
    }

    private void RemoveSelectedFiles()
    {
        List<string> toRemove = encryptedFilesListBox.SelectedItems.Cast<string>().ToList();
        if (toRemove.Count == 0)
        {
            return;
        }

        foreach (string path in toRemove)
        {
            selectedFiles.Remove(path);
            encryptedFilesListBox.Items.Remove(path);
        }

        Log($"已移除 {toRemove.Count} 个文件。");
    }

    private void ClearFiles()
    {
        selectedFiles.Clear();
        encryptedFilesListBox.Items.Clear();
        Log("文件列表已清空。");
    }

    private void BrowseOutputFolder()
    {
        using FolderBrowserDialog dialog = new()
        {
            Description = "选择解密输出目录",
            ShowNewFolderButton = true
        };

        if (!string.IsNullOrWhiteSpace(outputFolderTextBox.Text) && Directory.Exists(outputFolderTextBox.Text))
        {
            dialog.SelectedPath = outputFolderTextBox.Text;
        }

        if (dialog.ShowDialog(this) == DialogResult.OK)
        {
            outputFolderTextBox.Text = dialog.SelectedPath;
        }
    }

    private void BrowseKggDatabase()
    {
        using OpenFileDialog dialog = new()
        {
            Title = "选择 KGMusicV3.db",
            CheckFileExists = true,
            Filter = "SQLite Database (*.db)|*.db|All files (*.*)|*.*"
        };

        if (dialog.ShowDialog(this) == DialogResult.OK)
        {
            kggDbPathTextBox.Text = dialog.FileName;
        }
    }

    private void AutoDetectKggDatabase()
    {
        kggDbPathTextBox.Text = GetDefaultKggDatabasePath();
        Log($"已自动填充数据库路径: {kggDbPathTextBox.Text}");
    }

    private async Task StartDecryptAsync()
    {
        if (isRunning)
        {
            return;
        }

        if (selectedFiles.Count == 0)
        {
            MessageBox.Show(this, "请先添加至少一个 .kgm/.kgma/.kgg 文件。", "提示", MessageBoxButtons.OK, MessageBoxIcon.Information);
            return;
        }

        string backendPath = ResolveBackendPath();
        if (!File.Exists(backendPath))
        {
            MessageBox.Show(
                this,
                $"未找到解密核心程序:\n{backendPath}\n\n请确保安装目录内包含 kugou_decrypt_cli.exe。",
                "缺少核心程序",
                MessageBoxButtons.OK,
                MessageBoxIcon.Error);
            return;
        }

        string outputFolder = outputFolderTextBox.Text.Trim();
        if (string.IsNullOrWhiteSpace(outputFolder))
        {
            outputFolder = Path.Combine(
                Environment.GetFolderPath(Environment.SpecialFolder.DesktopDirectory),
                "KugouDecryptOutput");
            outputFolderTextBox.Text = outputFolder;
        }

        try
        {
            Directory.CreateDirectory(outputFolder);
        }
        catch (Exception ex)
        {
            MessageBox.Show(this, $"输出目录创建失败:\n{ex.Message}", "错误", MessageBoxButtons.OK, MessageBoxIcon.Error);
            return;
        }

        string dbPath = kggDbPathTextBox.Text.Trim();
        if (string.IsNullOrWhiteSpace(dbPath))
        {
            dbPath = GetDefaultKggDatabasePath();
            kggDbPathTextBox.Text = dbPath;
        }

        if (selectedFiles.Any(IsKggFile) && !File.Exists(dbPath))
        {
            DialogResult choice = MessageBox.Show(
                this,
                $"检测到 .kgg 文件，但数据库不存在:\n{dbPath}\n\n继续执行会导致 .kgg 解密失败，是否继续？",
                "数据库路径不存在",
                MessageBoxButtons.YesNo,
                MessageBoxIcon.Warning);
            if (choice == DialogResult.No)
            {
                return;
            }
        }

        isRunning = true;
        UpdateUiState(running: true);
        progressBar.Minimum = 0;
        progressBar.Maximum = selectedFiles.Count;
        progressBar.Value = 0;

        int successCount = 0;
        int failCount = 0;
        List<string> files = selectedFiles.ToList();

        try
        {
            for (int i = 0; i < files.Count; i++)
            {
                string inputPath = files[i];
                statusLabel.Text = $"处理中 ({i + 1}/{files.Count}): {Path.GetFileName(inputPath)}";

                bool success = await DecryptOneFileAsync(
                    backendPath,
                    inputPath,
                    dbPath,
                    outputFolder,
                    i + 1,
                    files.Count);

                if (success)
                {
                    successCount++;
                }
                else
                {
                    failCount++;
                }

                progressBar.Value = i + 1;
            }
        }
        finally
        {
            isRunning = false;
            UpdateUiState(running: false);
        }

        statusLabel.Text = $"完成: 成功 {successCount}, 失败 {failCount}";
        Log($"全部完成: 成功 {successCount}, 失败 {failCount}");

        MessageBox.Show(
            this,
            $"处理完成。\n成功: {successCount}\n失败: {failCount}",
            "完成",
            MessageBoxButtons.OK,
            MessageBoxIcon.Information);
    }

    private async Task<bool> DecryptOneFileAsync(
        string backendPath,
        string inputPath,
        string dbPath,
        string outputFolder,
        int index,
        int total)
    {
        Dictionary<string, DateTime> beforeSnapshot = SnapshotOutputCandidates(inputPath);
        DateTime startTimeUtc = DateTime.UtcNow;

        ProcessStartInfo psi = new()
        {
            FileName = backendPath,
            WorkingDirectory = Path.GetDirectoryName(inputPath) ?? Environment.CurrentDirectory,
            UseShellExecute = false,
            RedirectStandardOutput = true,
            RedirectStandardError = true,
            CreateNoWindow = true,
            StandardOutputEncoding = Encoding.UTF8,
            StandardErrorEncoding = Encoding.UTF8
        };
        psi.ArgumentList.Add(inputPath);
        if (IsKggFile(inputPath))
        {
            psi.ArgumentList.Add(dbPath);
        }

        using Process process = new() { StartInfo = psi };
        Log($"[{index}/{total}] 开始解密: {inputPath}");

        process.Start();
        string stdout = await process.StandardOutput.ReadToEndAsync();
        string stderr = await process.StandardError.ReadToEndAsync();
        await process.WaitForExitAsync();

        if (process.ExitCode != 0)
        {
            Log($"[{index}/{total}] 失败，退出码 {process.ExitCode}");
            if (!string.IsNullOrWhiteSpace(stdout))
            {
                Log(CleanOutput(stdout));
            }
            if (!string.IsNullOrWhiteSpace(stderr))
            {
                Log(CleanOutput(stderr));
            }
            return false;
        }

        string? producedFile = FindProducedFile(inputPath, beforeSnapshot, startTimeUtc);
        if (producedFile is null)
        {
            Log($"[{index}/{total}] 成功返回，但未识别输出文件。");
            if (!string.IsNullOrWhiteSpace(stdout))
            {
                Log(CleanOutput(stdout));
            }
            return false;
        }

        try
        {
            string copiedPath = CopyToOutputFolder(producedFile, outputFolder);
            Log($"[{index}/{total}] 成功: {copiedPath}");
            return true;
        }
        catch (Exception ex)
        {
            Log($"[{index}/{total}] 复制输出文件失败: {ex.Message}");
            return false;
        }
    }

    private static string ResolveBackendPath()
    {
        string baseDir = AppContext.BaseDirectory;
        string[] candidates =
        [
            Path.Combine(baseDir, "kugou_decrypt_cli.exe"),
            Path.Combine(baseDir, "kugoutest.exe"),
            Path.GetFullPath(Path.Combine(baseDir, "..", "..", "..", "..", "x64", "Release", "kugoutest.exe"))
        ];

        return candidates.FirstOrDefault(File.Exists) ?? candidates[0];
    }

    private static Dictionary<string, DateTime> SnapshotOutputCandidates(string inputPath)
    {
        Dictionary<string, DateTime> snapshot = new(StringComparer.OrdinalIgnoreCase);
        foreach (string candidate in GetOutputCandidates(inputPath))
        {
            if (!File.Exists(candidate))
            {
                continue;
            }

            snapshot[candidate] = File.GetLastWriteTimeUtc(candidate);
        }
        return snapshot;
    }

    private static string? FindProducedFile(string inputPath, Dictionary<string, DateTime> beforeSnapshot, DateTime startTimeUtc)
    {
        string? bestPath = null;
        DateTime bestTime = DateTime.MinValue;

        foreach (string candidate in GetOutputCandidates(inputPath))
        {
            if (!File.Exists(candidate))
            {
                continue;
            }

            DateTime writeTime = File.GetLastWriteTimeUtc(candidate);
            bool isUpdated = !beforeSnapshot.TryGetValue(candidate, out DateTime beforeTime) || writeTime > beforeTime;
            bool closeToStart = writeTime >= startTimeUtc.AddSeconds(-2);
            if (!(isUpdated || closeToStart))
            {
                continue;
            }

            if (writeTime > bestTime)
            {
                bestPath = candidate;
                bestTime = writeTime;
            }
        }

        if (bestPath is not null)
        {
            return bestPath;
        }

        // Fallback: return the newest candidate if timing signals are unavailable.
        foreach (string candidate in GetOutputCandidates(inputPath))
        {
            if (!File.Exists(candidate))
            {
                continue;
            }

            DateTime writeTime = File.GetLastWriteTimeUtc(candidate);
            if (writeTime > bestTime)
            {
                bestPath = candidate;
                bestTime = writeTime;
            }
        }

        return bestPath;
    }

    private static IEnumerable<string> GetOutputCandidates(string inputPath)
    {
        string? directory = Path.GetDirectoryName(inputPath);
        if (string.IsNullOrWhiteSpace(directory))
        {
            yield break;
        }

        string baseName = Path.GetFileNameWithoutExtension(inputPath);
        yield return Path.Combine(directory, baseName + ".mp3");
        yield return Path.Combine(directory, baseName + ".flac");
        yield return Path.Combine(directory, baseName + ".ogg");
        yield return Path.Combine(directory, baseName + ".bin");
    }

    private static string CopyToOutputFolder(string sourcePath, string outputFolder)
    {
        if (!File.Exists(sourcePath))
        {
            throw new FileNotFoundException("source file missing", sourcePath);
        }

        Directory.CreateDirectory(outputFolder);
        string destinationPath = Path.Combine(outputFolder, Path.GetFileName(sourcePath));
        string fullSource = Path.GetFullPath(sourcePath);
        string fullDestination = Path.GetFullPath(destinationPath);

        if (string.Equals(fullSource, fullDestination, StringComparison.OrdinalIgnoreCase))
        {
            return sourcePath;
        }

        destinationPath = GetUniqueDestinationPath(destinationPath);
        File.Copy(sourcePath, destinationPath, overwrite: false);
        return destinationPath;
    }

    private static string GetUniqueDestinationPath(string path)
    {
        if (!File.Exists(path))
        {
            return path;
        }

        string directory = Path.GetDirectoryName(path) ?? "";
        string fileName = Path.GetFileNameWithoutExtension(path);
        string extension = Path.GetExtension(path);

        for (int i = 1; i < 10000; i++)
        {
            string candidate = Path.Combine(directory, $"{fileName} ({i}){extension}");
            if (!File.Exists(candidate))
            {
                return candidate;
            }
        }

        throw new IOException($"cannot generate unique path for {path}");
    }

    private void OpenOutputFolder()
    {
        string outputFolder = outputFolderTextBox.Text.Trim();
        if (string.IsNullOrWhiteSpace(outputFolder))
        {
            return;
        }

        try
        {
            Directory.CreateDirectory(outputFolder);
            Process.Start(new ProcessStartInfo
            {
                FileName = outputFolder,
                UseShellExecute = true
            });
        }
        catch (Exception ex)
        {
            MessageBox.Show(this, $"无法打开目录:\n{ex.Message}", "错误", MessageBoxButtons.OK, MessageBoxIcon.Error);
        }
    }

    private void HandleDragEnter(object? sender, DragEventArgs e)
    {
        if (e.Data?.GetDataPresent(DataFormats.FileDrop) == true)
        {
            e.Effect = DragDropEffects.Copy;
        }
    }

    private void HandleDragDrop(object? sender, DragEventArgs e)
    {
        if (e.Data?.GetData(DataFormats.FileDrop) is not string[] droppedFiles)
        {
            return;
        }

        AddFiles(droppedFiles);
    }

    private void UpdateUiState(bool running)
    {
        addFilesButton.Enabled = !running;
        removeSelectedButton.Enabled = !running;
        clearListButton.Enabled = !running;
        browseOutputFolderButton.Enabled = !running;
        browseKggDbButton.Enabled = !running;
        autoDetectDbButton.Enabled = !running;
        startDecryptButton.Enabled = !running;
        encryptedFilesListBox.Enabled = !running;
        openOutputFolderButton.Enabled = !running;
        Cursor = running ? Cursors.WaitCursor : Cursors.Default;
    }

    private void Log(string message)
    {
        logTextBox.AppendText($"[{DateTime.Now:HH:mm:ss}] {message}{Environment.NewLine}");
    }

    private static string CleanOutput(string raw)
    {
        return raw.Replace("\r", "").Trim();
    }
}
