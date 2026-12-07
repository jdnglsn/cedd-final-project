# Run with Windows PowerShell (powershell.exe).
Add-Type -AssemblyName System.Windows.Forms
Add-Type -AssemblyName System.Drawing

$form = New-Object Windows.Forms.Form
$form.Text = 'CEDD Air Mouse Configuration'
$form.ClientSize = [Drawing.Size]::new(460, 320)
$form.FormBorderStyle = 'FixedDialog'
$form.MaximizeBox = $false
$form.StartPosition = 'CenterScreen'

function Add-Control($type, $text, $x, $y, $width, $height = 28) {
    $control = New-Object "Windows.Forms.$type"
    $control.Text = $text
    $control.SetBounds($x, $y, $width, $height)
    $form.Controls.Add($control)
    return $control
}

$ports = Add-Control ComboBox '' 20 20 150
$ports.DropDownStyle = 'DropDownList'
$refresh = Add-Control Button 'Refresh ports' 180 18 110
$read = Add-Control Button 'Read mouse' 300 18 140
$null = Add-Control Label 'Pointer sensitivity' 20 68 155
$gain = Add-Control NumericUpDown '' 195 65 115
$gain.DecimalPlaces = 2
$gain.Minimum = 0.5
$gain.Maximum = 20
$gain.Increment = 0.5
$gain.Value = 5
$null = Add-Control Label 'Deadzone (rad/s)' 20 105 155
$deadzone = Add-Control NumericUpDown '' 195 102 115
$deadzone.DecimalPlaces = 3
$deadzone.Maximum = 1
$deadzone.Increment = 0.01
$deadzone.Value = 0.03
$swap = Add-Control CheckBox 'Swap horizontal and vertical axes' 20 138 350
$flipX = Add-Control CheckBox 'Invert horizontal' 20 170 200
$flipY = Add-Control CheckBox 'Invert vertical' 220 170 200
$flipX.Checked = $true
$apply = Add-Control Button 'Apply' 20 216 120
$save = Add-Control Button 'Apply and save' 151 216 148
$defaults = Add-Control Button 'Try defaults' 310 216 130
$status = Add-Control Label 'Close Arduino Serial Monitor, choose a COM port, then click Read mouse.' 20 263 420 48
$script:serial = $null
$invariant = [Globalization.CultureInfo]::InvariantCulture

function Close-Port {
    if ($null -ne $script:serial) {
        $script:serial.Dispose()
        $script:serial = $null
    }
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

function Send-Command([string]$command, [string]$expected) {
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
    while ($timer.ElapsedMilliseconds -lt 1800) {
        try { $line = $script:serial.ReadLine().Trim() }
        catch [TimeoutException] { continue }
        if ($line.StartsWith('CEDD ERROR ')) { throw $line.Substring(11) }
        if ($line.StartsWith($expected)) { return $line }
    }
    throw 'No response. Wait for calibration, then retry. Check the port and firmware.'
}

function Read-Settings {
    $line = Send-Command 'GET' 'CEDD SETTINGS '
    $values = $line.Split(' ')
    $gain.Value = [decimal]::Parse($values[2], $invariant)
    $deadzone.Value = [decimal]::Parse($values[3], $invariant)
    $swap.Checked = $values[4] -eq '1'
    $flipX.Checked = $values[5] -eq '-1'
    $flipY.Checked = $values[6] -eq '-1'
}

function Apply-Settings {
    $x = if ($flipX.Checked) { -1 } else { 1 }
    $y = if ($flipY.Checked) { -1 } else { 1 }
    $values = @($gain.Value.ToString($invariant), $deadzone.Value.ToString($invariant),
                [int]$swap.Checked, $x, $y) -join ' '
    $null = Send-Command "SET $values" 'CEDD OK'
}

function Run-Action($action, $success) {
    $form.UseWaitCursor = $true
    try { & $action; $status.Text = $success }
    catch {
        $status.Text = $_.Exception.Message
        if ($_.Exception -is [IO.IOException] -or
            $_.Exception.InnerException -is [IO.IOException]) { Close-Port }
    }
    finally { $form.UseWaitCursor = $false }
}

$refresh.Add_Click({ Refresh-Ports })
$read.Add_Click({ Run-Action { Read-Settings } 'Read the active settings from the mouse.' })
$apply.Add_Click({ Run-Action { Apply-Settings } 'Applied. Try the mouse now. Save to keep these settings.' })
$save.Add_Click({
    Run-Action {
        Apply-Settings
        $null = Send-Command 'SAVE' 'CEDD OK'
    } 'Saved to the ESP32. These settings survive a restart.'
})
$defaults.Add_Click({
    Run-Action {
        $null = Send-Command 'DEFAULTS' 'CEDD OK'
        Read-Settings
    } 'Defaults applied for testing. Click Apply and save to keep them.'
})
$form.Add_FormClosed({ Close-Port })
Refresh-Ports
[void]$form.ShowDialog()
