# 桌面圖示位置：save=存檔  compare=與最近一次存檔比對  restore=還原最近一次存檔
param([Parameter(Mandatory)][ValidateSet('save','compare','restore')][string]$Mode)
$ErrorActionPreference='Stop'
$dir = Join-Path $PSScriptRoot 'icons'
Add-Type -AssemblyName System.Windows.Forms
Add-Type -TypeDefinition @'
using System;using System.Collections.Generic;using System.Runtime.InteropServices;
public class DeskIcons{
[ComImport,Guid("6d5140c1-7436-11ce-8034-00aa006009fa"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]interface ISP{[PreserveSig]int QueryService(ref Guid s,ref Guid r,[MarshalAs(UnmanagedType.IUnknown)]out object o);}
[ComImport,Guid("000214E2-0000-0000-C000-000000000046"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]interface ISB{void a();void b();void c();void d();void e();void f();void g();void h();void i();void j();void k();void l();[PreserveSig]int QueryActiveShellView([MarshalAs(UnmanagedType.IUnknown)]out object v);}
[ComImport,Guid("cde725b0-ccc9-4519-917e-325d72fab4ce"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)]interface IFV{void a();void b();void c();[PreserveSig]int Item(int i,out IntPtr p);[PreserveSig]int ItemCount(uint f,out int n);void d();void e();void f();[PreserveSig]int GetItemPosition(IntPtr p,out PT t);void g();void h();void i();void j();[PreserveSig]int SelectAndPositionItems(uint n,[MarshalAs(UnmanagedType.LPArray,SizeParamIndex=0)]IntPtr[] p,[MarshalAs(UnmanagedType.LPArray,SizeParamIndex=0)]PT[] t,uint f);}
[StructLayout(LayoutKind.Sequential)]public struct PT{public int x,y;}
[DllImport("shell32.dll",CharSet=CharSet.Unicode)]static extern int SHGetNameFromIDList(IntPtr p,uint s,out IntPtr n);
static string Nm(IntPtr p){IntPtr n;if(SHGetNameFromIDList(p,0x80028000,out n)!=0)return "?";var s=Marshal.PtrToStringUni(n);Marshal.FreeCoTaskMem(n);return s;}
static IFV View(){dynamic sw=Activator.CreateInstance(Type.GetTypeFromCLSID(new Guid("9BA05972-F6A8-11CF-A442-00A0C90A8F39")));int h;object z=0,e=null;object d=sw.FindWindowSW(ref z,ref e,8,out h,1);
Guid s=new Guid("4C96BE40-915C-11CF-99D3-00AA004AE837"),i=new Guid("000214E2-0000-0000-C000-000000000046");object o;((ISP)d).QueryService(ref s,ref i,out o);object v;((ISB)o).QueryActiveShellView(out v);return (IFV)v;}
public static Dictionary<string,string> Read(){var f=View();var r=new Dictionary<string,string>();int n;f.ItemCount(2,out n);for(int q=0;q<n;q++){IntPtr p;PT t;f.Item(q,out p);f.GetItemPosition(p,out t);r[Nm(p)]=t.x+","+t.y;Marshal.FreeCoTaskMem(p);}return r;}
public static int Write(Dictionary<string,string> w){var f=View();int n;f.ItemCount(2,out n);var P=new List<IntPtr>();var T=new List<PT>();for(int q=0;q<n;q++){IntPtr p;f.Item(q,out p);string v;if(w.TryGetValue(Nm(p),out v)){var a=v.Split(',');P.Add(p);T.Add(new PT{x=int.Parse(a[0]),y=int.Parse(a[1])});}}
return f.SelectAndPositionItems((uint)P.Count,P.ToArray(),T.ToArray(),0x80);}}
'@ -ReferencedAssemblies Microsoft.CSharp,System.Core
$screens = ([Windows.Forms.Screen]::AllScreens | Sort-Object { $_.Bounds.X } | ForEach-Object { "$($_.Bounds.X),$($_.Bounds.Y) $($_.Bounds.Width)x$($_.Bounds.Height)$(if($_.Primary){' 主螢幕'})" }) -join ' | '
$now = [DeskIcons]::Read()
"目前螢幕：$screens"
if ($Mode -eq 'save') {
  [void](New-Item -ItemType Directory -Force $dir)
  $f = Join-Path $dir ("icons-{0:yyyyMMdd-HHmmss}.tsv" -f (Get-Date))
  @("#$screens") + ($now.GetEnumerator() | Sort-Object Key | ForEach-Object { "$($_.Value)`t$($_.Key)" }) | Out-File $f -Encoding utf8
  "已存 $($now.Count) 個圖示：$f"; exit 0
}
$f = Get-ChildItem $dir -Filter 'icons-*.tsv' -EA SilentlyContinue | Sort-Object Name | Select-Object -Last 1
if (-not $f) { '還沒有存檔，請先執行 save'; exit 2 }
$lines = Get-Content $f.FullName -Encoding UTF8
$old = New-Object 'System.Collections.Generic.Dictionary[string,string]'
$lines | Where-Object { $_ -notlike '#*' } | ForEach-Object { $a = $_ -split "`t",2; $old[$a[1]] = $a[0] }
"比對存檔：$($f.Name)（當時螢幕：$($lines[0].TrimStart('#'))）"
if ($Mode -eq 'restore') { "還原結果 0x{0:X}" -f [DeskIcons]::Write($old); Start-Sleep 1; $now = [DeskIcons]::Read() }
$moved = @($old.Keys | Where-Object { $now.ContainsKey($_) -and $now[$_] -ne $old[$_] })
$gone = @($old.Keys | Where-Object { -not $now.ContainsKey($_) }); $new = @($now.Keys | Where-Object { -not $old.ContainsKey($_) })
"位置相同 $($old.Count - $moved.Count - $gone.Count)、移動 $($moved.Count)、消失 $($gone.Count)、新增 $($new.Count)"
$moved | Select-Object -First 20 | ForEach-Object { "  $(Split-Path $_ -Leaf)：$($old[$_]) -> $($now[$_])" }
exit ([int]($moved.Count -gt 0))
