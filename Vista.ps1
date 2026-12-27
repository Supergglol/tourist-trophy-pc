$ErrorActionPreference='Stop'
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
[Windows.Forms.Application]::EnableVisualStyles()
$img=[Drawing.Bitmap]::new([IO.Path]::Combine($PSScriptRoot,'notice.bmp'))
$form=[Windows.Forms.Form]::new()
try {
    $form.Text='Tourist Trophy | Vista previa PAL'
    $form.StartPosition='CenterScreen'
    $form.ClientSize=$img.Size
    $form.BackColor=[Drawing.Color]::Black
    $form.BackgroundImageLayout='Zoom'
    $form.BackgroundImage=$img
    $form.Add_KeyDown({if($_.KeyCode -eq 'Escape'){$form.Close()}})
    if($env:TT_VIEW_TEST -eq '1'){
        $form.Add_Shown({
            $form.Refresh()
            $capture=[Drawing.Bitmap]::new($form.Width,$form.Height)
            $form.DrawToBitmap($capture,$form.ClientRectangle)
            $capture.Save([IO.Path]::Combine($PSScriptRoot,'test.png'),[Drawing.Imaging.ImageFormat]::Png)
            $capture.Dispose()
            $form.Close()
        })
    }
    [void]$form.ShowDialog()
} finally {
    $form.Dispose()
    $img.Dispose()
}
