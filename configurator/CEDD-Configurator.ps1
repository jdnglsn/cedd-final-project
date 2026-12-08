# Run with Windows PowerShell (powershell.exe).
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$form = New-Object Windows.Forms.Form
$form.Text = 'CEDD Air Mouse Configuration'
$form.ClientSize = [Drawing.Size]::new(500, 483)
$form.AutoScaleMode = 'Dpi'
$form.FormBorderStyle = 'FixedDialog'
$form.MaximizeBox = $false
$form.StartPosition = 'CenterScreen'

function Add-Control($type, $text, $x, $y, $width, $height = 28) {
    $control = New-Object "Windows.Forms.$type"
    $control.Text = $text
    $control.SetBounds($x, $y, $width, $height)
    $controlParent.Controls.Add($control)
    return $control
}

# Button actions. The order MUST match the ButtonAction enum in MouseSettings.h.
$actionNames = @('Left click', 'Right click', 'Middle click', 'Back', 'Forward',
                 'Scroll up', 'Scroll down', 'Clutch (freeze pointer)', 'Disabled')
$defaultButtons = @(0, 1, 5, 6)  # left, right, scroll up, scroll down

$controlParent = $form
$tabs = Add-Control TabControl '' 12 12 476 381
$tabs.AccessibleName = 'Configuration sections'
$mouseTab = [Windows.Forms.TabPage]::new('Mouse')
$pointerTab = [Windows.Forms.TabPage]::new('Pointer')
$buttonsTab = [Windows.Forms.TabPage]::new('Buttons')
$presetTab = [Windows.Forms.TabPage]::new('Presets')
$demoTab = [Windows.Forms.TabPage]::new('Demo')
$tabs.TabPages.AddRange(@($mouseTab, $pointerTab, $buttonsTab, $presetTab, $demoTab))
$connection = Add-Control Label 'No device' 20 405 460 23
$connection.Font = [Drawing.Font]::new($connection.Font, [Drawing.FontStyle]::Bold)
$status = Add-Control Label 'Choose a COM port to connect, or open Demo.' 20 430 460 42

$controlParent = $mouseTab
$null = Add-Control Label 'USB serial port' 16 20 430 22
$ports = Add-Control ComboBox '' 16 48 148
$ports.AccessibleName = 'USB serial port'
$ports.DropDownStyle = 'DropDownList'
$refresh = Add-Control Button 'Refresh ports' 174 46 110
$read = Add-Control Button 'Connect / read' 294 46 146
$null = Add-Control Label 'Turn off Demo mode before connecting. Close Arduino Serial Monitor to free the COM port.' 16 90 430 50
$recalibrate = Add-Control Button 'Recalibrate gyro' 16 150 160
$recalibrate.AccessibleName = 'Recalibrate gyro'
$null = Add-Control Label 'Fixes cursor drift. Put the mouse on a flat surface and keep it still for about 3 seconds after clicking.' 16 186 430 50

$controlParent = $pointerTab
$null = Add-Control Label 'Pointer sensitivity' 20 68 155
$gain = Add-Control NumericUpDown '' 195 65 115
$gain.DecimalPlaces = 2
$gain.Minimum = 0.5
$gain.Maximum = 20
$gain.Increment = 0.5
$gain.Value = 5
$gain.AccessibleName = 'Pointer sensitivity'
$null = Add-Control Label 'Deadzone (rad/s)' 20 105 155
$deadzone = Add-Control NumericUpDown '' 195 102 115
$deadzone.DecimalPlaces = 3
$deadzone.Maximum = 1
$deadzone.Increment = 0.01
$deadzone.Value = 0.03
$deadzone.AccessibleName = 'Deadzone in radians per second'
$swap = Add-Control CheckBox 'Swap horizontal and vertical axes' 20 138 350
$flipX = Add-Control CheckBox 'Invert horizontal' 20 170 200
$flipY = Add-Control CheckBox 'Invert vertical' 220 170 200
$flipX.Checked = $true
$apply = Add-Control Button 'Apply' 20 216 120
$save = Add-Control Button 'Save to mouse' 151 216 148
$defaults = Add-Control Button 'Try defaults' 310 216 130
$null = Add-Control Label 'Apply and save are available after connecting on the Mouse tab.' 20 248 420 28

