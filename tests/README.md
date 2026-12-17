# CityGrid test fixtures

Each fixture includes junction and incident input files, a script, and the expected console transcript. CityGrid echoes the supplied input paths in its diagnostics. Run in the fixture directory with bare filenames to match the expected transcript.

## Verify the worked example

Build `citygrid.exe` in the repository root using the [build instructions](../README.md#build-and-run). From that root, run the following in PowerShell.

```powershell
Push-Location -LiteralPath 'tests/test10_worked_example'
try {
    $actual = & '..\..\citygrid.exe' junctions.txt incidents.txt script.txt |
        ForEach-Object { $_.TrimEnd() }
    if ($LASTEXITCODE -ne 0) { throw 'CityGrid exited with an error.' }
    $expected = Get-Content -LiteralPath expected_output.txt |
        ForEach-Object { $_.TrimEnd() }
    Compare-Object -ReferenceObject $expected -DifferenceObject $actual -SyncWindow 0 -CaseSensitive
} finally {
    Pop-Location
}
```

The comparison lists differing lines in the output. The [fixture matrix](../README.md#tests-and-verification) lists the data structure and input cases covered.
