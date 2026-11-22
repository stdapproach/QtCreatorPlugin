# _demo_project_many_targets

A plain C++ CMake project with **37 executable targets** (no Qt needed) for manual testing of the
target filter plugin `filterTarget`. Open `CMakeLists.txt` in the Qt Creator that runs the
plugin (see `run_in_qtcreator.bat` in the parent folder), configure it with any kit, open the target
selector popup and type into the filter bar.

All targets are built from one `main.cpp`; the list of names is `MANY_TARGETS` in
`CMakeLists.txt`. Names are chosen to hit every matching rank, upper/mixed case, a very long
name (elided in the popup) and names that match nothing.

## Expected results
Groups are listed best first; inside a group the order is the order of the popup without a
filter. A target is listed once, in its best group. Hidden = shares no character with the filter.

Groups, best first: (1) name starts with the filter, (2) name contains the filter later - the
smaller the index of the first occurrence, the higher (the index is given in brackets),
(3) name shares at least one character with the filter, (4) hidden.

### `alp` (31 shown, 6 hidden)
1. starts with (6): `alpha`, `alpha_server`, `alpha_client`, `alpine_linux`, `ALPHA_CAPS`, `Alpha_Upper`
2. contains, by position (6): `my_alpha_tool` (3), `app_alpha` (4), `cli_alpha` (4), `beta_alpha` (5),
   `benchmark_alpha` (10), `mixedCase_Alpha` (10)
3. shares characters (19), e.g. `tool_gamma`, `app_beta`, the long name
4. hidden: `unit_tests`, `test_runner`, `worker_b`, `worker_c`, `ui_designer`, `xyz`

### `tool` (31 shown, 6 hidden)
1. starts with (2): `tool_gamma`, `tool_delta`
2. contains (2): `cli_tool` (4), `my_alpha_tool` (9)
3. shares characters (27)
4. hidden: `app_gamma`, `ui_app`, `gamma_ray`, `server_main`, `ui_designer`, `xyz`

### `app` (30 shown, 7 hidden)
1. starts with (3): `app_alpha`, `app_beta`, `app_gamma`
2. contains (1): `ui_app` (3)
3. shares characters (26)
4. hidden: `cli_tool`, `unit_tests`, `test_runner`, `worker_b`, `worker_c`, `ui_designer`, `xyz`

### `gam` (30 shown, 7 hidden)
1. starts with (1): `gamma_ray`
2. contains (2): `app_gamma` (4), `tool_gamma` (5)
3. shares characters (27)

### `zzz` (3 shown)
1. `zzz_unrelated`
3. `xyz`, `zeta_plus` (share 'z')
Everything else is hidden.

### Other checks
* **empty filter** or filter switched off with the funnel: all 37 targets, original order.
* **x button**: clears the text, original order returns.
* **case**: `ALPHA` gives the same result as `alpha`.
* **selection**: click a target in the filtered list - it must become the active run target
  (check *Projects > Run Settings > Active run configuration*).
* **re-opening the popup**: the filter text is kept.
* **new target**: add a name to `MANY_TARGETS` while a filter is active - the list is re-filtered.