$controlParent = $buttonsTab
$null = Add-Control Label 'Choose what each physical button does.' 16 16 430 22
$buttonLabels = @('Left button (GPIO 18)', 'Right button (GPIO 19)',
                  'Scroll up button (GPIO 14)', 'Scroll down button (GPIO 27)')
$buttonBoxes = @()
for ($i = 0; $i -lt 4; $i++) {
    $rowY = 52 + $i * 40
    $null = Add-Control Label $buttonLabels[$i] 16 ($rowY + 4) 200
    $box = Add-Control ComboBox '' 226 $rowY 214
    $box.DropDownStyle = 'DropDownList'
    $box.AccessibleName = $buttonLabels[$i]
    [void]$box.Items.AddRange($actionNames)
    $box.SelectedIndex = $defaultButtons[$i]
    $buttonBoxes += $box
}
$null = Add-Control Label 'Clutch freezes the pointer while held. Scroll up and down cancel each other. Click Apply to test, Save to keep.' 16 222 424 56
$apply2 = Add-Control Button 'Apply' 16 290 120
$save2 = Add-Control Button 'Save to mouse' 147 290 148

$controlParent = $presetTab
$null = Add-Control Label 'Presets on this PC' 16 22 430 22
$presetPicker = Add-Control ListBox '' 16 53 146 92
$presetPicker.AccessibleName = 'Saved preset slots'
$presetSummary = Add-Control Label '' 178 53 262 92
$presetSummary.AccessibleName = 'Selected preset settings'
$loadPreset = Add-Control Button 'Load into Pointer' 16 154 164
$savePreset = Add-Control Button 'Overwrite selected preset' 194 154 246
$null = Add-Control Label 'Overwrite saves the current Pointer settings to the selected slot on this PC. Presets do not include button assignments.' 16 195 424 54
$controlParent = $demoTab
$demo = Add-Control CheckBox 'Demo mode (no mouse required)' 16 12 430
$null = Add-Control Label 'Simulate rotation with the sliders and watch the dot move.' 16 48 430 25
$null = Add-Control Label 'Horizontal' 16 82 85
$horizontal = Add-Control TrackBar '' 105 75 335 32
$null = Add-Control Label 'Vertical' 16 119 85
$vertical = Add-Control TrackBar '' 105 112 335 32
foreach ($slider in @($horizontal, $vertical)) {
    # WinForms otherwise sizes trackbars to their preferred height.
    $slider.AutoSize = $false
    $slider.Height = 28
    $slider.Minimum = -300
    $slider.Maximum = 300
    $slider.TickStyle = 'None'
    $slider.SmallChange = 5
}
$horizontal.AccessibleName = 'Simulated horizontal gyro rotation'
$vertical.AccessibleName = 'Simulated vertical gyro rotation'
$preview = Add-Control Panel '' 16 158 320 94
$preview.BorderStyle = 'FixedSingle'
$preview.BackColor = [Drawing.Color]::White
$dot = New-Object Windows.Forms.Label
$dot.Size = [Drawing.Size]::new(10, 10)
$dot.BackColor = [Drawing.Color]::DarkBlue
$preview.Controls.Add($dot)
$center = Add-Control Button 'Reset demo' 350 186 90
$demoInput = Add-Control Label '' 16 264 430 22
$demoOutput = Add-Control Label '' 16 288 430 22
$demoState = Add-Control Label '' 16 312 430 22
$previewTimer = New-Object Windows.Forms.Timer
$previewTimer.Interval = 25
$connectionTimer = New-Object Windows.Forms.Timer
$connectionTimer.Interval = 1000
$script:serial = $null
$script:confirmed = $false
$script:saved = $false
$invariant = [Globalization.CultureInfo]::InvariantCulture
$presetPath = Join-Path ([Environment]::GetFolderPath('LocalApplicationData')) 'CEDD\presets.json'
$presets = [ordered]@{
    Precision = '3 0.030 0 -1 1'
    Normal = '5 0.030 0 -1 1'
    Fast = '8 0.030 0 -1 1'
}

function Close-Port {
    if ($null -ne $script:serial) {
        $script:serial.Dispose()
        $script:serial = $null
    }
}

