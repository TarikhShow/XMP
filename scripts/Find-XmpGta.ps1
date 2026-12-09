# Local registered candidates only. No disk search, download, conversion or registry edits.
function Get-XmpGtaCandidates([object[]]$Entries){
 if(!$PSBoundParameters.ContainsKey('Entries')){
  $Entries=@()
  foreach($hive in @([Microsoft.Win32.RegistryHive]::CurrentUser,[Microsoft.Win32.RegistryHive]::LocalMachine)){
   foreach($view in @([Microsoft.Win32.RegistryView]::Registry64,[Microsoft.Win32.RegistryView]::Registry32)){
    $base=[Microsoft.Win32.RegistryKey]::OpenBaseKey($hive,$view)
    try{foreach($name in @('Software\Multi Theft Auto: San Andreas All\Common','Software\Multi Theft Auto: San Andreas All\1.7','Software\Multi Theft Auto: San Andreas All\1.6','Software\Rockstar Games\GTA San Andreas\Installation')){
     $key=$base.OpenSubKey($name);if(!$key){continue};try{foreach($property in @('GTA:SA Path','ExePath','InstalledPath')){$value=$key.GetValue($property);if($value){$Entries+=,[string]$value}}}finally{$key.Dispose()}
    }}finally{$base.Dispose()}
   }
  }
 }
 $unique=@{};foreach($value in $Entries){
  try{$candidate=[string]$value;if(Test-Path -LiteralPath $candidate -PathType Leaf){$candidate=Split-Path -LiteralPath $candidate};$candidate=[IO.Path]::GetFullPath($candidate).TrimEnd([char[]]'\/')
   if((Test-Path -LiteralPath (Join-Path $candidate 'models/gta3.img') -PathType Leaf) -and ((Test-Path -LiteralPath (Join-Path $candidate 'gta_sa.exe') -PathType Leaf) -or (Test-Path -LiteralPath (Join-Path $candidate 'gta-sa.exe') -PathType Leaf))){$unique[$candidate.ToLowerInvariant()]=$candidate}
  }catch{} # Invalid/stale registration is not an installation choice.
 }
 @($unique.Values|Sort-Object)
}
function Select-XmpGta([string]$ExplicitRoot,[switch]$NonInteractive,[string]$Language='en'){
 if($ExplicitRoot){return [pscustomobject]@{path=$ExplicitRoot;method='explicit';candidateCount=0}}
 $candidates=@(Get-XmpGtaCandidates)
 if($NonInteractive){return [pscustomobject]@{path=$null;method='selection-required';candidateCount=$candidates.Count}}
 Add-Type -AssemblyName System.Windows.Forms
 # Even one registered folder is confirmed, never silently chosen. Multiple copies
 # are visible together; Browse remains available for a legitimate unregistered copy.
 $form=New-Object Windows.Forms.Form;$form.Text=if($Language -eq 'fa'){'XMP — انتخاب نصب GTA'}else{'XMP — choose GTA installation'};$form.Width=680;$form.Height=300;$form.StartPosition='CenterScreen'
 if($Language -eq 'fa'){$form.RightToLeft='Yes';$form.RightToLeftLayout=$true}
 $label=New-Object Windows.Forms.Label;$label.SetBounds(16,12,630,45);$label.Text=if($Language -eq 'fa'){'نصب قانونی مورد نظر را تأیید کنید. هیچ پوشه‌ای خودکار انتخاب نمی‌شود؛ سازگاری و فایل‌ها در مرحله بعد بررسی می‌شوند.'}else{'Confirm the legitimate copy you intend to use. Nothing is selected automatically. Files and compatibility are checked next.'};$form.Controls.Add($label)
 $list=New-Object Windows.Forms.ListBox;$list.SetBounds(16,62,630,130);foreach($path in $candidates){$null=$list.Items.Add($path)};$form.Controls.Add($list)
 $use=New-Object Windows.Forms.Button;$use.SetBounds(16,206,190,30);$use.Text=if($Language -eq 'fa'){'استفاده از نصب انتخاب‌شده'}else{'Use selected installation'};$use.DialogResult='OK';$form.Controls.Add($use)
 $browse=New-Object Windows.Forms.Button;$browse.SetBounds(220,206,190,30);$browse.Text=if($Language -eq 'fa'){'انتخاب پوشه دیگر'}else{'Browse another folder'};$browse.DialogResult='Retry';$form.Controls.Add($browse)
 $cancel=New-Object Windows.Forms.Button;$cancel.SetBounds(424,206,190,30);$cancel.Text=if($Language -eq 'fa'){'انصراف'}else{'Cancel'};$cancel.DialogResult='Cancel';$form.Controls.Add($cancel);$form.CancelButton=$cancel
 $selected=$null;$method='cancelled'
 try{$answer=$form.ShowDialog();if($answer -eq 'OK' -and $list.SelectedIndex -ge 0){$selected=[string]$list.SelectedItem;$method='registered-confirmed'}elseif($answer -eq 'Retry'){$picker=New-Object Windows.Forms.FolderBrowserDialog;$picker.Description=$label.Text;try{if($picker.ShowDialog() -eq 'OK'){$selected=$picker.SelectedPath;$method='owner-browsed'}}finally{$picker.Dispose()}}}finally{$form.Dispose()}
 [pscustomobject]@{path=$selected;method=$method;candidateCount=$candidates.Count}
}
