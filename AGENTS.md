# Agent guidance

## Comments and documentation

Write source comments, API documentation, and project documentation so readers can understand the behavior without consulting a hardware manual or another external reference.

- Do not cite a manual, TRM, page, or section in comments or project documentation, and do not use phrases such as “see the manual” as a substitute for explaining the behavior.
- When documenting hardware-specific behavior, include the relevant chip/peripheral context, register offset or address when useful, field names and bit positions, access semantics, ordering or initialization requirements, and important limits or side effects.
- Explain what callers must do and what the hardware does, including distinctions such as read-only status, write-one-to-clear flags, and write-triggered strobes. Do not leave those details implicit in a register name.
- Keep explanations self-contained and precise. Include only details needed to understand or safely use the code; avoid duplicating unrelated register descriptions.
- Consult authoritative hardware documentation during development when needed, but express verified facts directly in the code or project documentation rather than directing readers back to that source.
- If a behavior, encoding, or guarantee is not specified or verified, say so explicitly instead of guessing.

## Header and API documentation style

Public headers use Doxygen-style comments. The expected structure is:

- A file comment with `@file`, a short `@brief`, and the shared rules of the module:
  initialization requirements, ownership, blocking behavior, thread/interrupt
  safety, units, and other invariants that apply across functions.
- One documentation comment immediately before each public type, function, and
  macro. Always include `@brief`. Use `@param`, `@return`, `@note`, `@warning`,
  and `@code{.c}` / `@endcode` where they add useful information.
- Wrap comments around 80 columns and write complete, plain-English sentences.

Describe the contract, not just the name. Documentation should state:

- Null handling and which arguments must be non-null.
- Ranges, units, alignment, and size meaning. For example, distinguish element
  counts from byte counts, and state whether capacity counts elements.
- Ownership and lifetime. Say whether a buffer or allocator is borrowed or
  owned, whether pointers must stay valid, and who must call `*_destroy()`.
- Return behavior on success and failure, including zero/short returns, `false`,
  unchanged outputs on failure, and partial-progress semantics.
- Blocking and scheduling behavior. State whether a function busy-waits,
  sleeps/yields, can return without transferring data, or never waits.
- Hardware or platform preconditions, such as clock enable, reset release,
  host/DTR state, or order of initialization.
- Time complexity for collections or algorithms when useful (`O(1)`, `O(N)`).

Good example shape:

```c
/**
 * @brief Remove the oldest value in O(1) time.
 * @param queue Initialized queue.
 * @param out Destination for the removed value.
 * @return true on success. Null arguments or an empty queue return false
 *         without writing to out.
 */
bool queue_pop(Queue *queue, void *out);
```

Keep comments attached to their declarations and definitions. Remove orphaned
comments and obsolete macros when refactoring. Do not leave compatibility
aliases, wrapper functions, or duplicate APIs unless they are explicitly needed.

## C API conventions

- Public functions and struct fields use lower `snake_case`, prefixed by the
  module or API family (`queue_push`, `hp_hal_set_vector_table`,
  `usb_serial_console_write`). Public functions with a special suffix such as
  `_cstr`, `_until`, `_dynamic`, or `_allocator` extend the base name.
- Public value types commonly use `PascalCase` (`Queue`, `RingBuffer`, `IRQConfig`).
  Match the surrounding header for existing `_t` types and enum names.
- Macros and register/flag constants use `UPPER_SNAKE_CASE` with a module prefix
  (`USB_SERIAL_JTAG_PACKET_SIZE`, `QUEUE_*`).
- Use fixed-width integer types for register-sized values and `size_t` for
  lengths, sizes, and element counts. Use `bool` and `true`/`false` for predicates
  and success/failure results where appropriate.
- Pointer declarations use `Type *name`. Prefix `const` on read-only pointers
  (`const void *element`, `const Queue *queue`). Function parameters use `const`
  on pointers that should not be modified through that parameter.
- Trivial helpers that belong in a header can be `static inline`. Non-inline
  public functions are declared in the header and defined in a `.c` file. Do not
  put hardware-dependent inline code in a header that creates a circular include;
  move the implementation into a `.c` file instead.
- Functions that initialize an object should document what happens on invalid
  arguments. Prefer leaving caller-visible state unchanged on failed construction.
- Do not write unsolicited public compatibility aliases for renamed functions.
  Update internal call sites and tests together when an API changes.

## HAL register maps and structures

New register HAL headers follow the typed union-and-struct layout used by
`usb_serial_jtag_hal.h`, `hp_regs.h`, `hp_hal.h`, and `lp_hal.h`.

### Bitfield register unions

Each ordinary 32-bit register with defined fields is a union of raw `val` and
a named `bits` struct:

```c
/** CDC-ACM FIFO status and submit strobe at offset 0x04; reset value 0x2. */
typedef union {
  uint32_t val;
  struct {
    /** [0] Write one to submit the pending IN packet; WT. */
    uint32_t wr_done : 1;
    /** [1] One while the CDC-ACM IN FIFO can accept bytes; RO. */
    uint32_t serial_in_ep_data_free : 1;
    uint32_t reserved_2 : 30;
  } bits;
} UsbSerialJtagEp1ConfReg;
```

Rules for these unions:

