using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

namespace PvZModLauncher
{
    internal static class Program
    {
        private static readonly string[] AmbushNames =
        {
            "小鬼", "普通", "路障", "铁桶", "报纸", "橄榄球", "撑杆跳"
        };

        [STAThread]
        private static void Main()
        {
            Application.EnableVisualStyles();
            Application.SetCompatibleTextRenderingDefault(false);
            Application.Run(new LauncherForm());
        }

        internal static string IniPath
        {
            get { return Path.Combine(Application.StartupPath, "pvz-mod.ini"); }
        }

        internal static string[] GetAmbushNames()
        {
            return AmbushNames;
        }
    }

    internal sealed class LauncherForm : Form
    {
        private readonly TrackBar _countSlider;
        private readonly TrackBar _healthSlider;
        private readonly TrackBar _ambushCountSlider;
        private readonly CheckedListBox _ambushList;
        private readonly Label _countValue;
        private readonly Label _healthValue;
        private readonly Label _ambushCountValue;

        public LauncherForm()
        {
            Text = "PvZ Mod 启动器";
            ClientSize = new Size(460, 470);
            FormBorderStyle = FormBorderStyle.FixedDialog;
            MaximizeBox = false;
            StartPosition = FormStartPosition.CenterScreen;

            var title = new Label
            {
                Text = "PvZ Mod 设置（启动前生效）",
                Font = new Font("Microsoft YaHei", 13f, FontStyle.Bold),
                Location = new Point(20, 14),
                Size = new Size(420, 30)
            };
            Controls.Add(title);

            var countLabel = new Label
            {
                Text = "僵尸数量倍率",
                Location = new Point(20, 62),
                Size = new Size(110, 24)
            };
            Controls.Add(countLabel);

            _countSlider = new TrackBar
            {
                Minimum = 1,
                Maximum = 10,
                TickFrequency = 1,
                SmallChange = 1,
                LargeChange = 1,
                Location = new Point(135, 54),
                Size = new Size(230, 45)
            };
            _countSlider.ValueChanged += delegate { _countValue.Text = _countSlider.Value * 100 + "%"; };
            Controls.Add(_countSlider);

            _countValue = new Label
            {
                Text = "500%",
                Location = new Point(375, 62),
                Size = new Size(60, 24),
                TextAlign = ContentAlignment.MiddleRight
            };
            Controls.Add(_countValue);

            var healthLabel = new Label
            {
                Text = "僵尸血量倍率",
                Location = new Point(20, 118),
                Size = new Size(110, 24)
            };
            Controls.Add(healthLabel);

            _healthSlider = new TrackBar
            {
                Minimum = 1,
                Maximum = 10,
                TickFrequency = 1,
                SmallChange = 1,
                LargeChange = 1,
                Location = new Point(135, 110),
                Size = new Size(230, 45)
            };
            _healthSlider.ValueChanged += delegate { _healthValue.Text = _healthSlider.Value * 100 + "%"; };
            Controls.Add(_healthSlider);

            _healthValue = new Label
            {
                Text = "200%",
                Location = new Point(375, 118),
                Size = new Size(60, 24),
                TextAlign = ContentAlignment.MiddleRight
            };
            Controls.Add(_healthValue);

            var ambushLabel = new Label
            {
                Text = "埋伏僵尸种类\n（可多选）",
                Location = new Point(20, 170),
                Size = new Size(110, 24)
            };
            Controls.Add(ambushLabel);

            _ambushList = new CheckedListBox
            {
                CheckOnClick = true,
                Location = new Point(135, 171),
                Size = new Size(230, 112)
            };
            _ambushList.Items.AddRange(Program.GetAmbushNames());
            for (int i = 0; i < 5; ++i)
                _ambushList.SetItemChecked(i, true);
            Controls.Add(_ambushList);

            var ambushCountLabel = new Label
            {
                Text = "埋伏僵尸数量倍率",
                Location = new Point(20, 300),
                Size = new Size(115, 24)
            };
            Controls.Add(ambushCountLabel);

            _ambushCountSlider = new TrackBar
            {
                Minimum = 1,
                Maximum = 10,
                TickFrequency = 1,
                SmallChange = 1,
                LargeChange = 1,
                Location = new Point(135, 292),
                Size = new Size(230, 45)
            };
            _ambushCountSlider.ValueChanged += delegate { _ambushCountValue.Text = _ambushCountSlider.Value * 100 + "%"; };
            Controls.Add(_ambushCountSlider);

            _ambushCountValue = new Label
            {
                Text = "100%",
                Location = new Point(375, 300),
                Size = new Size(60, 24),
                TextAlign = ContentAlignment.MiddleRight
            };
            Controls.Add(_ambushCountValue);

            var hint = new Label
            {
                Text = "设置会写入游戏目录下的 pvz-mod.ini，下次启动游戏生效。",
                ForeColor = Color.DimGray,
                Location = new Point(20, 340),
                Size = new Size(420, 22)
            };
            Controls.Add(hint);

            var saveButton = new Button
            {
                Text = "仅保存",
                Location = new Point(20, 390),
                Size = new Size(120, 40)
            };
            saveButton.Click += delegate { SaveAndReport(); };
            Controls.Add(saveButton);

            var launchButton = new Button
            {
                Text = "保存并启动游戏",
                Location = new Point(155, 390),
                Size = new Size(180, 40)
            };
            launchButton.Click += delegate { SaveAndLaunch(); };
            Controls.Add(launchButton);

            var closeButton = new Button
            {
                Text = "退出",
                Location = new Point(350, 390),
                Size = new Size(90, 40)
            };
            closeButton.Click += delegate { Close(); };
            Controls.Add(closeButton);

            LoadConfig();
        }

