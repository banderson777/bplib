# Local integration modifications

This BPLib tree contains modifications maintained by banderson777 for
https://github.com/banderson777/bpsec-bplib-integration .
Original upstream: https://github.com/nasa/bplib
Upstream base commit: `c5fb8358dd99149aa7ba463ed416d76049521a3a`

Original copyright/license notices are retained. Modified file notices and this
manifest identify local work; commit history records the exact changes. Detailed
fix reviews, regression tests and validation evidence live in the main integration
repository's docs/ directory. This branch supports the native integration lab.

## Bounded source admission and release

See docs/bplib-storage-design.md for the optional host configuration and
the changed storage instance layout. Rebuild BPLib and every consumer
with matching capacity settings. Exercise storage_group_regression,
storage_commit_regression and storage_error_ccs_groups_regression in
the integration repository. The existing range and recovery tests
continue to cover the default policy.

## Reduce SQLite writes for durable custody

See docs/bplib-storage-design.md for the configurable database creation
page size, single bundle ID index on fresh stores and batch-local recovery
insert statement. WAL and FULL synchronization remain enabled. Rebuild
all users of the internal store statement structure. The integration
storage initialization, commit, recovery, parallel and SQL ownership
tests cover the database changes.

## Custody collections from mixed peers

The default sender and local receiver use CCSDS 734.6-O-1 §§3.3, 4.2
collections. Each outbound disposition uses one triple inside an array.
A zero BSID uses the original IPN destination. Open signals split on a
destination change. The local CT database assigns nonzero numeric BSIDs,
so EID-scoped responses never match unassigned numeric entries.
The decoder records the wire shape and rejects mixed forms, duplicate
keys and overlapping ranges before publishing any entries. The canonical
block parser checks the configured legacy administrative peer before
dispatch. Set Ct.LegacyCcsPeer to a nonzero packed node number before
starting workers only when an old ipn:N.0 peer requires direct triples.
This setting is independent of ingress authentication. Rebuild all
consumers because the CT records changed size. Run the library CBOR and
custody suites plus integration storage_ccs_parse_regression and
storage_ccs_sender_regression. See docs/standards-profiles.md in the
integration repository for coverage and wire fixtures.

## Orbital contact queue diagnostics

The instrumented Linux mission can select one contact queue per process. The probe records when the producer offers a bundle to that queue, when the queue accepts it, and when the worker removes it. Identity and depth are captured under the queue lock while the bundle is owned. Ordinary builds omit the probes and retain the same queue layout.

## Durable custody under load

A successful downstream custody release marks its stored bundle as egressed. Storage
maintenance now reclaims a bounded batch of eligible rows while unrelated transfers
remain active. Expiration scans retain their existing scheduling policy. A Linux
diagnostic build can use `BPLIB_LUNAR_TRACE` and the per-process `BPLIB_ORBIT_PROBE`
setting to correlate custody sequence matches, committed releases and storage waits.
The integration runbook documents the ten-node post-shutdown database audit.

## Modified and added source/configuration

- `inc/bplib_lab_trace.h`

- `CMakeLists.txt`
- `bpa/ct/inc/bplib_ct.h`
- `bpa/ct/src/bplib_ct.c`
- `bpa/ct/src/bplib_ct_ccs.c`
- `bpa/ct/src/bplib_ct_ccs.h`
- `bpa/ct/src/bplib_ct_db.c`
- `bpa/ct/src/bplib_ct_db.h`
- `bpa/ct/unit-test/bplib_ct_test.c`
- `bpa/stor/inc/bplib_stor.h`
- `bpa/stor/inc/bplib_stor_sql.h`
- `bpa/stor/src/bplib_stor.c`
- `bpa/stor/src/bplib_stor_sql.c`
- `bpa/stor/src/bplib_stor_sql_cust.c`
- `bpa/stor/src/bplib_stor_sql_cust.h`
- `bpa/stor/src/bplib_stor_sql_load.c`
- `bpa/stor/src/bplib_stor_sql_load.h`
- `bpa/stor/src/bplib_stor_sql_store.c`
- `bpa/stor/src/bplib_stor_sql_store.h`
- `bpa/stor/unit-test/CMakeLists.txt`
- `bpa/stor/unit-test/bplib_stor_tests.c`
- `bpa/stor/unit-test/stubs/bplib_stor_stubs.c`
- `bpa/stor/unit-test/utilities/bplib_stor_test_utils.c`
- `ci/cbor/src/bplib_cbor_decode_canonical.c`
- `ci/cbor/src/bplib_cbor_decode_types.c`
- `ci/cbor/src/bplib_cbor_encode_bundle.c`
- `ci/cbor/src/bplib_cbor_encode_payload.c`
- `ci/cbor/unit-test/bplib_cbor_decode_bundle_test.c`
- `ci/crc/src/bplib_crc.c`
- `ci/mem/inc/bplib_mem.h`
- `ci/mem/src/bplib_mem.c`
- `cla/src/bplib_cla.c`
- `inc/bplib_cfg.h`
- `.gitignore`