function Update-Connection {
    $ready = $script:confirmed -and !$demo.Checked
    $apply.Enabled = $save.Enabled = $defaults.Enabled = $ready
    $apply2.Enabled = $save2.Enabled = $recalibrate.Enabled = $ready
    $read.Enabled = !$demo.Checked -and $null -ne $ports.SelectedItem
    $ports.Enabled = $refresh.Enabled = !$demo.Checked
    $connection.Text = if ($demo.Checked) { 'Demo mode' }
        elseif ($ready -and $script:saved) { "Settings saved ($($ports.SelectedItem))" }
        elseif ($ready) { "Connected ($($ports.SelectedItem))" }
        elseif ($ports.SelectedItem) { 'Not connected - click Connect / read' }
        else { 'No device' }
}

function Reset-Connection {
    Close-Port
    $script:confirmed = $script:saved = $false
    Update-Connection
}

function Refresh-Ports {
    $previous = $ports.SelectedItem
    $ports.Items.Clear()
    foreach ($name in ([IO.Ports.SerialPort]::GetPortNames() | Sort-Object)) {
        [void]$ports.Items.Add($name)
    }
    if ($previous -and $ports.Items.Contains($previous)) { $ports.SelectedItem = $previous }
    elseif ($ports.Items.Count -eq 1) { $ports.SelectedIndex = 0 }
}

function Send-Command([string]$command, [string]$expected, [int]$timeoutMs = 1800) {
    if (!$ports.SelectedItem) { throw 'Select the mouse COM port first.' }
    if ($null -eq $script:serial -or !$script:serial.IsOpen -or
        $script:serial.PortName -ne $ports.SelectedItem) {
        Close-Port
        $script:serial = [IO.Ports.SerialPort]::new([string]$ports.SelectedItem, 115200)
        $script:serial.ReadTimeout = 250
        $script:serial.WriteTimeout = 500
        $script:serial.Open()
    }
    $script:serial.DiscardInBuffer()
    $script:serial.WriteLine("CEDD $command")
    $timer = [Diagnostics.Stopwatch]::StartNew()
    while ($timer.ElapsedMilliseconds -lt $timeoutMs) {
        try { $line = $script:serial.ReadLine().Trim() }
        catch [TimeoutException] { continue }
        if ($line.StartsWith('CEDD ERROR ')) { throw $line.Substring(11) }
        if ($line.StartsWith($expected)) { return $line }
    }
    throw 'No response. Wait for calibration, then retry. Check the port and firmware.'
}

# Pointer settings only (5 values). Used by presets and by device reads.
function Set-Fields([string]$settings) {
    $values = $settings.Split(' ')
    if ($values.Count -ne 5 -or $values[2] -notin @('0','1') -or
        $values[3] -notin @('-1','1') -or $values[4] -notin @('-1','1')) {
        throw 'Invalid settings format.'
    }
    $speed = [decimal]::Parse($values[0], $invariant)
    $zone = [decimal]::Parse($values[1], $invariant)
    if ($speed -lt $gain.Minimum -or $speed -gt $gain.Maximum -or
        $zone -lt $deadzone.Minimum -or $zone -gt $deadzone.Maximum) {
        throw 'Settings are out of range.'
    }
    $gain.Value = $speed
    $deadzone.Value = $zone
    $swap.Checked = $values[2] -eq '1'
    $flipX.Checked = $values[3] -eq '-1'
    $flipY.Checked = $values[4] -eq '-1'
}

# Button assignments (4 action numbers: left, right, up, down).
function Set-Buttons($values) {
    if ($values.Count -ne 4) { throw 'Invalid button format.' }
    $indexes = @()
    foreach ($value in $values) {
        $index = 0
        if (![int]::TryParse([string]$value, [ref]$index) -or
            $index -lt 0 -or $index -ge $actionNames.Count) {
            throw 'Invalid button action.'
        }
        $indexes += $index
    }
    for ($i = 0; $i -lt 4; $i++) { $buttonBoxes[$i].SelectedIndex = $indexes[$i] }
}

function Read-Settings {
    $line = Send-Command 'GET' 'CEDD SETTINGS '
    $values = $line.Substring(14).Split(' ')
    if ($values.Count -eq 5) {
        throw 'Old firmware detected. Upload the updated CEDD.ino first.'
    }
    if ($values.Count -ne 9) { throw 'Invalid settings format.' }
    Set-Fields ($values[0..4] -join ' ')
    Set-Buttons $values[5..8]
    $script:confirmed = $true
}

