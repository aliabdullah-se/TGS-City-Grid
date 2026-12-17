# CityGrid test fixtures

Each fixture contains a junction file, an incident file, a script, and the expected console transcript. Paths in the transcript are reported by filename, so run the executable with the three fixture files in their documented order.

## Run a fixture

Build `citygrid` following the [root build instructions](../README.md#build-and-run). In PowerShell, run the worked example from the repository root.

```powershell
$fixture = 'tests/test10_worked_example'
$actual = .\citygrid.exe "$fixture/junctions.txt" "$fixture/incidents.txt" "$fixture/script.txt"
$expected = Get-Content -LiteralPath "$fixture/expected_output.txt"
Compare-Object -ReferenceObject $expected -DifferenceObject $actual -SyncWindow 0
```

The command displays differing lines. Compare the printed diagnostics and their line numbers as well as the successful output. The [fixture matrix](../README.md#tests-and-verification) lists the data structure and input cases covered.