`LOCAL_CHANGES.md` is also added for attribution. Source changes were reviewed and
tested in the integration project; recorded historical validations refer to their
pinned source snapshots. Publication adds attribution notices and Git packaging
without changing the tested program logic.

The standalone coverage suite exercises custody acceptance and sequence ranges,
portable SQLite storage, and rejection of data after the CBOR payload. The
storage runner uses a codec stub so it can test SQL and egress behavior in
isolation. The parent integration suite tests SQLite recovery with the real
codec.

A generic negative CCS custody disposition (−1), including a downstream
storage refusal, preserves the retained bundle's existing egress retry deadline.
The contact configuration supplies the interval. Repeated refusals leave that
deadline intact. A positive custody signal or expiration ends retry eligibility.

The native HDTN custody profile needs six extension headers: Previous Node,
Age, BIB, separate payload and BIB BCBs, and CTEB. The decoder keeps a separate
payload slot and bounds-checks the next extension. Rebuild all consumers of
the in-memory bundle structure together. Portable SQLite records use wire data.
The legacy loader translates same-ABI five-slot metadata on read, preserves the
payload header and adjusts the in-memory byte count for the larger structure.
See the integration repository's `docs/hdtn-ground.md` for the five-node test.

## Native custody contact tracing

The opt-in BPLIB_LUNAR_TRACE probe in `inc/bplib_lab_trace.h` consumes the
return value of its single diagnostic write so optimized, fortified builds
pass warnings-as-errors. A short diagnostic is never retried on a mission
worker. The probe restores errno and does not change the custody state.

### Custody timing at the transport boundary

Storage initially records an eligible row with a zero retransmit timestamp.
The connection-local SQLite TEMP table pending_egress reserves its database
row until the send attempt finishes. The ticket is process-local, excluded
from BP bytes and from the stored wire format. Rebuild all consumers because
the in-memory BPLib_Bundle_t has a new field. Existing databases need no
persistent schema change. A reopened store has no abandoned volatile claims.

Transport adapters call BPLib_CLA_EgressBegin and report every successful
dequeue once with BPLib_CLA_EgressComplete after releasing the socket lock.
A successful send starts the full response interval. Failed sends defer
another attempt by the lesser of 250 ms and the configured interval.
A stale completion cannot rearm a released or stopped bundle. A batch
finishing later cannot overwrite the individual attempt result. The legacy
BPLib_CLA_Egress API uses buffer handoff as its only available completion
point. Migrate adapters needing transport feedback to the paired API.

## Late positive custody signals

A successful storage commit can be followed by CTDB garbage collection
before the next copy of a positive signal arrives. Under the custody lock
the receiver now records the exact stream and sequence after commit.
A lookup miss for a known, retired pair and disposition 1 has the same
effect as a duplicate for an entry still marked transferred. The live
lookup always takes precedence. Refusals, other lookup failures and
unknown sequences keep the original handling.

The per-instance history contains 256 tagged 64-bit bitmaps, one per
indexed group of 64 sequence numbers. A different tag evicts the group.
This bounds the table at 6,144 bytes on the native Linux build. Misses
after eviction are reported. History cannot authorize storage operations.
The optional ObserveOffer callback runs under the CT mutex after successful
assignment, once per new offer. The native demo uses it to recognize exact
offers from previous process generations. Rebuild the mission and all
consumers together because the CT context layout changed.

Trace builds expose retired_ack and missing with stream, number and
disposition. See the integration repository's docs/wsl-custody-replay.md
for the restart test and the correlation procedure.

## Idle LTP custody signals

A run of consecutive accepted sequences compresses well enough to stay
below the size trigger after the last bundle. For LTP contacts with
a configured retry interval of 1 through 1000 ms, the next maintenance
pass after 25 ms of inactivity can now submit the pending collection.
The idle clock advances on successful additions. The absolute deadline
still runs from the first addition, bounded by one quarter of a nonzero
retry interval. Size and range triggers remain active. Other contacts
use only their existing limits. All time checks now include equality
and allow a start at monotonic time zero. A backward clock step makes
populated collections due. A negative clock reading defers the check.

Rebuild all consumers together because BPLib_CT_OpenCcs_t grew a
timestamp. No persistent or wire format changed. Test_BPLib_CT_AckBudget
exercises contact eligibility. See docs/wsl-ltp-ccs.md in the integration
repository for the deadline tests and measured response times.

## Wake workers for either job priority