function Get-Fields {
    $x = if ($flipX.Checked) { -1 } else { 1 }
    $y = if ($flipY.Checked) { -1 } else { 1 }
    @($gain.Value.ToString($invariant), $deadzone.Value.ToString($invariant),
                [int]$swap.Checked, $x, $y) -join ' '
}

function Get-Buttons {
    ($buttonBoxes | ForEach-Object { $_.SelectedIndex }) -join ' '
}

function Apply-Settings {
    $values = (Get-Fields) + ' ' + (Get-Buttons)
    $script:saved = $false
    $null = Send-Command "SET $values" 'CEDD OK'
}

function Run-Action($action, $success, [switch]$LocalOnly) {
    $form.UseWaitCursor = $true
    try { & $action; $status.Text = $success }
    catch {
        $status.Text = $_.Exception.Message
        if (!$LocalOnly) { Reset-Connection }
    }
    finally { $form.UseWaitCursor = $false; Update-Connection }
}

$applyClick = { Run-Action { Apply-Settings } 'Applied. Try the mouse now. Save to keep these settings.' }
$saveClick = {
    Run-Action {
        Apply-Settings
        $null = Send-Command 'SAVE' 'CEDD OK'
        $script:saved = $true
    } 'Saved to the ESP32. These settings survive a restart.'
}

$refresh.Add_Click({ Refresh-Ports })
$ports.Add_SelectedIndexChanged({ Reset-Connection })
$read.Add_Click({ Run-Action { $script:saved = $false; Read-Settings; $tabs.SelectedTab = $pointerTab } 'Read the active settings from the mouse.' })
$apply.Add_Click($applyClick)
$apply2.Add_Click($applyClick)
$save.Add_Click($saveClick)
$save2.Add_Click($saveClick)
$defaults.Add_Click({
    Run-Action {
        $null = Send-Command 'DEFAULTS' 'CEDD OK'
        $script:saved = $false
        Read-Settings
    } 'Defaults applied for testing (including buttons). Click Apply and save to keep them.'
})
$recalibrate.Add_Click({
    Run-Action {
        $status.Text = 'Recalibrating... keep the mouse still for about 3 seconds.'
        $status.Refresh()
        $null = Send-Command 'CALIBRATE' 'CEDD OK' 8000
    } 'Recalibrated. Drift is corrected until the next power-up or recalibration.'
})
function Reset-Preview {
    $horizontal.Value = $vertical.Value = 0
    $dot.Left = [int](($preview.ClientSize.Width - $dot.Width) / 2)
    $dot.Top = [int](($preview.ClientSize.Height - $dot.Height) / 2)
    $demoInput.Text = 'Gyro input (rad/s): H 0.00 | V 0.00'
    $demoOutput.Text = 'Movement per update: X 0 | Y 0'
    $demoState.Text = if ($demo.Checked) { 'Stationary' } else { 'Demo is off' }
}

$previewTimer.Add_Tick({
    $x = $horizontal.Value / 100.0
    $y = $vertical.Value / 100.0
    $demoInput.Text = 'Gyro input (rad/s): H {0:0.00} | V {1:0.00}' -f $x, $y
    $hasInput = $x -ne 0 -or $y -ne 0
    if ($swap.Checked) { $x, $y = $y, $x }
    if ([Math]::Abs($x) -lt $deadzone.Value) { $x = 0 }
    if ([Math]::Abs($y) -lt $deadzone.Value) { $y = 0 }
    $speed = [double]$gain.Value * (1 + [Math]::Sqrt($x*$x + $y*$y) * 0.2)
    if ($flipX.Checked) { $x = -$x }
    if ($flipY.Checked) { $y = -$y }
    $moveX = [int][Math]::Truncate($x * $speed)
    $moveY = [int][Math]::Truncate($y * ($speed + 2))
    $demoOutput.Text = "Movement per update: X $moveX | Y $moveY"
    $nextLeft = [Math]::Max(0, [Math]::Min($preview.ClientSize.Width - $dot.Width, $dot.Left + $moveX))
    $nextTop = [Math]::Max(0, [Math]::Min($preview.ClientSize.Height - $dot.Height, $dot.Top + $moveY))
    $demoState.Text = if (!$hasInput) { 'Stationary' }
        elseif ($x -eq 0 -and $y -eq 0) { 'Below deadzone' }
        elseif ($moveX -eq 0 -and $moveY -eq 0) { 'Movement rounds to zero' }
        elseif ($nextLeft -eq $dot.Left -and $nextTop -eq $dot.Top) { 'At preview edge' }
        else { 'Moving' }
    $dot.Left = $nextLeft
    $dot.Top = $nextTop
})
$demo.Add_CheckedChanged({
    Reset-Connection
    Reset-Preview
    $horizontal.Enabled = $vertical.Enabled = $center.Enabled = $demo.Checked
    $previewTimer.Enabled = $demo.Checked
    $status.Text = if ($demo.Checked) { 'Move the sliders to preview cursor motion.' }
        else { 'Choose a COM port, then click Connect / read.' }
})
$center.Add_Click({ Reset-Preview })

