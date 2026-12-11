# Dynamic Memory Management

ELEC50014 Assignment 3. A C allocator with `smalloc`, `sfree`, and a fixed
$10\,\mathrm{MiB}$ pool. The core allocator uses linked free lists, supports
first-fit and best-fit, splits blocks on allocation, and coalesces adjacent
blocks on free.

## My extensions and implementation details

- **Multithreading.** I implemented a shared-mutex baseline and per-arena
  locking. Each lock covers the free-list search and update in `smalloc`
  and reinsertion and coalescing in `sfree`. A separate mutex protects
  initialisation, and an atomic ready flag lets later calls skip it.
  Fallback releases the current lock before trying another arena.
- **Alignment.** I round the payload up to `_Alignof(max_align_t)` and
  include the header in the routing size. With a $16\,\mathrm{B}$ alignment
  and header, a $241\,\mathrm{B}$ request occupies $272\,\mathrm{B}$
  including its header and starts in SMALL. A split leaves room for another
  header and at least one aligned payload unit. On the tested build, the
  header size is an alignment multiple, so subsequent payloads stay aligned.

## Build and use

Run from the repository root on Linux with a C11 compiler, GNU Make and
POSIX threads.

| Command | Purpose |
| --- | --- |
| `make check` | Run the basic test and both threaded integrity tests. |
| `make stress` | Run the seeded three-arena workload with both lock configurations. |
| `make benchmark` | Build `build/bench-global` and `build/bench-arena`. |

Include `allocator.h` and link `allocator.c` and `freelist.c` with
`-pthread`. `smalloc` returns `NULL` when it cannot serve a request.
Pass only live `smalloc` pointers or `NULL` to `sfree`. Read allocator
diagnostics when no worker is modifying the free lists.

## Core allocator

| Arena | Capacity | Starting request size including header and padding |
| --- | ---: | --- |
| TINY | $1\,\mathrm{MiB}$ | Up to $256\,\mathrm{B}$ |
| SMALL | $3\,\mathrm{MiB}$ | Above $256\,\mathrm{B}$ through $8\,\mathrm{KiB}$ |
| MEDIUM | $6\,\mathrm{MiB}$ | Above $8\,\mathrm{KiB}$ |

Each arena has its own `mmap` region and free list. Allocation can fall back
to larger arenas. `sfree` uses the address to find the owning arena and
reinserts the block in address order before coalescing. The default build
uses best-fit, coalescing and per-arena locks.

## Results

**Small-heap check.** With a $1{,}024\,\mathrm{B}$ single heap, seed $1$,
and requests up to $16\,\mathrm{B}$, first-fit, best-fit and best-fit with
coalescing each served all $45$ attempts. Each run ended with two free
blocks of $16\,\mathrm{B}$ using address-ordered insertion.

**Single-heap stress cases.** The historical runs each attempted $50{,}000$
requests. Their logs have no common recorded seed and live-slot limit.

| Case | Configuration | Requests served | Turnover at first failure | Final fragmentation |
| --- | --- | ---: | ---: | ---: |
| 1 | First-fit, no merge | $25{,}248$ | $2.39\times$ | $0.9982$ |
| 2 | Best-fit, no merge | $39{,}054$ | $4.04\times$ | $0.9955$ |
| 3A | First-fit with merge | $50{,}000$ | No failure | $0.4557$ |
| 3B | Best-fit with merge | $50{,}000$ | No failure | $0.2903$ |

**Case 4 tipping point.** I ran the single-heap best-fit and coalescing
version from `5dd5d3e` with seed $1$ and swept the live-slot limit from
$512$. All requests succeeded at $570$ slots. At $571$ slots, request
$49{,}625$ failed for $30.83\,\mathrm{KiB}$ with $552.45\,\mathrm{KiB}$ free.
The run served $49{,}999$ requests overall.

**Matched arena comparison.** Both used best-fit and coalescing with
seed $1$, $50{,}000$ requests, and $4{,}096$ live slots. Both locking
configurations produced identical three-arena results.

| Metric | Single heap | Three arenas |
| --- | ---: | ---: |
| Requests served | $1{,}104$ ($2.21\%$) | $1{,}774$ ($3.55\%$) |
| Payload served out of $783.28\,\mathrm{MiB}$ requested | $11.13\,\mathrm{MiB}$ ($1.42\%$) | $9.98\,\mathrm{MiB}$ ($1.27\%$) |
| First failed request | $642$ | $410$ |
| Payload served before failure | $9.97\,\mathrm{MiB}$ | $6.33\,\mathrm{MiB}$ |
| Failed request / free space | $12.73 / 17.48\,\mathrm{KiB}$ | $28.60 / 3{,}744.05\,\mathrm{KiB}$ |
| Utilisation / turnover at failure | $1.00 / 1.00\times$ | $0.63 / 0.63\times$ |
| Free-list length, final / max | $2 / 13$ | $84 / 85$ |
| External fragmentation, final / max | $0.4615 / 0.8462$ | $0.0088 / 0.5751$ |

External fragmentation is $1-L/F$, where $L$ is the largest free block and
$F$ is total free payload capacity. The three-arena run ended at $0.0000$
(TINY), $0.9552$ (SMALL), and $0.9321$ (MEDIUM). TINY's large free block
kept the overall value low. The first failed request could only use MEDIUM,
which had no block large enough even though other arenas still had space.

## Threading benchmark

Both builds passed the two-worker payload integrity and final coalescing
checks. ThreadSanitizer reported no races in the handover runs. The
`mixed 3` benchmark puts one worker in each arena. The `same 3` control
puts all workers in TINY, so both builds use a single shared lock for that
workload.

| Run | Mixed, global / per-arena | Same, global / per-arena |
| --- | ---: | ---: |
| Handover | $118.11 / 57.22\,\mathrm{ms}$ | $191.33 / 187.40\,\mathrm{ms}$ |
| Earlier development | $68.28 / 95.78\,\mathrm{ms}$ | $72.99 / 67.19\,\mathrm{ms}$ |

The mixed-workload ordering reversed across runs. Separate locks allow
concurrency across arenas, and the measured s'peedup depends on the
environment. To reproduce the handover timing, run `make benchmark` and
measure eight wall-clock runs per configuration, alternating order.

```sh
python3 - <<'PY'
from statistics import median
from subprocess import DEVNULL, run
from time import perf_counter

for workload in ("mixed", "same"):
    samples = {"global": [], "arena": []}
    for trial in range(8):
        order = ("global", "arena") if trial % 2 == 0 else ("arena", "global")
        for mode in order:
            start = perf_counter()
            run([f"./build/bench-{mode}", workload, "3"], check=True, stdout=DEVNULL)
            samples[mode].append((perf_counter() - start) * 1000)
    for mode, times in samples.items():
        print(f"{workload} {mode}: {median(times):.2f} ms")
PY
```


## AI declaration
We used ChatGPT to clarify memory management concepts, including free
lists, alignment, fragmentation and coalescing. It helped me identify and
implement relevant C and POSIX APIs, including mmap and pthread
mutexes. I also used it to suggest and run build and test commands, debug
allocator behaviour, generate and extend stress tests and benchmark
scripts and parts of this README.