A worker used to check the administrative queue once before sleeping
on the normal queue. A new CCS could remain ready until unrelated
normal work arrived or the worker timed out. The worker now checks
both queues while holding the normal wait mutex. Administrative
publishers signal that condition after releasing their own queue lock.
Workers nest locks only in normal-then-admin order. The queues retain
their separate capacities and FIFO order, with administrative priority
at the next dispatch. A worker already executing a job completes its
state transitions as before. The idle checks now include both queues.
No timer, queue layout or wire format changed. Use BPLib_QM_CreateJob
for worker jobs so publication includes notification.

The Linux bplib_qm_wakeup test coordinates with the actual timed wait,
checks priority, full and empty queues, timeout and idle detection,
and checks exactly-once consumption of 1,024 jobs with two producers
and two workers. See docs/wsl-ltp-wakeup.md in the integration repository
for the native benchmark, trace evidence and build instructions.

## Short-retry LTP custody at the end of a receive burst

BPNode can call BPLib_CT_FlushIdleLtp after receiving data and exhausting
the LTP idle rechecks. Under the custody lock the helper examines only
nonempty collections for that contact with a short LTP retry interval
(1 to 1000 ms) and at least 8 ms since the last successful addition.
A late admission or clock rollback defers submission. The ordinary
25 ms idle check, size limits and absolute deadline remain active.
An unsuccessful submission leaves the collection open for retry.
The caller should wake egress only on a true return.

The integration custody_regression checks the clock boundary, contact
isolation, inactive collections, submission failure and periodic retry.
See docs/wsl-ltp-admission.md in the integration repository.

## Notify the scheduler on committed custody drain

The optional Ct.NotifyDrained callback lets the mission request an
early maintenance pass after accepting custody signals. Install it
after BPLib_CT_Init and before starting workers. Initialization clears
the pointer. Rebuild all BPLib consumers together because this changes
the public custody context layout.

A positive acceptance must commit and a matching live entry must
reduce the custody count to zero. The collection coalesces notifications
across batches and checks the count again before dropping the mutex.
The callback runs outside the custody and storage locks. It is a
scheduling hint only. Maintenance must recheck the store because new
work may arrive. Normal reclamation is still needed for races, recovery
and retries. There is no change to SQLite transactions or wire data.

See integration/storage_error_regression.c and docs/wsl-ltp-drain.md
in the integration repository for rollback, replay and timing tests.

## Custody release and automatic storage compaction

A short reclaim pass still commits deletion and accounts for each
released row. If this empties the store, it schedules automatic VACUUM
for a full collection that sees the store empty under the storage lock.
New arrivals postpone compaction. Successful explicit cleanup clears the
request. The flag is volatile, so a restart may leave reusable free pages
until the next drain or an explicit cleanup. A failed automatic attempt
reports its error and waits for a new drain or explicit cleanup.

Custody batches prepare only the SQL operations present before BEGIN.
All requested operations still share a single transaction. Rebuild
consumers for the new BundleStorage.CompactPending field. The integration
storage error regressions trace actual VACUUM calls, inject statement and
commit failures, and check arrivals before full collection. See
docs/wsl-ltp-tail.md in the integration repository.

## 26 December 2026 · SQLite writer and custody groups

Apache-2.0 local changes to `bplib_stor_sql_store.c` and `bplib_stor_sql_cust.c`.

* Each nonempty admission batch allocates one maximum-size encoding workspace
  before opening its transaction. No buffer is shared across instances.
  Each static SQLite chunk binding is cleared before reuse.
* `BEGIN IMMEDIATE` reserves the WAL writer before checking for duplicates.
  Other writers use the configured busy timeout. A competing commit can no
  longer invalidate a deferred reader while the bundle is being encoded.
  This can increase writer hold time. Keep the group bounded.
* A homogeneous batch of at least four already authorized release operations
  marks up to eight distinct IDs per SQL statement inside the original transaction.
  NULL pads the tail, mixed operations preserve order and replayed IDs do not
  decrement accounting again. A failing tail rolls back the entire transaction.
  Authentication and sequence selection remain the caller's responsibility.

The host controls `BPLIB_SQL_ADMIT_GROUP` and `BPLIB_SQL_RELEASE_GROUP` remain
independent. No default, durable acceptance policy or timer changed. Use a durable
input spool when accumulating local offers. Only a committed batch is durable.
See the [AlmaLinux tests and measurements](https://github.com/banderson777/bpsec-bplib-integration/blob/main/docs/alma-custody-windows.md).

## Managed Space Packet Protocol contact

The native contacts table adds `BPLib_SPP_CLA` (5) without renumbering
existing convergence layers. The new `SppApid` and `SppType` fields
belong to each contact. Recompile the application, library and binary
tables together. The previous binary table layout is incompatible.
The BPNode worker validates the managed channel when starting an SPP
contact. [Integration and tests](https://github.com/banderson777/bpsec-bplib-integration/blob/main/docs/spp-flight.md).