if (Test-Path -LiteralPath $presetPath) {
    try {
        $stored = Get-Content -LiteralPath $presetPath -Raw | ConvertFrom-Json -ErrorAction Stop
        foreach ($name in @($presets.Keys)) {
            if ($stored.$name -is [string]) { Set-Fields $stored.$name; $presets[$name] = $stored.$name }
        }
    } catch { $status.Text = 'Some saved presets could not be loaded.' }
}
Set-Fields '5 0.030 0 -1 1'
function Update-PresetSummary {
    $name = $presetPicker.SelectedItem
    if (!$name) { return }
    $speed, $zone, $axes, $x, $y = $presets[$name].Split(' ')
    $axisLabel = if ($axes -eq '1') { 'Swapped' } else { 'Standard' }
    $horizontalLabel = if ($x -eq '-1') { 'Inverted' } else { 'Normal' }
    $verticalLabel = if ($y -eq '-1') { 'Inverted' } else { 'Normal' }
    $presetSummary.Text = "$name`r`nSensitivity: $speed`r`nDeadzone: $zone rad/s`r`nAxes: $axisLabel`r`nHorizontal: $horizontalLabel | Vertical: $verticalLabel"
}
$presetPicker.Add_SelectedIndexChanged({ Update-PresetSummary })
foreach ($name in $presets.Keys) { [void]$presetPicker.Items.Add($name) }
$presetPicker.SelectedItem = 'Normal'
$loadPreset.Add_Click({
    Run-Action { Set-Fields $presets[$presetPicker.SelectedItem]; $tabs.SelectedTab = $pointerTab } 'Preset loaded into the controls.' -LocalOnly
})
$savePreset.Add_Click({
    Run-Action {
        $updatedPresets = [ordered]@{}
        foreach ($name in $presets.Keys) { $updatedPresets[$name] = $presets[$name] }
        $updatedPresets[$presetPicker.SelectedItem] = Get-Fields
        $null = New-Item -ItemType Directory -Path (Split-Path $presetPath) -Force -ErrorAction Stop
        $updatedPresets | ConvertTo-Json | Set-Content -LiteralPath $presetPath -Encoding UTF8 -ErrorAction Stop
        $presets[$presetPicker.SelectedItem] = $updatedPresets[$presetPicker.SelectedItem]
        Update-PresetSummary
    } 'Preset saved on this PC.' -LocalOnly
})
$connectionTimer.Add_Tick({
    if ($script:confirmed -and $ports.SelectedItem -notin [IO.Ports.SerialPort]::GetPortNames()) {
        Reset-Connection
        Refresh-Ports
        $status.Text = 'Mouse disconnected. Reconnect USB and refresh ports.'
    }
})
$form.Add_FormClosed({ $previewTimer.Dispose(); $connectionTimer.Dispose(); Close-Port })
Refresh-Ports
$demo.Checked = $ports.Items.Count -eq 0
if ($demo.Checked) { $tabs.SelectedTab = $demoTab }
$horizontal.Enabled = $vertical.Enabled = $center.Enabled = $demo.Checked
Reset-Preview
Update-Connection
$connectionTimer.Start()
[void]$form.ShowDialog()
