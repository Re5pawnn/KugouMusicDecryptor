namespace KugouDecryptor.UI;

partial class Form1
{
    /// <summary>
    ///  Required designer variable.
    /// </summary>
    private System.ComponentModel.IContainer components = null!;

    /// <summary>
    ///  Clean up any resources being used.
    /// </summary>
    /// <param name="disposing">true if managed resources should be disposed; otherwise, false.</param>
    protected override void Dispose(bool disposing)
    {
        if (disposing && (components != null))
        {
            components.Dispose();
        }
        base.Dispose(disposing);
    }

    #region Windows Form Designer generated code

    /// <summary>
    ///  Required method for Designer support - do not modify
    ///  the contents of this method with the code editor.
    /// </summary>
    private void InitializeComponent()
    {
        components = new System.ComponentModel.Container();
        rootLayout = new TableLayoutPanel();
        titleLabel = new Label();
        filesGroupBox = new GroupBox();
        filesLayout = new TableLayoutPanel();
        encryptedFilesListBox = new ListBox();
        fileActionsPanel = new FlowLayoutPanel();
        addFilesButton = new Button();
        removeSelectedButton = new Button();
        clearListButton = new Button();
        optionsGroupBox = new GroupBox();
        optionsLayout = new TableLayoutPanel();
        outputFolderLabel = new Label();
        outputFolderTextBox = new TextBox();
        browseOutputFolderButton = new Button();
        kggDbPathLabel = new Label();
        kggDbPathTextBox = new TextBox();
        browseKggDbButton = new Button();
        autoDetectDbButton = new Button();
        runPanel = new FlowLayoutPanel();
        startDecryptButton = new Button();
        openOutputFolderButton = new Button();
        statusLabel = new Label();
        progressBar = new ProgressBar();
        logGroupBox = new GroupBox();
        logTextBox = new TextBox();
        rootLayout.SuspendLayout();
        filesGroupBox.SuspendLayout();
        filesLayout.SuspendLayout();
        fileActionsPanel.SuspendLayout();
        optionsGroupBox.SuspendLayout();
        optionsLayout.SuspendLayout();
        runPanel.SuspendLayout();
        logGroupBox.SuspendLayout();
        SuspendLayout();
        // 
        // rootLayout
        // 
        rootLayout.ColumnCount = 1;
        rootLayout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
        rootLayout.Controls.Add(titleLabel, 0, 0);
        rootLayout.Controls.Add(filesGroupBox, 0, 1);
        rootLayout.Controls.Add(optionsGroupBox, 0, 2);
        rootLayout.Controls.Add(logGroupBox, 0, 3);
        rootLayout.Dock = DockStyle.Fill;
        rootLayout.Location = new Point(0, 0);
        rootLayout.Name = "rootLayout";
        rootLayout.Padding = new Padding(12);
        rootLayout.RowCount = 4;
        rootLayout.RowStyles.Add(new RowStyle());
        rootLayout.RowStyles.Add(new RowStyle(SizeType.Percent, 45F));
        rootLayout.RowStyles.Add(new RowStyle());
        rootLayout.RowStyles.Add(new RowStyle(SizeType.Percent, 55F));
        rootLayout.Size = new Size(984, 661);
        rootLayout.TabIndex = 0;
        // 
        // titleLabel
        // 
        titleLabel.AutoSize = true;
        titleLabel.Dock = DockStyle.Fill;
        titleLabel.Font = new Font("Microsoft YaHei UI", 10F, FontStyle.Bold, GraphicsUnit.Point, 134);
        titleLabel.Location = new Point(15, 12);
        titleLabel.Margin = new Padding(3, 0, 3, 10);
        titleLabel.Name = "titleLabel";
        titleLabel.Size = new Size(954, 24);
        titleLabel.TabIndex = 0;
        titleLabel.Text = "支持 .kgm / .kgma / .kgg 批量解密，拖拽文件到下方列表即可开始。";
        // 
        // filesGroupBox
        // 
        filesGroupBox.Controls.Add(filesLayout);
        filesGroupBox.Dock = DockStyle.Fill;
        filesGroupBox.Location = new Point(15, 49);
        filesGroupBox.Name = "filesGroupBox";
        filesGroupBox.Size = new Size(954, 194);
        filesGroupBox.TabIndex = 1;
        filesGroupBox.TabStop = false;
        filesGroupBox.Text = "待解密文件";
        // 
        // filesLayout
        // 
        filesLayout.ColumnCount = 2;
        filesLayout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
        filesLayout.ColumnStyles.Add(new ColumnStyle());
        filesLayout.Controls.Add(encryptedFilesListBox, 0, 0);
        filesLayout.Controls.Add(fileActionsPanel, 1, 0);
        filesLayout.Dock = DockStyle.Fill;
        filesLayout.Location = new Point(3, 21);
        filesLayout.Name = "filesLayout";
        filesLayout.RowCount = 1;
        filesLayout.RowStyles.Add(new RowStyle(SizeType.Percent, 100F));
        filesLayout.Size = new Size(948, 170);
        filesLayout.TabIndex = 0;
        // 
        // encryptedFilesListBox
        // 
        encryptedFilesListBox.Dock = DockStyle.Fill;
        encryptedFilesListBox.FormattingEnabled = true;
        encryptedFilesListBox.HorizontalScrollbar = true;
        encryptedFilesListBox.ItemHeight = 17;
        encryptedFilesListBox.Location = new Point(3, 3);
        encryptedFilesListBox.Name = "encryptedFilesListBox";
        encryptedFilesListBox.SelectionMode = SelectionMode.MultiExtended;
        encryptedFilesListBox.Size = new Size(774, 164);
        encryptedFilesListBox.TabIndex = 0;
        // 
        // fileActionsPanel
        // 
        fileActionsPanel.Controls.Add(addFilesButton);
        fileActionsPanel.Controls.Add(removeSelectedButton);
        fileActionsPanel.Controls.Add(clearListButton);
        fileActionsPanel.Dock = DockStyle.Top;
        fileActionsPanel.FlowDirection = FlowDirection.TopDown;
        fileActionsPanel.Location = new Point(783, 3);
        fileActionsPanel.Name = "fileActionsPanel";
        fileActionsPanel.Size = new Size(162, 165);
        fileActionsPanel.TabIndex = 1;
        // 
        // addFilesButton
        // 
        addFilesButton.Location = new Point(3, 3);
        addFilesButton.Name = "addFilesButton";
        addFilesButton.Size = new Size(150, 30);
        addFilesButton.TabIndex = 0;
        addFilesButton.Text = "添加文件...";
        addFilesButton.UseVisualStyleBackColor = true;
        // 
        // removeSelectedButton
        // 
        removeSelectedButton.Location = new Point(3, 39);
        removeSelectedButton.Name = "removeSelectedButton";
        removeSelectedButton.Size = new Size(150, 30);
        removeSelectedButton.TabIndex = 1;
        removeSelectedButton.Text = "移除选中";
        removeSelectedButton.UseVisualStyleBackColor = true;
        // 
        // clearListButton
        // 
        clearListButton.Location = new Point(3, 75);
        clearListButton.Name = "clearListButton";
        clearListButton.Size = new Size(150, 30);
        clearListButton.TabIndex = 2;
        clearListButton.Text = "清空列表";
        clearListButton.UseVisualStyleBackColor = true;
        // 
        // optionsGroupBox
        // 
        optionsGroupBox.Controls.Add(optionsLayout);
        optionsGroupBox.Dock = DockStyle.Fill;
        optionsGroupBox.Location = new Point(15, 249);
        optionsGroupBox.Name = "optionsGroupBox";
        optionsGroupBox.Size = new Size(954, 172);
        optionsGroupBox.TabIndex = 2;
        optionsGroupBox.TabStop = false;
        optionsGroupBox.Text = "解密设置";
        // 
        // optionsLayout
        // 
        optionsLayout.ColumnCount = 4;
        optionsLayout.ColumnStyles.Add(new ColumnStyle());
        optionsLayout.ColumnStyles.Add(new ColumnStyle(SizeType.Percent, 100F));
        optionsLayout.ColumnStyles.Add(new ColumnStyle());
        optionsLayout.ColumnStyles.Add(new ColumnStyle());
        optionsLayout.Controls.Add(outputFolderLabel, 0, 0);
        optionsLayout.Controls.Add(outputFolderTextBox, 1, 0);
        optionsLayout.Controls.Add(browseOutputFolderButton, 2, 0);
        optionsLayout.Controls.Add(kggDbPathLabel, 0, 1);
        optionsLayout.Controls.Add(kggDbPathTextBox, 1, 1);
        optionsLayout.Controls.Add(browseKggDbButton, 2, 1);
        optionsLayout.Controls.Add(autoDetectDbButton, 3, 1);
        optionsLayout.Controls.Add(runPanel, 0, 2);
        optionsLayout.Controls.Add(statusLabel, 0, 3);
        optionsLayout.Controls.Add(progressBar, 0, 4);
        optionsLayout.Dock = DockStyle.Fill;
        optionsLayout.Location = new Point(3, 21);
        optionsLayout.Name = "optionsLayout";
        optionsLayout.RowCount = 5;
        optionsLayout.RowStyles.Add(new RowStyle());
        optionsLayout.RowStyles.Add(new RowStyle());
        optionsLayout.RowStyles.Add(new RowStyle());
        optionsLayout.RowStyles.Add(new RowStyle());
        optionsLayout.RowStyles.Add(new RowStyle());
        optionsLayout.Size = new Size(948, 148);
        optionsLayout.TabIndex = 0;
        optionsLayout.SetColumnSpan(runPanel, 4);
        optionsLayout.SetColumnSpan(statusLabel, 4);
        optionsLayout.SetColumnSpan(progressBar, 4);
        // 
        // outputFolderLabel
        // 
        outputFolderLabel.Anchor = AnchorStyles.Left;
        outputFolderLabel.AutoSize = true;
        outputFolderLabel.Location = new Point(3, 8);
        outputFolderLabel.Name = "outputFolderLabel";
        outputFolderLabel.Size = new Size(80, 17);
        outputFolderLabel.TabIndex = 0;
        outputFolderLabel.Text = "输出目录：";
        // 
        // outputFolderTextBox
        // 
        outputFolderTextBox.Anchor = AnchorStyles.Left | AnchorStyles.Right;
        outputFolderTextBox.Location = new Point(89, 4);
        outputFolderTextBox.Name = "outputFolderTextBox";
        outputFolderTextBox.Size = new Size(625, 27);
        outputFolderTextBox.TabIndex = 1;
        // 
        // browseOutputFolderButton
        // 
        browseOutputFolderButton.Location = new Point(720, 3);
        browseOutputFolderButton.Name = "browseOutputFolderButton";
        browseOutputFolderButton.Size = new Size(95, 29);
        browseOutputFolderButton.TabIndex = 2;
        browseOutputFolderButton.Text = "浏览...";
        browseOutputFolderButton.UseVisualStyleBackColor = true;
        // 
        // kggDbPathLabel
        // 
        kggDbPathLabel.Anchor = AnchorStyles.Left;
        kggDbPathLabel.AutoSize = true;
        kggDbPathLabel.Location = new Point(3, 43);
        kggDbPathLabel.Name = "kggDbPathLabel";
        kggDbPathLabel.Size = new Size(94, 17);
        kggDbPathLabel.TabIndex = 3;
        kggDbPathLabel.Text = "KGG 数据库：";
        // 
        // kggDbPathTextBox
        // 
        kggDbPathTextBox.Anchor = AnchorStyles.Left | AnchorStyles.Right;
        kggDbPathTextBox.Location = new Point(103, 39);
        kggDbPathTextBox.Name = "kggDbPathTextBox";
        kggDbPathTextBox.Size = new Size(611, 27);
        kggDbPathTextBox.TabIndex = 4;
        // 
        // browseKggDbButton
        // 
        browseKggDbButton.Location = new Point(720, 38);
        browseKggDbButton.Name = "browseKggDbButton";
        browseKggDbButton.Size = new Size(95, 29);
        browseKggDbButton.TabIndex = 5;
        browseKggDbButton.Text = "选择...";
        browseKggDbButton.UseVisualStyleBackColor = true;
        // 
        // autoDetectDbButton
        // 
        autoDetectDbButton.Location = new Point(821, 38);
        autoDetectDbButton.Name = "autoDetectDbButton";
        autoDetectDbButton.Size = new Size(124, 29);
        autoDetectDbButton.TabIndex = 6;
        autoDetectDbButton.Text = "自动检测";
        autoDetectDbButton.UseVisualStyleBackColor = true;
        // 
        // runPanel
        // 
        runPanel.AutoSize = true;
        runPanel.Controls.Add(startDecryptButton);
        runPanel.Controls.Add(openOutputFolderButton);
        runPanel.FlowDirection = FlowDirection.LeftToRight;
        runPanel.Location = new Point(3, 73);
        runPanel.Name = "runPanel";
        runPanel.Size = new Size(301, 36);
        runPanel.TabIndex = 7;
        // 
        // startDecryptButton
        // 
        startDecryptButton.Location = new Point(3, 3);
        startDecryptButton.Name = "startDecryptButton";
        startDecryptButton.Size = new Size(140, 30);
        startDecryptButton.TabIndex = 0;
        startDecryptButton.Text = "开始解密";
        startDecryptButton.UseVisualStyleBackColor = true;
        // 
        // openOutputFolderButton
        // 
        openOutputFolderButton.Location = new Point(149, 3);
        openOutputFolderButton.Name = "openOutputFolderButton";
        openOutputFolderButton.Size = new Size(149, 30);
        openOutputFolderButton.TabIndex = 1;
        openOutputFolderButton.Text = "打开输出目录";
        openOutputFolderButton.UseVisualStyleBackColor = true;
        // 
        // statusLabel
        // 
        statusLabel.AutoSize = true;
        statusLabel.Dock = DockStyle.Fill;
        statusLabel.Location = new Point(3, 112);
        statusLabel.Name = "statusLabel";
        statusLabel.Size = new Size(942, 17);
        statusLabel.TabIndex = 8;
        statusLabel.Text = "就绪";
        // 
        // progressBar
        // 
        progressBar.Dock = DockStyle.Fill;
        progressBar.Location = new Point(3, 132);
        progressBar.Name = "progressBar";
        progressBar.Size = new Size(942, 13);
        progressBar.TabIndex = 9;
        // 
        // logGroupBox
        // 
        logGroupBox.Controls.Add(logTextBox);
        logGroupBox.Dock = DockStyle.Fill;
        logGroupBox.Location = new Point(15, 427);
        logGroupBox.Name = "logGroupBox";
        logGroupBox.Size = new Size(954, 219);
        logGroupBox.TabIndex = 3;
        logGroupBox.TabStop = false;
        logGroupBox.Text = "执行日志";
        // 
        // logTextBox
        // 
        logTextBox.Dock = DockStyle.Fill;
        logTextBox.Location = new Point(3, 21);
        logTextBox.Multiline = true;
        logTextBox.Name = "logTextBox";
        logTextBox.ReadOnly = true;
        logTextBox.ScrollBars = ScrollBars.Vertical;
        logTextBox.Size = new Size(948, 195);
        logTextBox.TabIndex = 0;
        // 
        // Form1
        // 
        AllowDrop = true;
        AutoScaleDimensions = new SizeF(7F, 17F);
        AutoScaleMode = AutoScaleMode.Font;
        ClientSize = new Size(984, 661);
        Controls.Add(rootLayout);
        Font = new Font("Microsoft YaHei UI", 9F, FontStyle.Regular, GraphicsUnit.Point, 134);
        MinimumSize = new Size(940, 620);
        Name = "Form1";
        StartPosition = FormStartPosition.CenterScreen;
        Text = "Kugou Music Decryptor";
        rootLayout.ResumeLayout(false);
        rootLayout.PerformLayout();
        filesGroupBox.ResumeLayout(false);
        filesLayout.ResumeLayout(false);
        fileActionsPanel.ResumeLayout(false);
        optionsGroupBox.ResumeLayout(false);
        optionsLayout.ResumeLayout(false);
        optionsLayout.PerformLayout();
        runPanel.ResumeLayout(false);
        logGroupBox.ResumeLayout(false);
        logGroupBox.PerformLayout();
        ResumeLayout(false);
    }

    #endregion

    private TableLayoutPanel rootLayout;
    private Label titleLabel;
    private GroupBox filesGroupBox;
    private TableLayoutPanel filesLayout;
    private ListBox encryptedFilesListBox;
    private FlowLayoutPanel fileActionsPanel;
    private Button addFilesButton;
    private Button removeSelectedButton;
    private Button clearListButton;
    private GroupBox optionsGroupBox;
    private TableLayoutPanel optionsLayout;
    private Label outputFolderLabel;
    private TextBox outputFolderTextBox;
    private Button browseOutputFolderButton;
    private Label kggDbPathLabel;
    private TextBox kggDbPathTextBox;
    private Button browseKggDbButton;
    private Button autoDetectDbButton;
    private FlowLayoutPanel runPanel;
    private Button startDecryptButton;
    private Button openOutputFolderButton;
    private Label statusLabel;
    private ProgressBar progressBar;
    private GroupBox logGroupBox;
    private TextBox logTextBox;
}