        private void LoadConfig()
        {
            _countSlider.Value = 5;
            _healthSlider.Value = 2;
            _ambushCountSlider.Value = 1;
            for (int i = 0; i < _ambushList.Items.Count; ++i)
                _ambushList.SetItemChecked(i, i < 5);

            try
            {
                if (!File.Exists(Program.IniPath))
                    return;

                foreach (string aLine in File.ReadAllLines(Program.IniPath))
                {
                    int aEq = aLine.IndexOf('=');
                    if (aEq <= 0)
                        continue;

                    string aKey = aLine.Substring(0, aEq).Trim();
                    string aValue = aLine.Substring(aEq + 1).Trim();
                    int aInt;
                    if (!int.TryParse(aValue, out aInt))
                        continue;

                    if (aKey == "ZombieCount")
                        _countSlider.Value = Math.Max(1, Math.Min(10, aInt));
                    else if (aKey == "ZombieHealth")
                        _healthSlider.Value = Math.Max(1, Math.Min(10, aInt));
                    else if (aKey == "AmbushTypeMask")
                    {
                        int aMask = Math.Max(0, Math.Min(127, aInt));
                        for (int i = 0; i < _ambushList.Items.Count; ++i)
                            _ambushList.SetItemChecked(i, (aMask & (1 << i)) != 0);
                    }
                    else if (aKey == "AmbushCount")
                        _ambushCountSlider.Value = Math.Max(1, Math.Min(10, aInt));
                }
            }
            catch
            {
                // 保持默认值
            }
        }

        private void SaveConfig()
        {
            int aMask = 0;
            for (int i = 0; i < _ambushList.Items.Count; ++i)
            {
                if (_ambushList.GetItemChecked(i))
                    aMask |= 1 << i;
            }

            File.WriteAllLines(Program.IniPath, new[]
            {
                "ZombieCount=" + _countSlider.Value,
                "ZombieHealth=" + _healthSlider.Value,
                "AmbushTypeMask=" + aMask,
                "AmbushCount=" + _ambushCountSlider.Value
            });
        }

        private void SaveAndReport()
        {
            try
            {
                SaveConfig();
                MessageBox.Show(this, "设置已保存到：\r\n" + Program.IniPath, "PvZ Mod 启动器",
                    MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception aException)
            {
                MessageBox.Show(this, "保存失败：" + aException.Message, "PvZ Mod 启动器",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void SaveAndLaunch()
        {
            try
            {
                SaveConfig();
                string aGamePath = Path.Combine(Application.StartupPath, "pvz-portable.exe");
                if (!File.Exists(aGamePath))
                {
                    MessageBox.Show(this, "未找到 pvz-portable.exe。\r\n请把启动器放在游戏目录中。", "PvZ Mod 启动器",
                        MessageBoxButtons.OK, MessageBoxIcon.Error);
                    return;
                }

                Process.Start(new ProcessStartInfo
                {
                    FileName = aGamePath,
                    WorkingDirectory = Application.StartupPath,
                    UseShellExecute = true
                });
                Close();
            }
            catch (Exception aException)
            {
                MessageBox.Show(this, "启动失败：" + aException.Message, "PvZ Mod 启动器",
                    MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }
    }
}
