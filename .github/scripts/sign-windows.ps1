# Signs Windows binaries with Authenticode (SHA-256, RFC 3161 timestamp).
#
# Certificate, in order of preference:
#   1. WINDOWS_CERT_PFX (base64 .pfx) and WINDOWS_CERT_PASSWORD secrets: a
#      code-signing certificate from a certificate authority, trusted by Windows.
#   2. Otherwise a self-signed certificate for "Yzen", created for this build.
#      The publisher name shows in the file properties, but Windows does not
#      trust it, so SmartScreen still warns on first run.
param([Parameter(Mandatory = $true)][string[]]$Files)
$ErrorActionPreference = 'Stop'

$pfx = Join-Path $env:RUNNER_TEMP 'codesign.pfx'
$password = $env:WINDOWS_CERT_PASSWORD

if (-not (Test-Path $pfx)) {
    if ($env:WINDOWS_CERT_PFX) {
        [IO.File]::WriteAllBytes($pfx, [Convert]::FromBase64String($env:WINDOWS_CERT_PFX))
        Write-Host 'Signing with the certificate from WINDOWS_CERT_PFX'
    } else {
        $password = [Guid]::NewGuid().ToString()
        $cert = New-SelfSignedCertificate -Type CodeSigningCert `
            -Subject 'CN=Yzen, O=Yzen' -FriendlyName 'Yzen code signing' `
            -KeyAlgorithm RSA -KeyLength 3072 -HashAlgorithm SHA256 `
            -NotAfter (Get-Date).AddYears(3) -CertStoreLocation 'Cert:\CurrentUser\My'
        Export-PfxCertificate -Cert $cert -FilePath $pfx `
            -Password (ConvertTo-SecureString $password -AsPlainText -Force) | Out-Null
        Write-Host 'No WINDOWS_CERT_PFX secret: signing with a self-signed certificate for Yzen'
    }
    # Later calls in the same job reuse the certificate and its password.
    "WINDOWS_CERT_PASSWORD=$password" | Out-File -FilePath $env:GITHUB_ENV -Append -Encoding utf8
}

$signtool = Get-Command signtool.exe -ErrorAction SilentlyContinue
if ($signtool) {
    $signtool = $signtool.Source
} else {
    $signtool = Get-ChildItem "${env:ProgramFiles(x86)}\Windows Kits\10\bin\*\x64\signtool.exe" |
        Sort-Object FullName -Descending | Select-Object -First 1 -ExpandProperty FullName
}

foreach ($file in $Files) {
    & $signtool sign /fd SHA256 /f $pfx /p $password `
        /tr http://timestamp.digicert.com /td SHA256 /d 'OpenVR Advanced Settings' $file
    if ($LASTEXITCODE -ne 0) { throw "signtool failed for $file" }
    $sig = Get-AuthenticodeSignature $file
    Write-Host ("{0}: {1} ({2})" -f $file, $sig.SignerCertificate.Subject, $sig.Status)
}
