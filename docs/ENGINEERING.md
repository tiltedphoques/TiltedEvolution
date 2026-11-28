# Engineering standards

Use C++20 and the existing `.clang-format`, `.editorconfig` and `CODE_GUIDELINES.md`. Do not replace those files with a fork-specific formatter or mechanically reformat unrelated code. The following rules supplement upstream conventions.

## C++ and naming

Use descriptive lower camel case for local variables; uppercase initial letter for classes and functions. Preserve upstream argument `a`, const `c`, pointer `p`, member `m_`, static `s_`, and global `g_` naming conventions. Use braces on separate lines. Prefer explicit primitive types, small cohesive services and RAII for owned resources. Respect the existing no-exceptions convention: do not introduce throwing code across hook, ABI or network boundaries. Check errors explicitly, use non-throwing APIs when available, and do not assume all standard containers are allocation-safe. Keep templates modest and avoid new globals.

```cpp
// Illustrative helper, not an existing engine API or a patch.
[[nodiscard]] bool IsRevisionCurrent(uint64_t aReceivedRevision,
                                     uint64_t aCurrentRevision) noexcept
{
    return aReceivedRevision == aCurrentRevision;
}
```

Do not declare `noexcept` unless all called operations honor that contract. Use ownership types for objects actually owned by the mod; engine references have engine-specific rules and must not be deleted by generic smart pointers. Check nullability, type, lifetime, loaded state and generation separately; a non-null raw pointer alone proves none of these.

## Engine hooks and ABI

- Document runtime, relocation ID/address source, expected calling convention, signature, original call order, thread context and side effects for each changed hook.
- Validate offsets and layouts on supported runtime; stop loading if a required invariant fails. Do not blindly scan and call an unknown address.
- Resolve handles on the correct thread immediately before use. Do not retain borrowed engine references beyond their verified lifetime, especially across callbacks, cell transitions or async queues.
- Guard feedback loops and reentrancy per operation; avoid suppressing unrelated local engine events. Restore original behavior on safe feature disable.
- Never catch an access violation and pretend the session is healthy. Fail safely; preserve diagnostics and saves where possible.

## Concurrency and performance

Network callbacks decode/validate and enqueue owned data, not engine pointers. Game-thread consumers resolve references and apply effects under verified rules. Bound queues and define overflow behavior (drop coalescible movement; reject/resync critical operations). Document lock order; do not invoke engine callbacks while holding a shared service lock. Use monotonic time for deadlines. Benchmark allocation, p95/p99 frame cost and queue depth before introducing optimizations.

## Network and persistence

Validate lengths, enum ranges, IDs, finite numeric values, permissions and revisions. Enforce per-session rate and resource bounds. Separate protocol DTOs from engine layouts; do not serialize pointers or process-local handles. Require schema/version compatibility checks. Critical events must be idempotent, tested with duplicates and retries, and committed atomically when durable storage exists. Persist only documented state; backup before migration and test downgrade or restore.

## UI, diagnostics and dependencies

Angular/TypeScript changes follow existing project configuration. Keep UI separate from gameplay authority; validate at server/engine boundaries even if UI validates. Use structured event IDs and log severity; avoid dumping packets or secrets by default. Redact usernames, IPs, paths and save data before sharing. Pin new dependencies after license, supply-chain and maintenance review. Avoid mixing toolchain updates with bug fixes.

## Review checklist

- Correct runtime/ABI, lifetime, threading and reentrancy assumptions?
- Bounded memory, queues, packet sizes and execution time?
- Duplicate/out-of-order/reconnect behavior verified?
- Regression test and clear failure behavior?
- Compatibility, save migration, rollback and observability addressed?

Source for inherited naming/language: [upstream CODE_GUIDELINES.md](https://github.com/tiltedphoques/TiltedEvolution/blob/dev/CODE_GUIDELINES.md). Confirm against pinned revision.
