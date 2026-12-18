# Build one module from a Windows PowerShell terminal.
# Set JAVA_HOME (JDK 17), ANDROID_HOME, ANDROID_NDK_HOME (r27c).
# For Android4 also set NDK16_HOME to the NDK r16b installation.
param([ValidateSet(4,7,12)][int]$Version=7,
      [string]$PlatformJar="",[string]$BuildTools="34.0.0",[switch]$NativeOnly)
$ErrorActionPreference='Stop'
$rel=$PSScriptRoot
$root=Join-Path $rel 'build'
$jdk=$env:JAVA_HOME
$ndk="$env:ANDROID_NDK_HOME\toolchains\llvm\prebuilt\windows-x86_64\bin"
$old=$env:NDK16_HOME
$bt="$env:ANDROID_HOME\build-tools\$BuildTools"
$v=$Version
$api=@{4=14;7=24;12=31}[$v]
$jar=if($PlatformJar){$PlatformJar}else{"$env:ANDROID_HOME\platforms\android-$api\android.jar"}
$out="$root\package$v"
if(!$NativeOnly -and !(Test-Path -LiteralPath $jar)){throw "Missing platform $jar"}
New-Item -ItemType Directory -Path "$out\classes","$out\dex" -Force |Out-Null
if($v -eq 4){

foreach($a in 'armeabi-v7a','x86'){
 $arm=$a -eq 'armeabi-v7a'
 $target=if($arm){'armv7a-linux-androideabi'}else{'i686-linux-android'}
 $triple=if($arm){'arm-linux-androideabi'}else{$target}
 $gcc=if($arm){$triple}else{'x86'}
 $arch=if($arm){'arm'}else{'x86'}
 $dir="$root\package4\lib\$a";New-Item -ItemType Directory -Force $dir | Out-Null
 $args4=if($arm){@('-mfpu=vfpv3-d16','-mfloat-abi=softfp','-Wl,--fix-cortex-a8')}else{@()}
 $lib="$old\platforms\android-14\arch-$arch\usr\lib"
 $builtins=& "$ndk\clang.exe" "--target=${target}14" --print-libgcc-file-name
 & "$ndk\clang.exe" "--target=${target}14" "--sysroot=$old\sysroot" "-I$old\sysroot\usr\include\$triple" -nostdlib "$lib\crtbegin_so.o" @args4 -O3 -std=c11 -fPIC -shared '-Wl,-soname,libderix.so' '-Wl,--hash-style=both' '-Wl,--no-undefined' -fvisibility=hidden "$rel\Android4\jni\player.c" "$rel\Android4\jni\opl3.c" "$builtins" "$lib\libc.so" "$lib\libm.so" "$lib\libdl.so" "$lib\crtend_so.o" -o "$dir\libderix.so"
 if($LASTEXITCODE){throw $a}
}
 New-Item -ItemType Directory -Path "$rel\Android4\native-libs" -Force |Out-Null
 Copy-Item "$out\lib\*" "$rel\Android4\native-libs" -Recurse -Force -ErrorAction Stop
}else{

$targets=if($v -eq 12){'arm64-v8a'}else{'armeabi-v7a','arm64-v8a','x86','x86_64'}
foreach($a in $targets){
 $target=@{'armeabi-v7a'='armv7a-linux-androideabi24';'arm64-v8a'='aarch64-linux-android24';'x86'='i686-linux-android24';'x86_64'='x86_64-linux-android24'}[$a]
 if($v -eq 12){$target='aarch64-linux-android31'}
 $dir="$root\package$v\lib\$a";New-Item -ItemType Directory -Force $dir | Out-Null
 & "$ndk\clang.exe" "--target=$target" -O3 -std=c11 -fPIC -shared '-Wl,-soname,libderix.so' '-Wl,-z,max-page-size=16384' '-Wl,--no-undefined' -fvisibility=hidden "$rel\Android$v\jni\player.c" "$rel\Android$v\jni\opl3.c" -o "$dir\libderix.so"
 if($LASTEXITCODE){throw $a}
}
}
if($NativeOnly){return}
Push-Location
try {

function Invoke-DerixTool($tool){ & $tool @args; if($LASTEXITCODE){throw "$tool failed"} }
Set-Location "$rel\Android$v"
Invoke-DerixTool "$bt\aapt.exe" package -f -M AndroidManifest.xml -S res -I "$jar" -F "$out\raw.apk"
Invoke-DerixTool "$jdk\bin\javac.exe" -encoding UTF-8 -source 8 -target 8 -bootclasspath "$jar;$bt\core-lambda-stubs.jar" -d "$out\classes" src\Main.java src\Engine.java src\PlaybackService.java src\Player.java
Invoke-DerixTool "$jdk\bin\jar.exe" cf "$out\classes.jar" -C "$out\classes" .
Invoke-DerixTool "$jdk\bin\java.exe" -cp "$bt\lib\d8.jar" com.android.tools.r8.D8 --min-api $api --lib "$jar" --output "$out\dex" "$out\classes.jar"
Copy-Item "$out\dex\classes.dex" -Destination "$out\classes.dex" -Force
Set-Location $out
[string[]]$libs=Get-ChildItem lib -Directory | ForEach-Object {"lib/$($_.Name)/libderix.so"}
Invoke-DerixTool "$bt\aapt.exe" add raw.apk classes.dex @libs
Invoke-DerixTool "$bt\zipalign.exe" -f 4 raw.apk aligned.apk

Write-Host "Unsigned APK: $out\aligned.apk"
} finally { Pop-Location }
