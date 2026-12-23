' Sprout Desk Buddy: Windowless Windows Launcher
' Double-click to open Sprout with no black console window!
Set fso = CreateObject("Scripting.FileSystemObject")
Set shell = CreateObject("WScript.Shell")

projDir = fso.GetParentFolderName(WScript.ScriptFullName)
pythonw = projDir & "\.venv\Scripts\pythonw.exe"
appMain = projDir & "\app\main.py"

args = ""
For Each arg In WScript.Arguments
    args = args & " " & arg
Next

shell.CurrentDirectory = projDir & "\app"
shell.Run """" & pythonw & """ """ & appMain & """" & args, 0, False
