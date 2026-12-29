#ifndef SG_H
#define SG_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define SG_VERSION_MAJOR 0
#define SG_VERSION_MINOR 2
#define SG_VERSION_PATCH 0

/* libsg.a exports what this header declares, and nothing else. */
#ifdef __cplusplus
extern "C" {
#endif
#ifdef __GNUC__
#pragma GCC visibility push(default)
#endif

/* Sites are numbered from the southwest, then east along each row. */
enum { SG_WORDS = 6, SG_SITES = 64 * SG_WORDS, SG_TICKS = 640, SG_WIRES = 2048 };
typedef struct { uint64_t w[SG_WORDS]; } sg_plane;
typedef struct { sg_plane active, bits, pending; } sg_step;
typedef struct sg_program sg_program;
typedef struct sg_runtime sg_runtime;
typedef enum { SG_SCALAR, SG_NEON, SG_OPENCL, SG_AIE_MODEL, SG_AIE_DEVICE } sg_backend;
typedef enum { SG_LOW_FIRST, SG_HIGH_FIRST } sg_order;
typedef enum { SG_REJECT, SG_NO, SG_YES, SG_DEFER } sg_answer;
typedef enum { SG_HOLD, SG_READY, SG_CONFLICT } sg_status;
typedef enum {
    SG_OK, SG_INVALID, SG_LIMIT, SG_COLLISION, SG_FROZEN, SG_PENDING, SG_MISMATCH,
    SG_SEALED, SG_CORRUPT, SG_IO, SG_UNAVAILABLE, SG_DEVICE_ERROR, SG_NOMEM, SG_FOREIGN,
    SG_WITNESS, SG_STALE
} sg_error;
typedef struct {
    uint64_t ticks, idle, visits, scheduled, fired, frames;
    uint64_t footprint, protected_site_ticks, written_record_ticks;
} sg_stats;

/* One runtime per concurrent caller. No automatic fallback between backends. */
sg_error sg_open(sg_runtime **out, sg_backend backend);
void sg_close(sg_runtime *rt);
const char *sg_backend_name(sg_backend backend);
const char *sg_error_text(sg_error error);
const char *sg_device_name(const sg_runtime *rt);
/* Cumulative profiled device kernel time; excludes transfers and setup. */
sg_error sg_cl_profile(const sg_runtime *rt, uint64_t *dispatches, uint64_t *ns);

/* Third-party transport owns the device, completion, and buffer lifetime.
 * The input is the exact binary payload following the Devonn request ID.
 * Success must deliver the complete loop-66 tensor after release. */
enum { SG_PIXELS = 120 * 90, SG_PACKET = 2 * SG_PIXELS + 16 + 1152,
       SG_TENSOR = 16 * SG_PIXELS };
typedef sg_error (*sg_submit)(void *user, const uint8_t packet[SG_PACKET],
                              uint8_t tensor[SG_TENSOR]);
sg_error sg_attach_aie(sg_runtime *rt, sg_submit submit, void *user);
/* Optional local Devonn network client. Only an explicit attachment plus
 * an execution can start a process. A failed exchange closes the budget.
 * The caller owns this object and the path throughout the attachment. */
typedef struct { const char *client; unsigned frames_left; } sg_devonn;
sg_error sg_devonn_submit(void *user, const uint8_t packet[SG_PACKET],
                          uint8_t tensor[SG_TENSOR]);

/* Checked synchronous circuit API. Builders return the first error on failure. */
sg_program *sg_program_new(unsigned ticks);
/* Empties a program, to build another in the same memory: as a new one, of any
 * length up to SG_TICKS, and quicker. A failure leaves it as it was. */
sg_error sg_program_reset(sg_program *p, unsigned ticks);
void sg_program_free(sg_program *p);
sg_error sg_grid(sg_program *p, unsigned width, unsigned height);
sg_error sg_drive(sg_program *p, unsigned tick, unsigned site);
sg_error sg_wire(sg_program *p, unsigned tick, unsigned site, unsigned later, unsigned dest);
sg_error sg_record(sg_program *p, unsigned site);
sg_error sg_freeze(sg_program *p, unsigned from, unsigned first, unsigned count);
/* Supply at least `ticks` steps. Discard the entire trace on failure.
 * `initial` may be a field of the trace, to go on from where a run ended. */
sg_error sg_execute(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                    sg_step *trace, size_t capacity, sg_stats *stats);

/* Up to SG_LANES independent runs of one program in one pass. Lane L starts
 * from initial[L] and ends with status[L], the result sg_execute gives the
 * same run. An input is one more driven pulse, in the lanes of its mask
 * only: an open port, in strictly rising order of tick, then site. A tap
 * returns the lanes with a pulse at its site and tick, in rising order of
 * tick. A failed lane has no bit in a tap and zeros in final, which may be
 * NULL. `final` may equal `initial`. Other overlap of these two arrays,
 * or any overlap of nonempty input and tap arrays, returns SG_INVALID
 * before writing results. The return value covers the call. NEON runs all lanes
 * at once and the scalar backend one sg_execute each; others are unavailable. */
enum { SG_LANES = 128 };
typedef struct { uint64_t w[SG_LANES / 64]; } sg_lanes;
typedef struct { uint16_t tick, site; sg_lanes lanes; } sg_point;
sg_error sg_execute_lanes(sg_runtime *rt, const sg_program *p, const sg_plane *initial,
                          unsigned lanes, const sg_point *inputs, size_t ninputs,
                          sg_point *taps, size_t ntaps, sg_plane *final, sg_error *status);

/* What any number of pulses does, without running them one by one: for each
 * site the pulses it sees, and the switches after. Takes only the grids of
 * `p`; its drives, links, records and freezes are not used. A standing wire
 * puts a pulse in at `dest` whenever `site` sees one. `pulses` holds one
 * number for every site, 0 except at open ports. The answer is that of a run
 * in which no two pulses arrive together, at whatever ticks they come; it says
 * nothing of when, or of which pulse went where. The time does not depend on
 * how many there are, except through wires that lead back. SG_LIMIT: a total
 * passes 64 bits, or pulses are still going round after 2^20 sweeps. Either
 * output may be NULL, and `final` may be `initial`. A failure writes neither. */
typedef struct { uint16_t site, dest; } sg_standing;
sg_error sg_count(const sg_program *p, const sg_standing *wires, size_t nwires,
                  const sg_plane *initial, const uint64_t *pulses,
                  uint64_t *seen, sg_plane *final);

/* Use only when every triplet has a reliable majority. This separate
 * interleaved service has no one-bad-round guarantee. */
typedef enum { SG_KEEP_RECORDS, SG_WORKING_ONLY } sg_retention;
typedef struct {
    sg_plane field;
    uint8_t lessons, order, retention;
} sg_learner;
sg_error sg_clean_start(sg_learner *s, sg_order order, sg_retention retention);
sg_error sg_teach(sg_runtime *rt, sg_learner *s, uint8_t triplet, sg_stats *stats);
sg_error sg_predict(sg_runtime *rt, const sg_learner *s, const uint8_t *x,
                    uint8_t *out, size_t count);

/* Samples are four 3-bit groups per round, in the selected lesson order. */
typedef struct { uint8_t samples[4]; } sg_round;
typedef struct {
    sg_plane field;
    sg_round raw[3];
    uint8_t reports[3]; /* positive snapshot rails, physical pin order */
    uint8_t order, rounds, candidates, status;
} sg_session;

void sg_start(sg_session *s, sg_order order);
sg_error sg_validate(const sg_session *s);
sg_error sg_observe(sg_runtime *rt, sg_session *s, const sg_round *rounds,
                    size_t count, sg_stats *stats);
/* Questions are bytes. Output is one sg_answer code per byte. */
sg_error sg_query(sg_runtime *rt, const sg_session *s, const uint8_t *x,
                  uint8_t *out, size_t count);
/* Instrumented read of an authorized session. Includes both polarities and
 * the entire retired field in the trace. Always executes the full clock. */
enum { SG_PROBE_TICKS = 22 };
sg_error sg_probe(sg_runtime *rt, const sg_session *s, uint8_t x, sg_answer *answer,
                  sg_step trace[SG_PROBE_TICKS], sg_stats *stats);
sg_error sg_load(const char *path, sg_session *out);
/* A position: the rounds a session holds, or the entries of a log. Where a
 * change takes one, SG_LOG_HEAD accepts whatever is there. */
#define SG_LOG_HEAD UINT64_MAX
/* Serialized, atomic read-modify-write. Creates the session on first observation.
 * Unless `at` is SG_LOG_HEAD the session must hold exactly `at` rounds, else
 * SG_STALE and nothing changes. The file is replaced and keeps its permissions.
 * Success means the new state reached storage under its name. SG_IO
 * acknowledges nothing, yet the new state may have landed: repeat with `at`,
 * and a repeat of one that landed is refused. */
sg_error sg_update(sg_runtime *rt, const char *path, uint64_t at, sg_order order,
                   const sg_round *rounds, size_t count, sg_session *out, sg_stats *stats);

/* Append-only history. An entry stores the raw rounds of one observation;
 * the field and every tick that followed are recomputed from them. Hashes
 * chain the entries. An epoch is one session with its own fault budget.
 * Renewing starts a blank field and keeps everything before it. */
enum { SG_LOG_ENTRY = 136 };
typedef struct { uint8_t b[32]; } sg_digest;
typedef struct {
    uint64_t seq, time_ns; /* 0 if unknown. The clock's claim, not evidence */
    uint32_t epoch;
    uint8_t count, backend; /* rounds in this entry; the executor is also only a claim */
    sg_session state;       /* after this entry */
    sg_digest circuit, trace, hash;
} sg_entry;
/* The witness is a small file holding the head the log must have. Every append
 * updates it and ordinary reads require it, so a log that was shortened, extended
 * or replaced by itself is refused. An edited entry is refused by every read
 * that covers it; sg_log_verify covers them all. Its place decides what it
 * proves: keep it where whoever might alter the log cannot write. NULL means
 * `path` plus ".head", which exposes accidents and single-file tampering. The
 * log cannot be its own witness: SG_INVALID. A witness containing a complete
 * record must be exactly 240 bytes, else SG_CORRUPT. */
typedef struct { const char *path, *witness; } sg_log;
typedef struct {
    uint64_t entries, epochs, clock_reversals;
    uint64_t foreign; /* entries rerun here that another circuit recorded */
    uint64_t anchor;  /* position of the supplied hash, else SG_LOG_HEAD */
    unsigned torn;    /* trailing bytes of an append that never completed */
    bool witnessed;
    sg_digest head;
} sg_log_info;
/* Read while the writer lock is held, so competing writers stay in order.
 * Returns nanoseconds since the Unix epoch. NULL records no time. */
typedef uint64_t (*sg_clock)(void *user);
/* Unless `at` is SG_LOG_HEAD the log must hold exactly `at` entries, so that
 * the new one is entry `at`, else SG_STALE. Success means the entry and the
 * witness naming it were flushed, including both parent directories. Darwin
 * requires F_FULLFSYNC. SG_IO acknowledges nothing, yet the entry may have
 * landed: even a short final witness write that transferred any bytes leaves
 * the flushed entry in place. Repeat with the original entry count as `at`;
 * SG_LOG_HEAD skips this check. SG_STALE means the position has changed.
 * Like the current state, an append reads only the current epoch.
 * SG_WITNESS, here and below: the witness is missing or names another head.
 * The append leaves an existing log unchanged in that case. */
sg_error sg_log_append(sg_runtime *rt, const sg_log *log, uint64_t at, sg_order order,
                       bool renew, const sg_round *rounds, size_t count, sg_clock clock,
                       void *user, sg_entry *out, sg_stats *stats);
/* State after any entry, or after the last with SG_LOG_HEAD. Runs no circuit.
 * Older entries are checked through the chain up to the witnessed head. */
sg_error sg_log_load(const sg_log *log, uint64_t seq, sg_entry *out);
/* Every tick of one entry, on any executor. SG_TICKS steps always suffice. An
 * early installation follows its recovery run, with that circuit's own sites. */
sg_error sg_log_replay(sg_runtime *rt, const sg_log *log, uint64_t seq, sg_step *trace,
                       size_t capacity, unsigned *ticks);
/* Check every entry, every decision and the witness. Pass NULL for `rt`
 * normally. With a runtime also run every entry again: SG_MISMATCH if the
 * same circuit gives another trace. An entry from another circuit is only
 * counted, since the witness vouches for it. On failure `entries` is the
 * offending position. `visit` sees each entry before the final verdict.
 * `anchor` requires a hash saved by other means; with one, a copy without any
 * witness is accepted, but entries after that hash are not vouched for. */
typedef void (*sg_log_visit)(void *user, const sg_entry *entry);
sg_error sg_log_verify(sg_runtime *rt, const sg_log *log, const sg_digest *anchor,
                       sg_log_visit visit, void *user, sg_log_info *info);
/* Trust a log that has no witness as it now stands. Never replaces one. */
sg_error sg_log_adopt(const sg_log *log, sg_log_info *info);

#ifdef __GNUC__
#pragma GCC visibility pop
#endif
#ifdef __cplusplus
}
#endif
#endif
