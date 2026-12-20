# SAMSTEST - API test I13

Test for SAMS page allocation and mapping.

Covers: `sys_sams_info`, `sams_alloc_pages`, `sams_free_pages`,
`sams_map_page`, `sams_read_page`.

## Type

`COND` / `AUTO`. ForceCommand requires SAMS, so the test normally runs. The
skip path remains for standalone use where SAMS is absent.

## Semantics exercised

- `sys_sams_info` reports non-negative page counts.
- `sams_alloc_pages(1)` returns the previous `next_page` and advances it.
- `sams_free_pages(1)` returns the new top and moves `next_page` back.
- `sams_read_page` returns `-1` for addresses outside `0xA000`-`0xF000`.
- `sams_map_page` maps distinct physical pages into the `0xF000` window; each
  page keeps its own data after remapping.
- The original page mapped at `0xF000` is read first and restored.
- A page mapped by writing the SAMS mapper register directly is reported by
  `sams_read_page`, so the answer always reflects the hardware mapping. Pages
  above 255 (on cards with more than 1 MB) and the card's top page are checked.

## Safety

The test window is the top 4K (`0xF000`). A small program does not reach that
far, so it is safe scratch space. ForceCommand also restores its own SAMS
snapshot after the executable returns.

## Expected result

The final line is `pass=N fail=N skip=N` with `fail=0` under ForceCommand.
Standalone runs on a machine without SAMS report `skip=1`.

## Build and run

```
make -C example/gcc/samstest
```

Copy `SAMSTEST` to a ForceCommand-visible device and run `SAMSTEST`.
