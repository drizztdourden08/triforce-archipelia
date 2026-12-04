# Game-free regression CI (I-54)

Workflow: `.github/workflows/source-regressions.yml` ("Game-free source regressions").

## The gate (lead decision D-47)

Our own tests must pass, and **no check may fail on our tree that passes on upstream's pristine tree**. Upstream's own
broken checks are listed, never rewritten, and never hide ours.

Each gated job runs the same check twice: on our checkout, and on `git archive` of `git merge-base HEAD upstream/main`
(`tools/ci/upstream_tree.sh` fetches `https://git.triforceproject.com/triforce/source` read-only; nothing is pushed). Then
`tools/ci/upstream_diff.py` compares and fails only where ours fails and upstream's passes. A check that exists only on
our tree counts as ours.

**Re-run rule (lead decision D-49).** A check that fails on ours and passes on upstream is run once more on our tree. If it
passes on that re-run it is listed as "flaky (failed once, passed on re-run), not gating"; if it fails again it gates as
before. Reason: upstream's thread-timing stress tests fail at random and we did not change the code they test.
`upstream_diff.py gating` lists the names, the step runs them again, and `upstream_diff.py tests` takes the re-run's log as
an optional third argument.

- **Python jobs** (ubuntu-24.04, windows-2022): `tests/run_all.py --strict` on our tree in full, then on upstream's
  merge-base only the checks that failed on ours (`upstream_diff.py failed` lists them, `run_all.py` takes them as names),
  because the whole suite twice is too slow. The job limit is 60 minutes: run 2 (47336918862) was cancelled at 20 minutes on
  Ubuntu, in our suite. A check that passes on ours needs no comparison.
- **SPIR-V global narrow load/store lowering** and **Native F2I immediate lowering**: the fixtures
  (`tools/ci/fixture_global16.sh`, `tools/ci/fixture_f2i.sh`) built and run on both trees.
- **Builder worker delivery** (Windows): `tools/ci/builder_workers.ps1` on both trees, gated with `upstream_diff.py steps`.
- The Windows-only native steps (`cl`, Builder compile) are not part of the comparison and still gate as before.

## Reading the output

- Step "Every test (ours, then upstream's merge-base for what failed)": five markers, `==== Kaeporalia gate 1/5` to `5/5`,
  one as each phase starts: our suite; ours done (its exit code and how many failed; then whether upstream's tree is there);
  upstream's run done (its exit code; its output in a collapsed group); the re-run on ours of the checks that fail only there (4/5, skipped when there are
  none); the comparison. Our run's log comes first (each
  failure in its group, then the table), and the gate block at the end has four lists: fail on both (upstream's own, not
  gating), fail on upstream only (ours fixed), flaky (passed on re-run, not gating), **fail on ours, pass on upstream** (the gate; the step fails if this list is
  not empty), then `gate: passes` or `gate: FAILS`. The gate's exit code alone decides the step; the same block goes to the
  run's summary page, because a step shows at most 10 error annotations and `run_all.py`'s one per failure take them all.
- Every line of both runs reaches the log through `tools/ci/clip_lines.py`, cut at 4,000 characters (the `.log` files the
  gate reads keep them whole). Without it, runs 2 and 3 (47336918862 on Windows, 47342206215 on both OSes) lost the rest
  of the step's log at `tests/test_menu_i18n.py`'s assertIn message, one line of 85,798 characters (the menu's whole text
  set): no upstream group, no gate block, not even the runner's "Process completed" line, though the step ran on for
  80 seconds. It was read as the timeout; the jobs had ended before their limit.
- Fixture jobs: "Fixture on our tree" and "Fixture on upstream's merge-base" show red when they fail but do not fail the job
  by themselves (`continue-on-error`); the "Gate" step prints both outcomes and fails only for ours-fails, upstream-passes.

## Upstream-broken today (fail on upstream's untouched tree, checker I-54, local run, no compiler)

`tests/`: test_env_file, test_mesh_point_topology, test_target_image_pool, test_bc_raw_targets, test_bind_memo,
test_capture_wait_log, test_prepare_cache_save, test_upscale_independent, test_utf8_paths, test_vram_compact,
test_wb_diff_cpu_writes, test_fps_overlay_order, test_keys_player_input, test_late_slow_log, test_launcher_color,
test_launcher_music, test_menu_i18n, test_lazy_wb_host, test_linux_update, test_prompt_keys_textures,
test_prompt_guide_lines, test_appimage_source_headers, test_prompt_widen_cache, test_missing_nup (and
test_rumble_menu and test_make_game_cache, which fail there for other causes than ours).

The Windows Builder worker delivery test (`tests/builder_workers/Program.cs:19`) fails on upstream too: it calls
`Runner.Info` with 4 arguments and `builder/HookshotBuilder/Runner.cs:88` takes 5 (stopEvent). Identical to upstream; the
test is not edited.

Both C++ fixture jobs fail on files identical to upstream's. Checks that need a compiler were not run locally; the CI runs
are the truth, and the gate block of each job prints the current list.

## Known flaky (upstream's thread-timing stress tests, D-49)

- `tests/test_pipe_warm.py`: failed 1 of 3 local runs, same tree.
- `tests/test_gpu_hang_watch.py`: missed its window by 0.2 s on the runner.

Neither tests code we changed. They show under "flaky" when they pass on the re-run and gate only if they fail twice.

## Ours, fixed here

- `tests/test_shader_stamp_cache.py`: its temp tree lacked the Archipelia client's includes (`third_party/apclientpp`,
  `nlohmann`, `miniz`) that `nx2/build.py` reads into the stamp.
- `tests/test_rumble_menu.py`: its enum reader did not know `HOS_OPT_AP_* = n` (explicit values).
- `tests/test_make_game_cache.py`: used the pre-rename `.hookshot_romfs` / `.hookshot_exefs`; `nx2/make_game.py`
  (upstream's rename) writes `.triforce_*`, so the stale names were the test's.