- Use `uint32_t val;` and `struct { ... } bits;`.
- Bitfields are `uint32_t field_name : width;` and ordered from least significant
  bit to most significant bit so they fill exactly 32 bits.
- Document positions and widths in comments, e.g. `[0]`, `[7:4]`, or range names.
- Fill unused positions with explicit `reserved_<lsb> : <width>` fields. Never
  silently renumber or guess reserved positions.
- Include access semantics in field descriptions:
  - `RO` — read-only status
  - `R/W` — readable and writable configuration
  - `R/W1C` or plain “Write 1 to clear” — clear semantics explicitly explained
  - `WT` — write-trigger strobe, not a persistent level
- Register union comments include offset, access when useful, and reset value.
  Explain side effects, such as read-to-pop FIFO or write-trigger clear.
- Keep names descriptive and match the peripheral's register terminology.

### Register bank structures

Group register unions into one typed `typedef struct` with offsets on the member
lines and explicit reserved address gaps:

```c
typedef struct {
  /** FIFO data at offset 0x00 (R/W); reset value 0. */
  PeripheralFifoReg ep1; // 0x00
  /** FIFO status and control at offset 0x04 (R/W); reset value 0x2. */
  PeripheralEp1ConfReg ep1_conf; // 0x04
  /** Address gap. Leave untouched. */
  uint32_t reserved[7];
  /** Revision word at offset 0x24 (R/W). */
  PeripheralDateReg date; // 0x24
} Peripheral;

#define PERIPHERAL_BASE UINT32_C(0x60000000)
#define PERIPHERAL ((volatile Peripheral *)PERIPHERAL_BASE)

_Static_assert(offsetof(Peripheral, ep1_conf) == 0x04, "EP1_CONF offset");
_Static_assert(offsetof(Peripheral, date) == 0x24, "DATE offset");
```

Bank rules:

- Use `<BASE>_BASE` and `(volatile BankType *)<BASE>_BASE` as the instance macro.
- Compute reserved array lengths from the gap in bytes divided by 4. Verify with
  `offsetof` `_Static_assert`s for important or non-contiguous fields.
- Do not place a field in a documented gap without a register mapping for that
  exact offset. Before calling a range “reserved,” check the register summary.
- Use `const` on struct members for read-only registers when surrounding HALs do
  (`const TypeReg status;`). Do not make write-only or read/write registers const.
- Use shared register union types when raw, status, enable, and clear registers
  have identical bit layouts, or `typedef` aliases to the shared union.

### Reading and writing registers

- Access a whole word through `.val` for raw operations and write-one strobes.
- Use `.bits` for ordinary read/write fields. Remember that assigning one bitfield
  compiles to a read-modify-write of the whole register.
- Never read-modify-write a write-triggered strobe (`WT`), write-only command
  register, or write-one-to-clear flag. Use a direct write such as:
  `USB_SERIAL_JTAG->ep1_conf.val = USB_SERIAL_JTAG_WR_DONE;`.
- Avoid reading-modifying-writing a union that mixes side-effect bits with status
  bits. Read into a local union or local `uint32_t`, inspect the fields, then write
  back only when that is valid for the register.
- Hardware state bits are not API success indicators by themselves. Document and
  handle what hardware acceptance does and does not guarantee (for example, FIFO
  acceptance is not host receipt).

## Data structures and collection APIs

When adding or extending collections, match `collections.h` and the existing
implementations in `src/collections/`:

- Types and storage are separate from backing storage for fixed collections.
  Fixed collections borrow caller-provided memory; they never free it.
- Copy fixed-size values with the configured `element_size`, support arbitrary
  element sizes, and state buffer lengths in bytes versus sizes in elements.
- Keep wrapper/helper APIs consistent with `*_new`, `*_push`, `*_pop`, `*_peek`,
  `*_size`, `*_capacity`, `*_empty`, and `*_full` naming.
- Use the public collection API inside wrapper modules instead of reaching into
  `head`, `tail`, or `size` when possible. If no public operation supports the
  required batch behavior, add a well-defined public operation rather than
  mutating struct internals in callers.
- Add native tests in `subprojects/esplib/tests/` using the project's Unity tests
  and register them in `tests/meson.build` under the appropriate suite.
- For byte-stream ring buffers, explain wraparound behavior. Copy in up to two
  contiguous chunks (`tail` to end of storage, then start of storage), and keep
  partial element writes out unless explicitly allowed by the byte-level API.

## Formatting and code style

- Use two-space indentation, K&R braces, and `type *name` pointer spacing.
- Keep lines close to 80 columns. Align continued function arguments and
  `@param`/`@return` continuation lines cleanly.
- Prefer straightforward C with explicit types. Avoid clever macros when a
  `static inline` function can express the same behavior.
- Do not add `-Wall` suppressions or comments referencing external manuals.
- Preserve existing working code and unrelated user edits. Make the smallest
  coherent change that matches nearby conventions.

## Build and verification

- Firmware builds use Meson/Ninja into `builddir`:

```sh
ninja -C builddir
```

- Native tests use Meson:

```sh
meson test -C builddir
meson test -C builddir --suite collections
```

- Add and run tests for pure C collections, allocators, and algorithms. Only add
  hardware-specific UART/USB tests when the user asks for them or they are part
  of the requested work.
