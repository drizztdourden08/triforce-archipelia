# Kaeporalia: the Windows Builder worker delivery test of the tree in -Root (ours or upstream's merge-base).
# docs/archipelia/regression-ci.md
param([Parameter(Mandatory = $true)][string]$Root)
$ErrorActionPreference = 'Stop'
$project = Join-Path $Root 'tests/builder_workers/BuilderWorkersTests.csproj'
$config = Join-Path $Root 'tests/builder_workers/NuGet.Config'
dotnet restore $project --configfile $config
if ($LASTEXITCODE) { exit $LASTEXITCODE }
dotnet run --project $project --configuration Release --no-restore -- (Get-Command python).Source
exit $LASTEXITCODE
